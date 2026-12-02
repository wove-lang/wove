# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Distribute the full Make work inventory without changing context identities."""

import sys


# Round-robin intact context units and auxiliary targets from one shared inventory.
def select_work(index, count, inventory):
	index, count = int(index), int(count)
	if count < 1 or not 1 <= index <= count:
		raise ValueError("header CI partition requires COUNT > 0 and 1 <= INDEX <= COUNT")
	if not inventory or len(set(inventory)) != len(inventory):
		raise ValueError("header CI inventory must be nonempty and contain unique targets")
	selected = inventory[index - 1::count]
	if not selected:
		raise ValueError("header CI partition selects no work")
	return selected


# Failed selection emits no targets, so Make cannot fall back to its default goal.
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
