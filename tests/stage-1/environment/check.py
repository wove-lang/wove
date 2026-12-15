# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run manifest-owned seed compilation, dependency and static-artifact checks."""

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Expand tool groups while retaining every ordinary argument's exact boundaries.
def arguments(items, tools, values):
	return [word for item in items for word in (tools[item] if item in tools else [item.format_map(values)])]


# Apply per-command changes to a private environment, including explicit removal.
def environment(base, changes, values):
	result = dict(base)
	for name, value in changes.items():
		if value is None:
			result.pop(name, None)
		else:
			result[name] = value.format_map(values)
	return result


# Copy source fixtures and generate exact text or raw bytes specified by the manifest.
def stage_files(root, fixtures, entries):
	for name, data in entries.items():
		path = root / name
		path.parent.mkdir(parents=True, exist_ok=True)
		if isinstance(data, str):
			shutil.copyfile(fixtures / data, path)
		elif "symlink" in data:
			path.symlink_to(data["symlink"])
		else:
			path.write_bytes(data["text"].encode() if "text" in data else bytes.fromhex(data["hex"]))


# Execute the declared phases and verify outputs without evaluating Wove behavior in the host runner.
def check_case(case, settings, fixtures, tools, runtime):
	with TemporaryDirectory(prefix="wove-seed-environment-") as work:
		root = Path(work)
		values = {"root": str(root), "runtime": str(runtime), "seed": tools["{seed}"][1], "python": sys.executable}
		stage_files(root, fixtures, settings.get("files", {}) | case.get("files", {}))
		env = environment(os.environ, settings.get("env", {}) | case.get("env", {}), values)
		for phase in case.get("phases", settings["phases"]):
			for name in phase.get("remove", []):
				(root / name).unlink()
			command = arguments(phase["argv"], tools, values)
			result = subprocess.run(command, cwd=root, env=environment(env, phase.get("env", {}), values),
				capture_output=True, timeout=45)
			assert result.returncode == phase.get("exit", 0), (case["name"], command, result)
			assert result.stderr == phase.get("stderr", "").encode(), (case["name"], command, result.stderr)
			if "stdout_file" in phase:
				(root / phase["stdout_file"]).write_bytes(result.stdout)
			else:
				assert result.stdout == phase.get("stdout", "").encode(), (case["name"], result.stdout)
		for name, expected in case.get("inspect", {}).items():
			data = (root / name).read_text()
			assert all(re.search(pattern, data) for pattern in expected.get("matches", [])), (case["name"], name, data)
			assert not any(re.search(pattern, data) for pattern in expected.get("omits", [])), (case["name"], name, data)
			if "text" in expected:
				assert data == expected["text"], (case["name"], name, data)


# Keep compiler paths and all case inputs outside the isolated project being compiled.
def main(seed, runtime, manifest):
	settings = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
	tools = {"{seed}": [sys.executable, str(seed)], "{clang}": [os.environ.get("WOVE_TEST_CLANG", "clang")]}
	for case in settings["cases"]:
		check_case(case, settings, manifest.parent, tools, runtime)
		print(case["name"], flush=True)


if __name__ == "__main__":
	main(*(Path(value).resolve() for value in sys.argv[1:]))
