# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check canonical bytes and original definition boundaries in both writer modes."""

from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Require empty successful compiler streams and the probe's deliberate exit status.
def checked(command, root, expected=0):
	result = subprocess.run(command, cwd=root, capture_output=True, timeout=180)
	assert result.returncode == expected and not result.stdout and not result.stderr, (
		command, result.returncode, result.stdout, result.stderr)


# Exercise real graph preparation, guard bytes, short metadata, and prototype row identity.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	root = fixtures.parents[3]
	with TemporaryDirectory(prefix="wove-canonical-catalog-") as temporary:
		# Both actual graph boundaries and synthetic row/window failures use the same public compiler.
		for name in ("probe", "ranges"):
			program = Path(temporary) / name
			checked([compiler, "bin", fixtures / (name + ".wove"), "--jobs", "1", "-o", program], root)
			checked([program], root, 42)
		# Guarded range assembly also executes under the selected native memory checks.
		program = Path(temporary) / "ranges-sanitized"
		checked([compiler, "bin", fixtures / "ranges.wove", "--jobs", "1", "-o", program,
			"--cflag=-O3", "--cflag=-fsanitize=address,undefined", "--cflag=-fno-omit-frame-pointer"], root)
		checked([program], root, 42)
	# Complete staged inputs keep the independent serial and real native linkage oracles.
	for manifest in ("parity.jsonc", "adapters-parity.jsonc", "combined-parity.jsonc"):
		subprocess.run([sys.executable, fixtures / "parity.py", compiler, compiler, fixtures / manifest],
			cwd=root, check=True, timeout=180)
	# Sanitizers can conservatively select the existing serial route; they separately check native callback/worker lifetimes.
	subprocess.run([sys.executable, fixtures.parents[1] / "cli/native/check.py", compiler, fixtures / "sanitizer.tsv"],
		cwd=root, check=True, timeout=180)
	print("canonical bytes, original definition rows, guarded capacity, and private writer mode")


if __name__ == "__main__":
	main()
