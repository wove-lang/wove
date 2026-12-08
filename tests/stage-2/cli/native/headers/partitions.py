# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Rotate native header contexts before selecting complete CI work partitions."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "support"))
from work_partitions import select_work as select_units


# Rotate each contiguous header group so four CI partitions do not inherit fixed internal-index stripes.
def rotated_work(inventory):
	ordered = []
	index = group = 0
	while index < len(inventory):
		prefix, separator, context = inventory[index].rpartition("/")
		if prefix.startswith("test-native-header/") and separator:
			end = index + 1
			while end < len(inventory) and inventory[end].rpartition("/")[0] == prefix:
				end += 1
			block = inventory[index:end]
			rotation = group % len(block)
			ordered.extend(block[-rotation:] + block[:-rotation])
			group += 1
			index = end
		else:
			ordered.append(inventory[index])
			index += 1
	return ordered


# The selected context's original denominator and auxiliary work remain unchanged.
def select_work(index, count, inventory):
	return select_units(index, count, rotated_work(inventory))


# Fail before recursive Make can interpret an empty selection as its default goal.
def main():
	try:
		if len(sys.argv) < 3:
			raise ValueError("header CI partition requires INDEX COUNT and the full inventory")
		selected = select_work(sys.argv[1], sys.argv[2], sys.argv[3:])
	except ValueError as error:
		print(error, file=sys.stderr)
		return 2
	print("\n".join(selected))
	return 0


if __name__ == "__main__":
	sys.exit(main())
