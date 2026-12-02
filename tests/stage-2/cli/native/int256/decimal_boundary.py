# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check real generated decimal formatters after the native 256-bit capability gate."""

import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
from tempfile import TemporaryDirectory


# Emit through the public compiler and test the actual private formatter functions in one C unit.
def check_decimal_boundaries(compiler, clang):
	directory = Path(__file__).resolve().parent
	repository = directory.parents[4]
	runtime = repository / "runtime"
	# Fixture and production source copies keep every import inside this isolated project.
	with TemporaryDirectory(prefix="decimal-256-boundary-") as workspace:
		root = Path(workspace)
		shutil.copyfile(directory / "decimal-boundary.wove", root / "main.wove")
		shutil.copyfile(repository / "stage-2/text/decimal_256.wove", root / "decimal_256.wove")
		shutil.copyfile(repository / "stage-2/text/bytes.wove", root / "bytes.wove")
		shutil.copyfile(directory / "decimal-boundary.c", root / "decimal-boundary.c")
		env = {**os.environ, "CLANG": clang[0]}
		subprocess.run([compiler, "cc", "main.wove", "--cstd=c23", "-o", "decimal-generated.c"],
			cwd=root, env=env, check=True, capture_output=True, timeout=30)
		generated = (root / "decimal-generated.c").read_text()
		names = []
		# Bind only unique generated identifiers for these two source declarations.
		for signedness in ("u", "i"):
			matches = set(re.findall(r"\b([A-Za-z_][A-Za-z_0-9]*_write_decimal_" + signedness + r"256)\s*\(", generated))
			assert len(matches) == 1, (signedness, matches)
			names.append(f"#define WOVE_DECIMAL_{signedness.upper()}256 {matches.pop()}\n")
		(root / "decimal-boundary-names.h").write_text("".join(names))
		flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", "-O1"))
		subprocess.run([*clang, *flags, "-I", runtime, "decimal-boundary.c",
			runtime / "wove_runtime.c", "-o", "decimal-boundary"],
			cwd=root, check=True, capture_output=True, timeout=60)
		result = subprocess.run([root / "decimal-boundary"], capture_output=True, timeout=30)
		assert (result.returncode, result.stdout, result.stderr) == (42, b"", b""), result
