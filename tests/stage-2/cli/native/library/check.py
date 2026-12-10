# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "support"))
from json_assertions import check_json
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "support" / "native"))
from artifacts import module_inventory


# Substitute platform values or splice the configured compiler argv as whole words.
def command_words(words, variables, tools):
	return [part for word in words for part in (tools[word] if word in tools else [word.format_map(variables)])]


# Run a manifest phase and verify the declared process exit and complete streams.
def run_phase(root, phase, variables, tools):
	argv = command_words(phase["argv"], variables, tools)
	env = dict(os.environ)
	# Phase-owned overrides can unset inherited paths or supply exact raw environment bytes.
	for name, value in phase.get("env", {}).items():
		# Absence stays distinct from an explicitly empty directory.
		if value is None:
			env.pop(name, None)
		elif isinstance(value, dict) and value.keys() == {"hex"}:
			env[name] = bytes.fromhex(value["hex"])
		else:
			env[name] = value.format_map(variables)
	result = subprocess.run(argv, cwd=root, env=env, capture_output=True, timeout=45)
	assert result.returncode == phase.get("exit", 0), (argv, result)
	# Structured facts use generic JSON comparisons without decoding foreign source.
	if "stdout_json" in phase:
		check_json(json.loads(result.stdout), phase["stdout_json"], root, tools["{wovec}"][0], {})
	else:
		assert re.fullmatch(phase.get("stdout", ""), result.stdout.decode()), (argv, result.stdout)
	stderr = result.stderr.decode()
	# Tool failures can print target-specific locations before the final Wove diagnostic.
	if "diagnostic" in phase:
		*prefix, last = stderr.splitlines()
		assert json.loads(last) == phase["diagnostic"], (argv, stderr)
		stderr = "\n".join(prefix)
	assert re.fullmatch(phase.get("stderr", ""), stderr, flags=re.DOTALL), (argv, stderr)


# Keep the original inode and contents of a regular artifact or a blocking directory.
def publication_snapshot(path):
	info = path.stat()
	# A directory fixture occupies a publication destination and must remain intact.
	if path.is_dir():
		return info.st_ino, tuple((str(entry.relative_to(path)), publication_snapshot(entry))
			for entry in sorted(path.iterdir()))
	return info.st_ino, path.read_bytes()


# Isolate the project, including the previous published artifact set for failure cases.
def check_case(fixtures, common, case, variables, tools):
	with TemporaryDirectory(prefix="wove-library-") as workspace:
		root = Path(workspace)
		variables = variables | {"root": str(root)}
		# Test data, replacement sources, and all output paths come from the manifest.
		for destination, source in (common | case.get("files", {})).items():
			output = root / destination.format_map(variables)
			output.parent.mkdir(parents=True, exist_ok=True)
			shutil.copyfile(fixtures / source, output)
		# Materialize manifest-owned UTF-8 text or repeated raw bytes with the same recipe.
		for destination, recipe in case.get("generate", {}).items():
			output = root / destination.format_map(variables)
			output.parent.mkdir(parents=True, exist_ok=True)
			text = recipe.get("text", "")
			# Explicit templates expand fixture paths before Clang consumes the opaque response file.
			if recipe.get("expand", False):
				text = text.format_map(variables)
			data = text.encode("utf-8") if "text" in recipe else bytes.fromhex(recipe["hex"])
			output.write_bytes(data * recipe.get("repeat", 1))
		# Only explicitly marked fixture tools gain executable permissions.
		for name in case.get("executables", []):
			tool = root / name.format_map(variables)
			tool.chmod(tool.stat().st_mode | 0o111)
		# A setup build can use exactly the same installed compiler as the failure under test.
		for phase in case.get("prepare", []):
			run_phase(root, phase, variables, tools)
		# Failure scenarios select different exports so even a retained-C rewrite is observable.
		for destination, source in case.get("replace", {}).items():
			shutil.copyfile(fixtures / source, root / destination.format_map(variables))
		# A directory in place of a file forces a post-link publication failure.
		for name in case.get("blocked_destinations", []):
			path = root / name.format_map(variables)
			path.unlink(missing_ok=True)
			path.mkdir(parents=True)
		# A regular file blocks replacement of the complete module output directory.
		for name in case.get("blocked_trees", []):
			path = root / name.format_map(variables)
			if path.is_dir():
				shutil.rmtree(path)
			path.parent.mkdir(parents=True, exist_ok=True)
			path.write_bytes(b"blocked module publication\n")
		paths = [root / name.format_map(variables) for name in case.get("preserve", [])]
		before = {path: publication_snapshot(path) for path in paths}
		run_phase(root, case["build"], variables, tools)
		assert all(publication_snapshot(path) == original for path, original in before.items()), case["name"]
		# A rejected command may not leave the requested destinations or private stages behind.
		for pattern in case.get("absent", []):
			assert not list(root.glob(pattern.format_map(variables))), (case["name"], pattern)
		# Each generated artifact can carry platform-independent structural expectations.
		for name, expected in case.get("inspect", {}).items():
			path = root / name.format_map(variables)
			assert path.is_file(), path
			# A retained generation is validated as a complete source, header and object inventory.
			if expected.get("module_inventory"):
				module_inventory(path)
			text = ""
			# Regex expectations apply only to structured native journals and AST JSON, never C or headers.
			if any(key in expected for key in ("matches", "omits", "counts")):
				assert path.suffix in {".json", ".jsonl"}, path
				text = path.read_text()
			if "max_bytes" in expected:
				assert path.stat().st_size <= expected["max_bytes"], (path, path.stat().st_size)
			assert all(re.search(pattern, text) for pattern in expected.get("matches", [])), (path, expected)
			assert not any(re.search(pattern, text) for pattern in expected.get("omits", [])), (path, expected)
			# Batch-validation fixtures require a fixed frontend count regardless of export count.
			for pattern, count in expected.get("counts", {}).items():
				assert len(re.findall(pattern, text)) == count, (path, pattern, count, text)
			# The real Clang input must retain the complete canonical fragment once after its required context.
			if "canonical_fragment" in expected:
				canonical = root / expected["canonical_fragment"].format_map(variables)
				fragment = canonical.read_bytes()
				validation = path.read_bytes()
				assert fragment and validation.count(fragment) == 1, (path, canonical)
				assert validation.find(fragment) > 0, (path, canonical)
		# Native consumer and linker-introspection commands run only after publication.
		for phase in case.get("verify", []) + case.get(sys.platform, []):
			run_phase(root, phase, variables, tools)


# Relocate the compiler before running the project cases on the selected host toolchain.
def main(compiler, manifest, facts=None):
	settings = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
	variables = settings["platforms"][sys.platform]
	clang = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	# Copy the compiler independently from every fixture and any retained C directories.
	with TemporaryDirectory(prefix="wove-library-install-") as install:
		installed = Path(install) / compiler.name
		shutil.copy2(compiler, installed)
		tools = {"{wovec}": [str(installed)], "{clang}": clang, "{python}": [sys.executable]}
		# The separately built projection consumes the same prepared production facts.
		if facts is not None:
			tools["{entry_facts}"] = [str(facts)]
		# Run the same manifest for macOS and Linux with their native symbol and loader tools.
		for case in settings["cases"]:
			check_case(manifest.parent, settings["files"], case, variables, tools)
			print(case["name"], flush=True)


if __name__ == "__main__":
	main(*(Path(value).resolve() for value in sys.argv[1:]))
