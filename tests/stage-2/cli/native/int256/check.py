# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

from decimal_boundary import check_decimal_boundaries


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check import check_manifest, manifest_rows
from check_macro_modes import numeric_facts


# The entry and bundled providers precede the sole local import in these fixtures.
def supported_rows(manifest, bundled):
	inventory = bundled.read_text(encoding="utf-8")
	first_project_file = len(re.findall(r"\(call\s+append_bundled_source\b", inventory))
	# Preserve the exact stream, including the identifier of the imported fixture.
	for row in manifest_rows(manifest):
		row[-1] = row[-1].replace("{first-project-file}", str(first_project_file))
		yield row


# Check real toolchain support before choosing the native execution or rejection cases.
def main():
	directory = Path(__file__).resolve().parent
	compiler, wide_probe, bundled = (Path(value).resolve() for value in sys.argv[1:])
	check = [sys.executable, str(directory.parent / "check.py"), str(compiler)]
	selected = os.environ.get("CLANG")
	clang = [selected] if selected else [os.environ.get("WOVE_TEST_CLANG", "clang")]
	clang = [*clang, "-O1"]
	subprocess.run([*check, directory / "unavailable.tsv"], check=True)
	# Omitted flags follow the actual toolchain, independently of explicit C23 support.
	with TemporaryDirectory(prefix="int256-native-control-") as workspace:
		control = Path(workspace) / "control"
		ordinary = subprocess.run([*clang, directory / "control.c", "-o", control], capture_output=True, timeout=30)
		# An unusable native invocation cannot establish either capability outcome.
		if ordinary.returncode == 0:
			probe = subprocess.run([*clang, wide_probe, "-o", Path(workspace) / "wide"], capture_output=True, timeout=30)
			default = next(row for row in manifest_rows(directory / "unsupported.tsv") if row[0] == "default-literal")
			# Retain the source and unsupported diagnostic unless the real native link succeeds.
			if probe.returncode == 0:
				default[3], default[7] = "0", "-"
			check_manifest(compiler, directory, [default])
	clang = [*clang, "-std=c23"]
	# A control link distinguishes missing 256-bit support from an unavailable C23 toolchain.
	with TemporaryDirectory(prefix="int256-control-") as workspace:
		control = Path(workspace) / "control"
		ordinary = subprocess.run([*clang, directory / "control.c", "-o", control], capture_output=True, timeout=30)
		if ordinary.returncode:
			return
		probe = subprocess.run([*clang, wide_probe, "-o", Path(workspace) / "wide"], capture_output=True, timeout=30)
		# The control identifies whether this toolchain's linked images can run on the test host.
		try:
			native = subprocess.run([control], check=True, timeout=30).returncode == 0
		except (OSError, subprocess.CalledProcessError):
			native = False
	if probe.returncode:
		# The native-default case was qualified under its own effective options above.
		check_manifest(compiler, directory, [row for row in manifest_rows(directory / "unsupported.tsv") if row[0] != "default-literal"])
	elif native:
		check_manifest(compiler, directory, supported_rows(directory / "supported.tsv", bundled))
		check_decimal_boundaries(compiler, clang)
		# Only run mixed fixtures for the floating formats exposed by this target.
		facts = numeric_facts(clang, "c23")
		if facts["__FLT16_MANT_DIG__"] == 11:
			subprocess.run([*check, directory / "float-half.tsv"], check=True)
		if facts["__LDBL_MANT_DIG__"] == 64:
			subprocess.run([*check, directory / "float-f80.tsv"], check=True)
		if facts["__LDBL_MANT_DIG__"] == 113 or (facts["__SIZEOF_FLOAT128__"] > 0):
			subprocess.run([*check, directory / "float-f128.tsv"], check=True)
	else:
		print("C23 _BitInt(256) native execution skipped: selected Clang targets another architecture.")


if __name__ == "__main__":
	main()
