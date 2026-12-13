# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Map Boolean-result operator aliases to the seed's existing operation names."""


# Normalize only the agreed comparison and logical suffixes, never arbitrary predicates.
def boolean_alias(operation: str) -> str | None:
	# Existing spellings keep their established parsing path.
	if not operation.endswith("?"):
		return None
	name = operation[:-1]
	# Logical aliases normalize only to the existing Boolean operator names.
	if name in {"and", "or", "not"}:
		return name
	# Preferred inequality names retain equality negation and the optional zero operand.
	if name in {"ne", "nez"}:
		return "not-eq" + ("z" if name.endswith("z") else "")
	negated = name.startswith("not-")
	predicate = name[4:] if negated else name
	zero = predicate.endswith("z")
	predicate = predicate[:-1] if zero else predicate
	predicate = {"lte": "le", "gte": "ge"}.get(predicate, predicate)
	# Other bool-returning families and unknown question-mark names stay outside this alias set.
	if predicate not in {"eq", "lt", "le", "gt", "ge"}:
		return None
	return ("not-" if negated else "") + predicate + ("z" if zero else "")


# Require the marker only for the existing Boolean-result surface vocabulary.
def requires_boolean_marker(operation: str, *, logical: bool = False) -> bool:
	alias = boolean_alias(operation + "?")
	return alias is not None and (logical or alias not in {"and", "or", "not"})
