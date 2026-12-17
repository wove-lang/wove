# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Lower authored payload-enum schemas and copyable case-query matches."""

from syntax import Form, SourceError, form, identifier


# Retain each authored alternative and its actual payload field without a second semantic role domain.
def read_outcome(node, index):
	from compiler import C_TYPE, U32, Record, RecordField, checked_form

	variants, = form(node, "enum", 1).operands
	name, = node.names
	symbol = identifier(name)
	choices = checked_form(variants, "variants").operands
	# Payload enums retain at least two alternatives and exactly one type per nonempty alternative.
	if symbol in C_TYPE or len(choices) < 2:
		raise SourceError(node.line)
	written = [checked_form(choice) for choice in choices]
	# Names and payload arity are declaration facts; layout validation later checks resolved payload types.
	if (len({choice.tag for choice in written}) != len(written)
		or not any(choice.operands for choice in written)
		or any(len(choice.operands) > 1 for choice in written)):
		raise SourceError(variants.line)
	fields = {"tag": RecordField(U32, "wv_tag", node.line)}
	multiple = sum(bool(choice.operands) for choice in written) > 1
	alternatives = []
	# Each discriminator is its authored ordinal and selects only its declaration-owned payload.
	for ordinal, choice in enumerate(written):
		key = None
		# Unit alternatives have no payload field or inactive value to inspect.
		if choice.operands:
			kind, = choice.operands
			key = f"variant_{ordinal}" if multiple else "payload"
			member = f"wv_payload.wv_case_{ordinal}" if multiple else "wv_job"
			fields[key] = RecordField(identifier(kind), member, kind.line)
		alternatives.append((choice.tag, key))
	return symbol, Record(f"wv_seed_record_{index}", fields, payload_variants=tuple(alternatives))

# Construct the exact nominal variant, consuming an owning record through its ordinary expression.
def construct(emitter, node, kind, variant):
	from compiler import c_type

	variants = dict(kind.payload_variants)
	# Leave other nominal operations to their original handlers.
	if variant not in variants:
		return None
	operands = node.operands if isinstance(node, Form) else ()
	# A selected variant has exactly its declared record payload or no operands.
	if len(operands) != int(variants[variant] is not None):
		raise SourceError(node.line)
	tag = list(variants).index(variant)
	fields = f".wv_tag = {tag}"
	# Typed evaluation retains explicit moves and rejects copies of owning payloads.
	if operands:
		member = kind.fields[variants[variant]]
		payload = emitter.typed(operands[0], member.kind)
		fields += f", .{member.c_name} = {payload.c}"
	return emitter.temporary(kind, f"({c_type(kind)}){{{fields}}}")


# Match the exact alternatives once, preserving existing owning payload extraction and cleanup.
def emit_match(emitter, subject, written, node, arm_body=None):
	from compiler import Binding, Value, c_type, checked_form, owns

	# Keep payload binding and ownership behavior shared with boolean expression arms.
	if arm_body is None:
		arm_body = emitter.scoped_statements
	variants = dict(subject.kind.payload_variants)
	arms = []
	seen = set()
	fallback = False
	# Resolve exact variant names and each selected payload binding before emitting any arm.
	for written_arm in written:
		arm = checked_form(written_arm, "case")
		if not arm.operands:
			raise SourceError(arm.line)
		pattern, *statements = arm.operands
		name = identifier(pattern)
		# A final copyable wildcard ignores its payload; owning outcomes keep their exhaustive-only slice.
		if fallback or name in seen or (name != "_" and name not in variants) or (name == "_" and owns(subject.kind)):
			raise SourceError(pattern.line)
		seen.add(name)
		fallback = name == "_"
		binding = None
		# Only an explicitly selected payload variant introduces a binding.
		if name != "_" and variants[name]:
			if not statements:
				raise SourceError(arm.line)
			let, *statements = statements
			let = form(let, "let", 0)
			binding, = let.names
			binding = identifier(binding)
		arms.append((name, binding, Form("body", tuple(statements), arm.line)))
	# A complete case set or final copyable wildcard leaves no implicit unmatched path.
	if not fallback and seen != variants.keys():
		raise SourceError(node.line)
	incoming = emitter.moved.copy()
	continuing = []
	names = list(variants)
	# Each exhaustive arm starts with the same outer ownership state and a fresh local scope.
	for position, (name, binding, body) in enumerate(arms):
		emitter.moved = incoming.copy()
		# Empty middle alternatives retain their authored discriminator instead of becoming a catch-all.
		if position == 0:
			condition = "1" if name == "_" else f"{subject.c}.wv_tag == {names.index(name)}"
			emitter.emit_line(f"if ({condition}) {{")
			# An ignored copyable subject is still evaluated exactly once without an unused local.
			if name == "_":
				emitter.emit_line(f"(void){subject.c};")
		elif position == len(arms) - 1:
			emitter.emit_line("} else {")
		else:
			emitter.emit_line(f"}} else if ({subject.c}.wv_tag == {names.index(name)}) {{")
		emitter.scopes.append({})
		# Owning payloads leave their subject slot empty before any arm can return or move them.
		if binding is not None:
			member = subject.kind.fields[variants[name]]
			kind = member.kind
			payload = Value(kind, f"{subject.c}.{member.c_name}")
			# Copyable PID outcomes retain their original value-only binding behavior.
			if owns(kind):
				payload = emitter.temporary(kind, payload.c)
				emitter.emit_line(f"{subject.c}.{member.c_name} = ({c_type(kind)}){{0}};")
			emitter.scopes[-1][binding] = Binding(payload)
		if arm_body(body):
			continuing.append(emitter.moved.copy())
	emitter.emit_line("}")
	emitter.moved = set().union(*continuing)
	return bool(continuing)
