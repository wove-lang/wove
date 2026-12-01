# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check production native fault output at ordinary and full-width byte spans."""

import subprocess
import sys


# Both faults must preserve their exact file identity and half-open byte coordinates.
def main():
	# Separate children retain each fault's complete stderr before comparing it.
	for args, expected in (
		([], b"file 7 bytes [0,2): runtime error: optional value is absent\n"),
		(["maximum"], b"file -1 bytes [4294967295,4294967295): runtime error: optional value is absent\n"),
	):
		result = subprocess.run([sys.argv[1], *args], capture_output=True, timeout=30)
		assert result.returncode == 1, (args, result)
		assert result.stdout == b"", (args, result.stdout)
		assert result.stderr == expected, (args, result.stderr, expected)


# Keep importing this helper free of native side effects.
if __name__ == "__main__":
	main()
