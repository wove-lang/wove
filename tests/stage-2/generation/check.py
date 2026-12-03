# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check independent host-budget and original-role oracles through native and seed emission."""

import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Preserve exact empty compiler streams and the oracle's deliberate successful exit status.
def checked(command, root, expected=0):
	result = subprocess.run(command, cwd=root, capture_output=True, timeout=180)
	assert (result.returncode, result.stdout, result.stderr) == (expected, b"", b""), result


# The same pure host inputs and constant role expectations run under both compiler implementations.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	root = fixtures.parents[2]
	with TemporaryDirectory(prefix="wove-generation-plan-") as temporary:
		directory = Path(temporary)
		# Synthetic checked rows use the existing native-only field-store fixture facility; production and pure policy remain seed-compatible.
		for name in ("plan", "layout"):
			program = directory / name
			checked([compiler, "build", fixtures / (name + ".wove"), "--jobs", "1", "-o", program], root)
			checked([program], root, 42)
		seed = directory / "seed.c"
		# Use the ordinary seed frontend and exact source fixture rather than a second planner implementation.
		with seed.open("wb") as output:
			result = subprocess.run([sys.executable, "tests/stage-2/emit_source_probe.py", "--make-deps",
				directory / "seed.d", fixtures / "plan.wove"], cwd=root, stdout=output, stderr=subprocess.PIPE, timeout=60)
		assert result.returncode == 0 and not result.stderr, result.stderr
		program = directory / "seed"
		checked([os.environ.get("CLANG", "clang"), "-std=c11", "-O1", "-fno-inline-functions", "-Wall", "-Wextra", "-Werror",
			seed, "runtime/wove_runtime.c", "-Iruntime", "-o", program], root)
		checked([program], root, 42)
	print("independent host budgets, full-u32 runner widths, command capabilities and original unit owners")


if __name__ == "__main__":
	main()
