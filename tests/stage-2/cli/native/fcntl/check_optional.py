# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_macro_modes import macro_inventory

# Ask Clang about the finite manifest-owned macro names through its JSON enum output.
def fcntl_names(clang, names):
	flags = ("-D_GNU_SOURCE", "-D_DARWIN_C_SOURCE")
	if sys.platform == "linux":
		flags += ("-include", "unistd.h")
	return {name.decode() for name in macro_inventory(tuple(clang), "c11", "fcntl.h", flags, tuple(names))}


# Exercise the selected C spelling through an aliased value in a relocated compiler.
def check_member(compiler, stage, template, name, expected, available):
	project = stage / name
	project.mkdir()
	source = template.replace(b"TEST_CONSTANT", name.encode()).replace(b"TEST_VALUE", expected.encode())
	(project / "main.wove").write_bytes(source)
	# Available definitions must compile, link, and yield the header's audited value.
	if available:
		result = subprocess.run([compiler, "bin", "main.wove", "-o", "probe",
			"--cflag=-Wall", "--cflag=-Wextra", "--cflag=-Wpedantic", "--cflag=-Werror"],
			cwd=project, capture_output=True, timeout=30)
		assert result.returncode == 0, (name, result.stderr)
		probe = subprocess.run([project / "probe"], cwd=project, timeout=30)
		assert probe.returncode == 42, (name, probe.returncode)
		return
	# Wove accepts the trusted declaration; the actual missing native constant belongs to Clang.
	checked = subprocess.run([compiler, "cc", "--check", "main.wove"], cwd=project, capture_output=True, timeout=30)
	assert checked.returncode == 0 and not checked.stderr, (name, checked)
	result = subprocess.run([compiler, "bin", "main.wove", "-o", "probe"],
		cwd=project, capture_output=True, timeout=30)
	assert result.returncode == 1 and b'"code":68' in result.stderr and b'error:' in result.stderr, (name, result)


# Check each optional member with the installed compiler and host SDK.
def main():
	fixtures = Path(__file__).resolve().parent
	compiler = Path(sys.argv[1]).resolve()
	template = (fixtures / "optional.wove").read_bytes()
	clang = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	names = fcntl_names(clang, [line.split("\t")[1] for line in (fixtures / "optional.tsv").read_text().splitlines()
		if line and not line.startswith("#") and line.split("\t")[0] == sys.platform])
	# Keep the native working directory independent of any source checkout.
	with TemporaryDirectory(prefix="wove-fcntl-optional-") as directory:
		stage = Path(directory)
		installed = stage / compiler.name
		shutil.copy2(compiler, installed)
		# Only the active platform exposes each member's Wove declaration.
		for line in (fixtures / "optional.tsv").read_text().splitlines():
			# Ignore copyright and column labels.
			if not line or line.startswith("#"):
				continue
			platform, name, expected = line.split("\t")
			# Check the selected platform's declared members against the live SDK.
			if platform == sys.platform:
				check_member(installed, stage, template, name, expected, name in names)


if __name__ == "__main__":
	main()
