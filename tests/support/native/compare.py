# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare deterministic generated files while validating retained objects."""

from pathlib import Path
import sys

from artifacts import generation_snapshot


# Object bytes may contain compilation paths; compare only the authored output contract.
def main():
	if len(sys.argv) != 3:
		raise SystemExit("usage: compare.py FIRST_MANIFEST SECOND_MANIFEST")
	first, second = (Path(value) for value in sys.argv[1:])
	assert generation_snapshot(first) == generation_snapshot(second), (first, second)


if __name__ == "__main__":
	main()
