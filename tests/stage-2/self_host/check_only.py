# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check the live compiler graph without rebuilding it or publishing products."""

import hashlib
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


# Copy the active source/configuration while isolating all potential output destinations.
def check(compiler, version):
	source = Path(__file__).resolve().parents[3]
	with TemporaryDirectory(prefix="wove-self-host-check-only-") as temporary:
		root = Path(temporary)
		for name in ("stage-2", "runtime"):
			shutil.copytree(source / name, root / name)
		shutil.copyfile(source / "wovec.jsonc", root / "wovec.jsonc")
		products = ["build/wovec", "products/override"]
		for mode in ("default", "debug", "release"):
			products.extend((f"build/.wovec-cache/{mode}/wovec/bin/main.c",
				f"products/.wovec-cache/{mode}/override/bin/main.c"))
		for name in products:
			path = root / name
			path.parent.mkdir(parents=True, exist_ok=True)
			path.write_bytes(b"prior product\n")
		shutil.copyfile(version, root / "build/version.txt")
		environment = {**os.environ, "BUILD_DIR": "build",
			"WOVE_VERSION_PATH": str(root / "build/version.txt")}
		before = snapshot(root)
		commands = [
			["cc", "--check"],
			["cc", "--check", "--release"],
			["cc", "--check", "--debug", "stage-2/wovec.wove"],
			["cc", "--check", "stage-2/wovec.wove", "-o", "products/override"],
		]
		for arguments in commands:
			result = subprocess.run([str(compiler), *arguments], cwd=root,
				env=environment, capture_output=True, timeout=120)
			assert result.returncode == 0 and not result.stdout and not result.stderr, (arguments, result)
			after = snapshot(root)
			changed = sorted(key for key in before.keys() | after.keys() if before.get(key) != after.get(key))
			assert not changed, (arguments, changed)


if __name__ == "__main__":
	check(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
