# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Resolve compiler-used nominal fieldless and empty-or-record enum forms."""

from syntax import Atom, Form, SourceError, form, identifier


# Fieldless variants use the same signed ordinal representation as Stage 2.
def read_enum(node, index):
	from compiler import Record, checked_form
	from worker_outcomes import read_outcome

	variants, = form(node, "enum", 1).operands
	choices = tuple(checked_form(choice) for choice in checked_form(variants, "variants").operands)
	# Keep the existing empty-or-record layout on its original path.
	if any(choice.operands for choice in choices):
		return read_outcome(node, index)
	name, = node.names
	return identifier(name), Record(f"wv_seed_record_{index}", {},
		tag_variants=tuple(choice.tag for choice in choices))


# Resolve variant construction through the same nominal type table used by fields and formals.
def construct(emitter, node):
	from compiler import Record

	# Quoted text retains its original string interpretation.
	if isinstance(node, Atom):
		# A quoted atom retains its original string interpretation.
		if node.quoted:
			return None
		spelling = node.text
	else:
		spelling = node.tag
	name, separator, variant = spelling.partition(":")
	kind = emitter.records.get(name) if separator else None
	# Payload outcomes consume only their declared record through the shared ownership machinery.
	if isinstance(kind, Record) and kind.worker_variants is not None:
		from worker_outcomes import construct
		return construct(emitter, node, kind, variant)
	# Other nominal operations retain their original scalar, record and native handlers.
	if not isinstance(kind, Record) or kind.tag_variants is None or variant not in kind.tag_variants:
		return None
	# A fieldless variant has no payload operands.
	if isinstance(node, Form) and node.operands:
		raise SourceError(node.line)
	return emitter.temporary(kind, f"({kind.c_name}){kind.tag_variants.index(variant)}")


# Dispatch by one captured nominal value without intercepting an enclosing loop's break or continue.
def emit_match(emitter, subject, written, node, arm_body=None):
	from compiler import checked_form

	# Expression and statement arms share declaration checks, capture and lexical dispatch.
	if arm_body is None:
		arm_body = emitter.scoped_statements
	variants = subject.kind.tag_variants
	arms = []
	seen = set()
	fallback = False
	# Compiler source uses nullary patterns and an optional final wildcard, with no payload bindings.
	for written_arm in written:
		arm = checked_form(written_arm, "case")
		pattern, *statements = arm.operands
		name = identifier(pattern)
		# Retain the seed's existing complete-match contract instead of creating an unmatched execution path.
		if fallback or name in seen or (name != "_" and name not in variants):
			raise SourceError(pattern.line)
		seen.add(name)
		fallback = name == "_"
		arms.append((name, Form("body", tuple(statements), arm.line)))
	# Exhaustive and explicit wildcard forms share ordinary lexical cleanup and movement joins.
	if not fallback and seen != set(variants):
		raise SourceError(node.line)
	incoming = emitter.moved.copy()
	continuing = []
	# Every arm starts from the same incoming ownership state and a fresh lexical scope.
	for position, (name, body) in enumerate(arms):
		emitter.moved = incoming.copy()
		last = position == len(arms) - 1
		# A final exhaustive or wildcard arm needs no repeated discriminator test.
		if last and position:
			emitter.emit_line("} else {")
		else:
			condition = "1" if name == "_" else f"{subject.c} == {variants.index(name)}"
			emitter.emit_line(("if" if position == 0 else "} else if") + f" ({condition}) {{")
			# A sole wildcard still evaluates its subject without an unused captured value.
			if name == "_":
				emitter.emit_line(f"(void){subject.c};")
		emitter.scopes.append({})
		# Only paths reaching the join contribute movement state.
		if arm_body(body):
			continuing.append(emitter.moved.copy())
	emitter.emit_line("}")
	emitter.moved = set().union(*continuing)
	return bool(continuing)
