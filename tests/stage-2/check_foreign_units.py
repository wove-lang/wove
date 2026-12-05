# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_units import generated_symbol, read_parts, symbols


# Associate each attempted input with its actual Clang output without assuming object names.
def compiled_objects(root, units):
	objects = {}
	for line in (root / "tool/calls.jsonl").read_text().splitlines():
		arguments = json.loads(line)
		if "-c" not in arguments:
			continue
		sources = [source for source in units if str(source) in arguments]
		assert len(sources) == 1 and arguments.count("-o") == 1, arguments
		source = sources[0]
		output = Path(arguments[arguments.index("-o") + 1])
		assert source not in objects, (source, arguments)
		objects[source] = output if output.is_absolute() else root / output
	assert len(set(objects.values())) == len(objects), objects
	return objects


# Pass the same supplied file identities to both graph emission modes.
def emit(probe, fixture, case, width=None):
	files = [str(value) for identity, path, source in case["files"]
		for value in (identity, path, fixture / source)]
	operation = ["--emit-graph"] if width is None else ["--emit-graph-foreign"]
	bounds = ["0", "131072", "262144"] + ([] if width is None else [str(width)])
	return subprocess.run([probe, "--mode", "native", *operation, *bounds, *files], capture_output=True, timeout=30)


# Submit generated body, foreign and support sources through the existing object runner.
def build(runner, compiler, root, fixture, case, parts, flags=()):
	root.mkdir()
	for name in (*case.get("headers", []), *case.get("sources", [])):
		shutil.copyfile(fixture / name, root / name)
	for name in ("wove_runtime.c", "wove_runtime.h"):
		shutil.copyfile(fixture.parents[3] / "runtime" / name, root / name)
	for name, data in parts.items():
		assert Path(name).name == name and Path(name).suffix in (".c", ".h"), name
		(root / name).write_bytes(data)
	units = [root / name for name in parts if name.endswith(".c")]
	units += [root / name for name in (*case.get("sources", []), "wove_runtime.c")]
	# Reuse the transparent native observer to record real source-to-object commands.
	tool = root / "tool"
	tool.mkdir()
	program = shutil.which(compiler)
	assert program is not None, compiler
	(tool / "tool.json").write_text(json.dumps({"program": program}))
	observer = tool / "clang"
	shutil.copyfile(Path(__file__).parent / "cli/native/recipe_tool.py", observer)
	observer.chmod(0o755)
	target = root / "app"
	run = subprocess.run([runner, observer, root / "image", target, sys.platform,
		"", "", "4", str(len(units)), *units, "build", "unused.wove", "-o", target,
		"--cflag=-std=c11", "--cflag=-O0", "--cflag=-fno-builtin", "--cflag=-I.", *(f"--cflag={flag}" for flag in flags)],
		cwd=root, text=True, capture_output=True, check=True, timeout=60)
	result = tuple(map(int, run.stdout.split()))
	objects = compiled_objects(root, units)
	assert len(objects) == result[2], (result, objects)
	if result[0] == 0:
		assert objects.keys() == set(units) and all(path.is_file() for path in objects.values()), objects
	return result, run.stderr, units, objects


# Inspect physical units, symbol ownership and native linkage before comparing execution.
def check_split(probe, runner, compiler, fixture, case, root):
	baseline = emit(probe, fixture, case)
	assert baseline.returncode == 0 and not baseline.stderr, baseline
	header, source = baseline.stdout.split(b"\n", 1)
	assert header.startswith(b"ok ") and int(header.split()[1]) == len(source), header
	split = emit(probe, fixture, case, 2)
	assert split.returncode == 0 and not split.stderr, split
	parts = read_parts(split.stdout)

	for directory, units in (("serial", {"main.c": source}), ("numbered", parts)):
		stage = root / directory
		result, stderr, paths, objects = build(runner, compiler, stage, fixture, case, units)
		assert result == (0, -1, len(paths), 1) and not stderr, (result, stderr)
		run = subprocess.run([stage / "app"], capture_output=True, timeout=30)
		assert (run.returncode, run.stdout, run.stderr) == (case["exit"], b"", b""), run

	tables = {name: symbols(objects[stage / name], include_local=True)
		for name in parts if name.endswith(".c")}
	# Native wrapper definitions identify the original-context object independently of filenames.
	foreign_units = [unit for unit, table in tables.items()
		if any(kind == "T" and generated_symbol(name, "n") for name, kind in table.items())]
	assert len(foreign_units) == 1, (foreign_units, tables)
	foreign_name = foreign_units[0]
	foreign = tables[foreign_name]
	body_symbols = [table for unit, table in tables.items() if unit != foreign_name]
	wrappers = {name for name, kind in foreign.items() if kind == "T" and generated_symbol(name, "n")}
	assert len(wrappers) == case["bindings"], foreign
	used = [{name for name, kind in table.items() if kind == "U" and generated_symbol(name, "n")}
		for table in body_symbols]
	shared = {name for name in wrappers if sum(name in unit for unit in used) > 1}
	assert set().union(*used) == wrappers and len(shared) == case["shared_calls"], used
	# Native callees and assembly aliases belong to the foreign object, independently of C spelling.
	for name, kind in case["native_symbols"].items():
		assert foreign.get(name) == kind and all(name not in table for table in body_symbols), (name, foreign, body_symbols)
	# C-legal conversions, legacy prototypes and macros keep serial and split behavior equivalent.
	for variant in case.get("variants", []):
		# Each variant uses the same native flags and input sources in both output shapes.
		for directory, units in (("serial", {"main.c": source}), ("numbered", parts)):
			stage = root / (variant["name"] + "-" + directory)
			result, stderr, paths, _ = build(runner, compiler, stage, fixture, case, units, variant["flags"])
			assert result == (0, -1, len(paths), 1), (variant, result, stderr)
			# Clang's declared legacy-prototype warning remains observable on the accepted C call.
			if "warning" in variant:
				assert variant["warning"] in stderr and "error:" not in stderr, (variant, stderr)
			else:
				assert not stderr, (variant, stderr)
			run = subprocess.run([stage / "app"], capture_output=True, timeout=30)
			assert (run.returncode, run.stdout, run.stderr) == (variant["exit"], b"", b""), (variant, run)
	for failure in case.get("bad", []):
		stage = root / failure["name"]
		result, stderr, paths, objects = build(runner, compiler, stage, fixture, case, parts, failure["flags"])
		assert result[0] != 0 and result[1] == paths.index(stage / foreign_name) and result[3] == 0, (result, stderr)
		assert stage / foreign_name in objects and failure["diagnostic"] in stderr, stderr
		assert not (stage / "app").exists()


# A dependency outside the supported ABI reports its defining Wove span and publishes no units.
def check_retained(probe, fixture, case):
	run = emit(probe, fixture, case, 2)
	prefix = f'original context: {case["retain"]} ('.encode()
	assert run.returncode != 0 and not run.stderr and run.stdout.startswith(prefix), run
	file, start, end = map(int, run.stdout[len(prefix):].removesuffix(b")\n").split())
	source = (fixture / case["files"][file][2]).read_bytes()
	assert source[start:end].startswith(case["declaration"].encode()), source[start:end]


# Run the fixture matrix using the configured Clang executable and private output directories.
def main(probe, runner, manifest):
	fixture = Path(manifest).resolve().parent
	compiler = os.environ.get("CLANG", "clang")
	lines = Path(manifest).read_text().splitlines()
	for case in json.loads("\n".join(line for line in lines if not line.startswith("//"))):
		if "retain" in case:
			check_retained(probe, fixture, case)
		else:
			with TemporaryDirectory(prefix="wove-foreign-") as directory:
				check_split(probe, runner, compiler, fixture, case, Path(directory))
		print(case["name"])


if __name__ == "__main__":
	main(*sys.argv[1:])
