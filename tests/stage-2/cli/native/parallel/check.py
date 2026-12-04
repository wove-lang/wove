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

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "support/native"))
from artifacts import module_inventory, original_snapshot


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


# Validate exact manifest inputs and objects independently of worker arrival order or aggregation width.
def check_calls(log, phase, values, groups, before):
	rows = [json.loads(line) for line in log.read_text().splitlines()]
	calls = [row["argv"] for row in rows]
	native = [row for row in rows if row["manifest"] is not None]
	compiled = [row for row in native if "-c" in row["argv"]]
	linked = [row for row in native if "-c" not in row["argv"]]
	assert compiled and len(linked) == 1, (phase["argv"], native)
	link = linked[0]
	plan = link["manifest"]
	assert link["inventory_complete"]
	assert all(row["manifest"] == plan and row["manifest_path"] == link["manifest_path"] for row in native)
	assert all(Path(row["cwd"]) == Path(values["root"]) for row in native)
	cwd = Path(link["manifest_path"]).parent
	sources = plan["sources"]
	objects = [row["object"] for row in plan["files"] if row["input"]]
	assert len(sources) == len(objects) and sources
	covered = []
	# A child owns one exact contiguous input range; concurrent journal order need not be manifest order.
	for row in compiled:
		inputs = [index for index, source in enumerate(sources) if str(cwd / source) in row["argv"]]
		assert inputs and inputs == list(range(inputs[0], inputs[-1] + 1)), row
		assert all(row["argv"].index(str(cwd / sources[a])) < row["argv"].index(str(cwd / sources[b]))
			for a, b in zip(inputs, inputs[1:])), row
		assert len(inputs) == 1, row
		output_index = max(i for i, word in enumerate(row["argv"]) if word == "-o")
		assert row["argv"][output_index + 1] == str(cwd / objects[inputs[0]]), row
		covered.extend(inputs)
	assert sorted(covered) == list(range(len(sources))), covered
	assert all(str(cwd / name) not in link["argv"] and name not in link["argv"] for name in sources), link
	positions = [link["argv"].index(str(cwd / name)) for name in objects]
	assert positions == list(range(positions[0], positions[0] + len(objects)))
	assert positions[0] > link["argv"].index("none")
	assert Path(link["argv"][link["argv"].index("-o") + 1]).name == "program"
	assert rows.index(link) > max(rows.index(row) for row in compiled)
	argv = words(phase["argv"], values, groups)
	flags = []
	budget = 0
	# Check the fixture's explicit argv words without reinterpreting or rewriting any native flag.
	for index, arg in enumerate(argv):
		if arg.startswith("--cflag="):
			flags.append(arg.partition("=")[2])
		elif arg == "--cflag":
			flags.append(argv[index + 1])
		elif arg.startswith("--jobs="):
			budget = int(arg.partition("=")[2])
		elif arg == "--jobs":
			budget = int(argv[index + 1])
	assert len(compiled) <= min(budget or len(sources), len(sources))
	# Each compile and the ordered link retain all original explicit native option words.
	for row in native:
		command = row["argv"]
		assert "-ffreestanding" not in command
		cursor = 0
		for flag in flags:
			cursor = command.index(flag, cursor) + 1
	assert all("-E" not in args for args in calls), calls
	root = Path(values["root"])
	after = generation_stamps(root)
	changed = [path for path, stamp in after.items() if before.get(path) != stamp]
	# Ephemeral tests retain their link-side inventory proof; every published generation is checked strictly.
	if changed:
		assert len(changed) == 1, changed
		manifest = changed[0]
		module_inventory(manifest)
		assert json.loads(manifest.read_text()) == plan, manifest
	else:
		assert argv[0] == "test", phase


# Record only retained manifest freshness so equal-byte rebuilds still identify their newly published generation.
def generation_stamps(root):
	return {path: (path.stat().st_dev, path.stat().st_ino, path.stat().st_mtime_ns)
		for path in root.rglob("modules.json")}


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
	before = generation_stamps(root)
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
	check_calls(log, phase, values, groups, before)
	for path, old in preserved.items():
		assert entry_snapshot(root / path) == old, path
	assert all((root / path).is_file() for path in phase.get("present", [])), phase
	assert all(not (root / path).exists() for path in phase.get("absent", [])), phase
	assert not list(root.rglob(".wovec-bin.*")), phase
	if "run" in phase:
		run_program(root, root / phase["run"]["path"], phase["argv"], manifest, phase["run"])
	for path in phase.get("same_modules", []):
		left, right = path
		assert original_snapshot(root / left) == original_snapshot(root / right), path
	for consumer in phase.get("consumers", []):
		args = [*clang, *words(consumer["compile"], values, groups)]
		subprocess.run(args, cwd=root, check=True, timeout=30, capture_output=True)
		run_program(root, root / consumer["path"], phase["argv"], manifest, consumer)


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
