# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check import entry_snapshot, run_program


# Expand exact data, resolving paths chosen by the harness and splicing argv groups.
def words(items, values, groups):
	return [part for item in items for part in (words(groups[item], values, groups)
		if item in groups else [item.format_map(values)])]


# Match complete argv so a preflight can verify the same frontend settings as the objects.
def check_arguments(actual, expected, values, groups):
	pattern = words(expected, values, groups)
	assert len(actual) == len(pattern) and all(re.fullmatch(p, a) for p, a in zip(pattern, actual)), (actual, pattern)


# Repeat a fixture or expand its markers while leaving ordinary copies unchanged.
def copy_fixture(source, destination, replacements, repetitions):
	if not replacements and repetitions == 1:
		shutil.copyfile(source, destination)
		return
	content = source.read_bytes()
	for marker, value, count in replacements:
		token = marker.encode()
		assert content.count(token) == 1, (source, marker)
		content = content.replace(token, value.encode() * count)
	destination.write_bytes(content * repetitions)


# Expand a declared source-body oracle under the automatic host policy, independently of observed calls and requested jobs.
def automatic_phase(phase):
	context = "automatic_context_bodies" in phase
	if "automatic_bodies" not in phase and not context:
		return phase
	bound = min(2147483647, max(1, os.sysconf("SC_NPROCESSORS_ONLN")))
	units = min(phase["automatic_context_bodies"], bound - 1) + 1 if context else min(phase["automatic_bodies"], bound)
	assert units >= 2
	old = phase["calls"]
	pattern = old["object-1.o"] if context else old["object-0.o"]
	# Stable original IDs replace only the literal numbered input/output names in the exact argv template.
	def unit_word(word, index, source=None):
		return re.sub(r"(object(?:\\+)?-)[0-9]+", lambda match: match[1] + str(index),
			word.replace("0000000", f"{index if source is None else source:07d}"))
	calls = {f"object-{index}.o": [unit_word(word, index, index - 1 if context else index) for word in pattern]
		for index in range(1 if context else 0, units)}
	if context:
		calls = {"object-0.o": old["object-0.o"], **calls}
	link = []
	inserted = False
	# Keep every link option in its original position while expanding the complete original object order.
	for word in old["program"]:
		if "/object" in word:
			if not inserted:
				link.extend(unit_word(word, index) for index in range(units))
				inserted = True
		else:
			link.append(word)
	calls["program"] = link
	# The original and native contexts remain distinct, followed by one complete preprocessing observation per SDK-free body unit.
	if context:
		probes = list(phase["preflight"])
		body = probes[-1]
		assert "context-preprocess" in body and "0000000" in body[-1]
		probes.extend([unit_word(word, index, index) for word in body] for index in range(1, units - 1))
		return phase | {"calls": calls, "preflight": probes, "preflight_count": len(probes)}
	return phase | {"calls": calls, "preflight_count": phase["preflight_count"]
		+ phase["automatic_observations_per_unit"] * (units - 2)}


# Require the expected preflight, compile actions, and single ordered link.
def check_calls(log, phase, values, groups):
	phase = automatic_phase(phase)
	calls = [json.loads(line) for line in log.read_text().splitlines()] if log.exists() else []
	# Public-header consumers have their own exact action sequence, separate from numbered admission.
	header_log = log.with_name("public-header.jsonl")
	headers = [json.loads(line) for line in header_log.read_text().splitlines()] if header_log.exists() else []
	assert [record["action"] for record in headers] == phase.get("header_actions", []), (phase["argv"], headers)
	# Every classified observation must still occur exactly once in the complete invocation log.
	for record in headers:
		indexes = [index for index, arguments in enumerate(calls) if arguments == record["arguments"]]
		assert len(indexes) == 1, (record, calls)
		calls.pop(indexes[0])
	# Target discovery uses /dev/null. Inline semantics are checked on emitted source names.
	if "inline_mode_units" in phase:
		units = [Path(argv[-1]).name for argv in calls if "-###" in argv and argv[-1] != "/dev/null"]
		assert units == phase["inline_mode_units"], (phase["argv"], units)
	calls = [argv for argv in calls if "-###" not in argv]
	# The early scalar facts are batched independently of optional declaration preflights.
	scalar = [argv for argv in calls if any(arg.startswith("-ast-dump-filter=wvpr_native_scalar_types_") for arg in argv)]
	assert len(scalar) <= 1, scalar
	calls = [argv for argv in calls if argv not in scalar]
	preflight = [argv for argv in calls if "-o" not in argv]
	assert calls[:len(preflight)] == preflight, calls
	probes = phase.get("preflight", [])
	assert len(preflight) == phase.get("preflight_count", len(probes)), (phase["argv"], preflight)
	for actual, expected in zip(preflight, probes):
		check_arguments(actual, expected, values, groups)
	calls = calls[len(preflight):]
	expected = phase["calls"]
	written = {argv[argv.index("-o") + 1].rsplit("/", 1)[-1]: argv for argv in calls}
	assert len(calls) == len(written) == len(expected), (calls, expected)
	for output, pattern in expected.items():
		check_arguments(written[output], pattern, values, groups)
	assert all("-c" in argv for argv in calls[:-1]), calls


# Build with a copied compiler from an isolated project and check the staged/public files.
def check_phase(phase, compiler, clang, root, manifest, values, groups):
	log = root / "clang.jsonl"
	log.unlink(missing_ok=True)
	log.with_name("public-header.jsonl").unlink(missing_ok=True)
	if "previous" in phase:
		published = root / phase["previous"]["target"]
		shutil.copyfile(manifest / phase["previous"]["source"], published)
		published.chmod(0o700)
	preserved = {path: entry_snapshot(root / path) for path in phase.get("preserve", [])}
	env = {**os.environ, "CLANG": str(root / "clang"), "WOVE_PARALLEL_LOG": str(log),
		"WOVE_PARALLEL_CLANG": json.dumps(clang), "WOVE_PARALLEL_ACTIONS": json.dumps(phase.get("actions", {})),
		"PYTHONDONTWRITEBYTECODE": "1"}
	# The compiler sees only the executable needed by the fixture's shebang.
	if phase.get("isolated_path"):
		minimal = root / "tool-path"
		minimal.mkdir(exist_ok=True)
		python = minimal / "python3"
		if not python.exists():
			python.symlink_to(sys.executable)
		env["WOVE_FIXTURE_TOOL_PATH"] = env.get("PATH", os.defpath)
		env["PATH"] = str(minimal)
	result = subprocess.run([compiler, *words(phase["argv"], values, groups)], cwd=root, env=env,
		capture_output=True, timeout=30)
	assert result.returncode == phase.get("exit", 0), result
	assert result.stdout == phase.get("stdout", "").replace("{root}", values["root"]).encode(), result
	# Parallel tool stderr is relayed in unit order before the ordinary diagnostic record.
	stderr = result.stderr.decode()
	if "diagnostic" in phase:
		prefix, diagnostic = stderr.rstrip("\n").rsplit("\n", 1) if "\n" in stderr.rstrip("\n") else ("", stderr)
		record = json.loads(diagnostic)
		diagnostic = phase["diagnostic"]
		assert record["code"] == diagnostic["code"], record
		assert re.fullmatch(diagnostic["message"], record["message"]), record
		assert record["location"] == diagnostic["location"], record
		# Preserve explicitly expected semantic evidence alongside the original status, message and primary span.
		for key in diagnostic.keys() - {"code", "message", "location"}:
			assert record.get(key) == diagnostic[key], record
		stderr = prefix + "\n" if prefix else ""
	assert stderr == phase.get("stderr", ""), result
	check_calls(log, phase, values, groups)
	for path, old in preserved.items():
		assert entry_snapshot(root / path) == old, path
	assert all((root / path).is_file() for path in phase.get("present", [])), phase
	assert all(not (root / path).exists() for path in phase.get("absent", [])), phase
	assert not list(root.rglob(".wovec-bin.*")), phase
	if "run" in phase:
		run_program(root, root / phase["run"]["path"], phase["argv"], manifest, phase["run"])
	for path in phase.get("same_c", []):
		left, right = path
		assert (root / left).read_bytes() == (root / right).read_bytes(), path
	for consumer in phase.get("consumers", []):
		args = [*clang, *words(consumer["compile"], values, groups)]
		subprocess.run(args, cwd=root, check=True, timeout=30, capture_output=True)
		run_program(root, root / consumer["path"], phase["argv"], manifest, consumer)


# Read the declared physical-object contract without attempting to manufacture a grouped host capability.
def requires_grouped(case):
	return any("automatic_bodies" in phase or "automatic_context_bodies" in phase
		or any(output.startswith("object-") for output in phase.get("calls", {})) for phase in case["phases"])


# Resolve platform-specific data while keeping scenario selection in the manifest.
def main(compiler, manifest, shard="0", shards="1"):
	index, count = int(shard), int(shards)
	# Every shard selects a disjoint slice of the same manifest.
	if not 0 <= index < count:
		raise ValueError(f"invalid case shard {index} of {count}")
	manifest = Path(manifest).resolve()
	data = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
	clang = [os.environ.get("WOVE_TEST_CLANG", "clang")] + shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))
	system = data["platforms"][sys.platform]
	with TemporaryDirectory(prefix="wove-parallel-bin-") as work:
		parent = Path(work).resolve()
		installed = parent / "wovec"
		shutil.copy2(compiler, installed)
		for case in data["cases"][index::count]:
			# One-unit hosts retain all combined cases; physical split scenarios require the actual grouped capability.
			if os.sysconf("SC_NPROCESSORS_ONLN") <= 1 and requires_grouped(case):
				print(case["name"] + ": requires grouped native-context capability")
				continue
			root = parent / case["name"]
			root.mkdir()
			for path, fixture in (data["files"] | case.get("files", {})).items():
				dest = root / path
				dest.parent.mkdir(parents=True, exist_ok=True)
				copy_fixture(manifest.parent / fixture, dest, case.get("replacements", {}).get(path, []),
					case.get("repetitions", {}).get(path, 1))
			(root / "clang").chmod(0o700)
			values = {"root": str(root), **system["values"]}
			groups = data["arguments"] | system["arguments"]
			# Build any native fixture library before the installed compiler consumes it.
			for command in case.get("prepare", []):
				subprocess.run([*clang, *words(command, values, groups)], cwd=root, check=True,
					timeout=30, capture_output=True)
			for phase in case["phases"]:
				if phase.get("platform", sys.platform) == sys.platform:
					check_phase(phase, installed, clang, root, manifest.parent, values, groups)
			print(case["name"])


if __name__ == "__main__":
	main(*sys.argv[1:])
