# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check native debug provenance through manifests, opaque digests, and LLDB facts."""

import hashlib
import json
from pathlib import Path
import subprocess
import sys

from artifacts import module_inventory


# Compare the complete captured inventory without decoding generated C or headers.
def captured(prefix):
	rows = [json.loads(path.read_text()) for path in prefix.parent.glob(prefix.name + ".*.json")]
	assert rows and all(row == rows[0] for row in rows), prefix
	return rows[0]


# Find the unique native generation from complete recorded compilation or link arguments.
def generation(log, retained):
	calls = [json.loads(line) for line in log.read_text().splitlines()]
	paths = set()
	# Only exact recorded input and object paths identify a generation; no option language is interpreted.
	for call in calls:
		for word in call:
			path = Path(word)
			if retained and path.suffix == ".o" and (path.parent / "modules.json").is_file():
				paths.add(path.parent)
			elif not retained and "-c" in call and path.name == "modules":
				paths.add(path.parent)
	assert len(paths) == 1, paths
	return next(iter(paths))


# Ask the debugger for source locations and require its returned files to belong to the exact retained inventory.
def check_sources(binary, directory):
	manifest = directory / "modules.json"
	inputs = module_inventory(manifest)
	assert inputs and not (directory / "program.dSYM").exists()
	document = json.loads(manifest.read_text())
	names = {row["name"] for row in document["files"]}
	# Both generated entry and runtime frames must retain resolvable source and actual native objects.
	for symbol in ("main", "wvrt_run_host_entry"):
		result = subprocess.run(["lldb", "--batch", "-o", "source list -n " + symbol, str(binary)],
			capture_output=True, text=True, check=True)
		files = [Path(line.removeprefix("File: ")) for line in result.stdout.splitlines() if line.startswith("File: ")]
		assert len(files) == 1 and files[0].parent == directory and files[0].name in names, result.stdout
		assert files[0].is_file() and files[0].stat().st_size > 0, files
		assert "error:" not in result.stderr, result.stderr


# Dispatch small checks used by the shell-owned compile, rollback, and native debugger phases.
def main():
	mode, *arguments = sys.argv[1:]
	paths = list(map(Path, arguments))
	if mode in ("retained", "stage"):
		print(generation(paths[0], mode == "retained"))
	elif mode == "object":
		inputs = module_inventory(paths[0] / "modules.json")
		document = json.loads((paths[0] / "modules.json").read_text())
		objects = [paths[0] / row["object"] for row in document["files"] if row["input"]]
		assert objects and all(path.stat().st_size > 0 for path in [*inputs, *objects]), paths[0]
		print(objects[0])
	elif mode == "last-compile":
		module_inventory(paths[0] / "modules.json")
		document = json.loads((paths[0] / "modules.json").read_text())
		rule = json.loads("\n".join(line for line in paths[1].read_text().splitlines() if not line.lstrip().startswith("//")))
		assert rule["when_all"] == ["-c", "-o"] and "occurrence" not in rule, rule
		rule["occurrence"] = len(document["sources"])
		print(json.dumps(rule))
	elif mode == "same":
		actual = captured(paths[0])
		document = json.loads((paths[1] / "modules.json").read_text())
		expected = {row["name"]: hashlib.sha256((paths[1] / row["name"]).read_bytes()).hexdigest()
			for row in document["files"]}
		assert actual == expected, (actual.keys(), expected.keys())
	elif mode == "different":
		document = json.loads((paths[1] / "modules.json").read_text())
		previous = {row["name"]: hashlib.sha256((paths[1] / row["name"]).read_bytes()).hexdigest()
			for row in document["files"]}
		assert captured(paths[0]) != previous
	elif mode == "database":
		document = json.loads((paths[1] / "modules.json").read_text())
		rows = [json.loads(line.rstrip().removesuffix(",")) for line in paths[0].read_text().splitlines() if line.strip()]
		assert len(rows) == len(document["sources"]), rows
		expected = {row["name"]: row["object"] for row in document["files"] if row["input"]}
		assert {Path(row["file"]).name: Path(row["output"]).name for row in rows} == expected
	elif mode == "sources":
		check_sources(paths[0].resolve(), paths[1].resolve())
	else:
		raise ValueError(mode)


if __name__ == "__main__":
	main()
