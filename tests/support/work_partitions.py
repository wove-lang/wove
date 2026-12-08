# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Select intact Make work units from one deterministic complete inventory."""

import sys


# Keep parent recipes and their behavioral prerequisites together in one partition.
def select_work(index, count, inventory):
	index, count = int(index), int(count)
	if count < 1 or not 1 <= index <= count:
		raise ValueError("CI partition requires COUNT > 0 and 1 <= INDEX <= COUNT")
	if not inventory or len(set(inventory)) != len(inventory):
		raise ValueError("CI inventory must be nonempty and contain unique targets")
	selected = inventory[index - 1::count]
	if not selected:
		raise ValueError("CI partition selects no work")
	return selected


# Invalid selection emits no goals, so recursive Make cannot run a default goal.
def main():
	try:
		if len(sys.argv) < 3:
			raise ValueError("CI partition requires INDEX COUNT and the full inventory")
		selected = select_work(sys.argv[1], sys.argv[2], sys.argv[3:])
	except ValueError as error:
		print(error, file=sys.stderr)
		return 2
	print("\n".join(selected))
	return 0


if __name__ == "__main__":
	sys.exit(main())
