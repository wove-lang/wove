# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Select intact Make work units from one deterministic complete inventory."""

import sys


# Approximate relative costs from four-worker Make timings, including prerequisite builds.
# Hints only affect placement. Make supplies the complete inventory, including new cases.
WEIGHTS = {
	"test-native-module-artifacts": 145,
	"test-native-emission-catalog": 70,
	"test-native/cases.tsv": 70,
	"test-native-format-graph-diagnostics": 60,
	"test-native/expression-receiver/cases.tsv": 55,
	"test-stage-2-prepared-entry": 50,
	"test-native/dependent-generic-fields/cases.tsv": 50,
	"test-native/count-products/cases.tsv": 45,
	"test-native/place-set/cases.tsv": 45,
	"test-native-split": 40,
	"test-native-generic-integer-facts": 80,
	"test-native-generic-owner-facts": 80,
	"test-native/indexed-field-loans/cases.tsv": 55,
	"test-native/aggregate-provenance/cases.tsv": 50,
	"test-native-optional-storage-ledgers": 40,
	"test-native/owned-array-field-stores/cases.tsv": 40,
	"test-native-numeric": 20,
	"test-stage-2-diagnostics": 200,
	"test-stage-2-byte-spans": 110,
	"test-stage-2-format-canonical": 80,
	"test-native-inspect": 45,
	"test-inspect-expressions": 25,
	"test-inspect-aliases": 20,
	"test-native-scalar-observation": 20,
	"test-stage-2-json": 15,
	"test-stage-2-cli": 15,
}

# Keep shared driver and probe builds together. Each cost includes its setup once.
SHARED = {
	"interfaces": (160, {"test-native-module-ownership", "test-native-module-interfaces"}),
	"formatter": (120, {"test-native-fmt", "test-stage-2-compile-environment"}),
	"receivers": (15, {"test-native-head-chains", "test-native-variadic-operations"}),
	"callables": (175, {"test-stage-2-callable-storage-keys", "test-native/native-scalar-callables/cases.tsv",
		"test-native/callable-storage/cases.tsv", "test-native/callable_aliases/cases.tsv",
		"test-native/fixed-field-read/cases.tsv", "test-native/function_values/cases.tsv", "test-native-entries"}),
	"library": (230, {"test-native-library", "test-native-byte-snapshot-failures",
		"test-native-packed-snapshot-failures", "test-native/callbacks/cases.tsv",
		"test-native/descriptor-provenance/cases.tsv", "test-native/record-options/cases.tsv",
		"test-native/retained-callback/cases.tsv", "test-native/string-macros/cases.tsv",
		"test-native-macro-modes", "test-native-wait-header-facts"}),
}


# Charge each shared build once and use a typical small recipe cost for new work.
def weight(key):
	if key in SHARED:
		return SHARED[key][0]
	if key.startswith("test-native-parallel-"):
		return 60
	return WEIGHTS.get(key, 8)


# Place the largest units first and use inventory order to resolve equal costs.
def distribute(count, inventory):
	units = {}
	# Gather only supplied roots. A placement hint never adds a target to the inventory.
	for target in inventory:
		key = next((name for name, (_, members) in SHARED.items() if target in members), target)
		# Native graph readers share the source scanner with library units.
		if target.startswith("test-graph/"):
			key = "library"
		units.setdefault(key, []).append(target)
	loads = [0] * count
	buckets = [[] for _ in loads]
	# Start expensive work early so Make can overlap prerequisites with shorter tests.
	for key in sorted(units, key=weight, reverse=True):
		slot = loads.index(min(loads))
		buckets[slot].extend(units[key])
		loads[slot] += weight(key)
	return buckets


# Keep parent recipes and their behavioral prerequisites together in one partition.
def select_work(index, count, inventory, *, balance=False):
	index, count = int(index), int(count)
	if count < 1 or not 1 <= index <= count:
		raise ValueError("CI partition requires COUNT > 0 and 1 <= INDEX <= COUNT")
	if not inventory or len(set(inventory)) != len(inventory):
		raise ValueError("CI inventory must be nonempty and contain unique targets")
	if balance and count > len(inventory):
		raise ValueError("CI partition selects no work")
	# The header scheduler already rotates its four contexts before striding.
	selected = distribute(count, inventory)[index - 1] if balance else inventory[index - 1::count]
	if not selected:
		raise ValueError("CI partition selects no work")
	return selected


# Invalid selection emits no goals, so recursive Make cannot run a default goal.
def main():
	try:
		if len(sys.argv) < 3:
			raise ValueError("CI partition requires INDEX COUNT and the full inventory")
		selected = select_work(sys.argv[1], sys.argv[2], sys.argv[3:], balance=True)
	except ValueError as error:
		print(error, file=sys.stderr)
		return 2
	print("\n".join(selected))
	return 0


if __name__ == "__main__":
	sys.exit(main())
