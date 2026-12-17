# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check the live compiler graph without rebuilding it or publishing products."""

import hashlib
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
from tempfile import TemporaryDirectory


# Record all paths and existing file identities, bytes and publication timestamps.
def snapshot(root):
	result = {}
	for path in root.rglob("*"):
		info = path.lstat()
		key = str(path.relative_to(root))
		if path.is_symlink():
			result[key] = (info.st_mode, info.st_ino, os.readlink(path))
		elif path.is_file():
			result[key] = (info.st_mode, info.st_ino, info.st_mtime_ns,
				hashlib.sha256(path.read_bytes()).digest())
		else:
			assert stat.S_ISDIR(info.st_mode), path
			result[key] = (info.st_mode,)
	return result


# Check-only success permits structured nonfatal warnings but never errors or unrelated stderr.
def check_warnings(arguments, result):
	assert result.returncode == 0 and not result.stdout, (arguments, result)
	for line in result.stderr.splitlines():
		record = json.loads(line)
		assert record.keys() in (
			{"code", "severity", "message", "location", "reason", "resolved_type"},
			{"code", "severity", "message", "location", "reason", "resolved_type", "help"}), (arguments, record)
		assert record["code"] == 1 and record["severity"] == "warning", (arguments, record)
		assert record["reason"] == "conversion.same_type" and record["resolved_type"], (arguments, record)
		location = record["location"]
		assert location.keys() == {"kind", "file", "start", "end"}, (arguments, record)
		assert location["kind"] == "source" and location["file"], (arguments, record)
		assert 0 <= location["start"] < location["end"], (arguments, record)


# Retain existing products across every explicit and configured check-only mode.
def check(compiler, version, library_inputs):
	source = Path(__file__).resolve().parents[3]
	with TemporaryDirectory(prefix="wove-self-host-check-only-") as temporary:
		root = Path(temporary)
		# Keep the compiler and native runtime complete in the isolated project.
		for name in ("stage-2", "runtime", "worker"):
			shutil.copytree(source / name, root / name)
		# Use the same library sources that Make tracks for compiler builds.
		for name in library_inputs:
			(root / name).parent.mkdir(parents=True, exist_ok=True)
			shutil.copyfile(source / name, root / name)
		shutil.copyfile(source / "wovec.jsonc", root / "wovec.jsonc")
		products = ["build/wovec", "products/override"]
		for mode in ("default", "debug", "release"):
			# Retain a complete old module generation, including stable debug objects.
			for output, name in (("build", "wovec"), ("products", "override")):
				generation = ".wovec-bin.prior/objects" if mode == "debug" else "modules"
				products.extend(f"{output}/.wovec-cache/{mode}/{name}/bin/{generation}/{artifact}"
					for artifact in ("prior.c", "prior.h", "prior.o", "modules.json"))
		for name in products:
			path = root / name
			path.parent.mkdir(parents=True, exist_ok=True)
			path.write_bytes(b"prior product\n")
		shutil.copyfile(version, root / "build/version.txt")
		environment = {**os.environ, "BUILD_DIR": "build",
			"WOVE_VERSION_PATH": str(root / "build/version.txt")}
		before = snapshot(root)
		commands = [
			["check"],
			["check", "--release"],
			["check", "--debug", "stage-2/wovec.wove"],
			["check", "stage-2/wovec.wove"],
		]
		for arguments in commands:
			result = subprocess.run([str(compiler), *arguments], cwd=root,
				env=environment, capture_output=True, timeout=120)
			check_warnings(arguments, result)
			after = snapshot(root)
			changed = sorted(key for key in before.keys() | after.keys() if before.get(key) != after.get(key))
			assert not changed, (arguments, changed)


if __name__ == "__main__":
	check(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3:])
