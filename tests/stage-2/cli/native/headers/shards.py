# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Assign complete standard/feature contexts without splitting macro-cache keys."""

STANDARDS = ("c11", "c17", "c23")


# Keep the existing four-operand runner invocation as the unsharded form.
def parse_shard(arguments):
	# An omitted selection retains every case in the original order.
	if not arguments:
		return 0, 1
	# Explicit selections always provide both index and count.
	if len(arguments) != 2:
		raise ValueError("header shard requires INDEX COUNT")
	index, count = map(int, arguments)
	# Invalid selections must fail before a runner can silently omit work.
	if count < 1 or not 0 <= index < count:
		raise ValueError("header shard requires COUNT > 0 and 0 <= INDEX < COUNT")
	return index, count


# Duplicate profile labels with the same flags must retain one cache owner.
def context_owners(profiles, count):
	owners = {}
	# Profile-major assignment spreads each profile's three standards across workers.
	for _, flags in profiles:
		# The execution loop can retain its original order independently of ownership.
		for standard in STANDARDS:
			key = standard, tuple(flags)
			# A label alias does not create another owner or another macro query.
			if key not in owners:
				owners[key] = len(owners) % count
	return owners
