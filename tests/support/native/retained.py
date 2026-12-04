# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare retained files or complete generation trees as opaque artifacts."""

import hashlib
from pathlib import Path
import sys


# Record bytes and freshness independently without interpreting native source or objects.
def snapshot(root):
	paths = [root, *sorted(root.rglob("*"))] if root.is_dir() else [root]
	result = {}
	# Relative paths make the independent saved tree comparable with the actual retained generation.
	for path in paths:
		key = str(path.relative_to(root))
		info = path.stat()
		result[key] = (info.st_mode, info.st_mtime_ns,
			hashlib.sha256(path.read_bytes()).digest() if path.is_file() else None)
	return result


# Support unchanged rebuilds, changed input adoption, and byte-only stage comparisons.
def main():
	mode, left, right = sys.argv[1:]
	a, b = snapshot(Path(left)), snapshot(Path(right))
	if mode == "same":
		assert a == b, (mode, left, right)
	elif mode == "equal":
		assert {k: (v[0], v[2]) for k, v in a.items()} == {k: (v[0], v[2]) for k, v in b.items()}, (left, right)
	elif mode == "different":
		assert {k: v[2] for k, v in a.items()} != {k: v[2] for k, v in b.items()}, (left, right)
	elif mode == "newer":
		assert any(k not in b or v[1] > b[k][1] for k, v in a.items()), (left, right)
	else:
		raise ValueError(mode)


if __name__ == "__main__":
	main()
