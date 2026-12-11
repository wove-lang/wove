# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Lower compiler-used single-payload outcomes and copyable case-query values."""

from syntax import Form, SourceError, form, identifier


# Retain the compiler-used single scalar/record payload with its authored empty alternatives.
def read_outcome(node, index):
	from compiler import C_TYPE, U32, Record, RecordField, checked_form

	variants, = form(node, "enum", 1).operands
	name, = node.names
	symbol = identifier(name)
	choices = checked_form(variants, "variants").operands
	# The actual compiler query has several empty alternatives and one typed payload.
	if symbol in C_TYPE or len(choices) < 2:
		raise SourceError(node.line)
	written = [checked_form(choice) for choice in choices]
	# Preserve authored ordinals and the existing one-payload storage contract.
	if (len({choice.tag for choice in written}) != len(written)
		or sum(bool(choice.operands) for choice in written) != 1
		or any(len(choice.operands) > 1 for choice in written)):
		raise SourceError(variants.line)
	payload = next(choice for choice in written if choice.operands)
	kind, = payload.operands
	return symbol, Record(f"wv_seed_record_{index}", {
		"tag": RecordField(U32, "wv_tag", node.line),
		"payload": RecordField(identifier(kind), "wv_job", kind.line),
	}, worker_variants=tuple((choice.tag, bool(choice.operands)) for choice in written))


# Construct the exact nominal variant, consuming an owning record through its ordinary expression.
def construct(emitter, node, kind, variant):
	from compiler import c_type

	variants = dict(kind.worker_variants)
	# Leave other nominal operations to their original handlers.
	if variant not in variants:
		return None
	operands = node.operands if isinstance(node, Form) else ()
	# A selected variant has exactly its declared record payload or no operands.
	if len(operands) != int(variants[variant]):
		raise SourceError(node.line)
	tag = list(variants).index(variant)
	fields = f".wv_tag = {tag}"
	# Typed evaluation retains explicit moves and rejects copies of owning payloads.
	if operands:
		payload = emitter.typed(operands[0], kind.fields["payload"].kind)
		fields += f", .wv_job = {payload.c}"
	return emitter.temporary(kind, f"({c_type(kind)}){{{fields}}}")


# Match the exact alternatives once, preserving existing owning payload extraction and cleanup.
def emit_match(emitter, subject, written, node):
	from compiler import Binding, Value, c_type, checked_form, owns

	variants = dict(subject.kind.worker_variants)
	arms = []
	seen = set()
	fallback = False
	# Resolve exact variant names and the single payload binding before emitting either arm.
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
			kind = subject.kind.fields["payload"].kind
			payload = Value(kind, f"{subject.c}.wv_job")
			# Copyable PID outcomes retain their original value-only binding behavior.
			if owns(kind):
				payload = emitter.temporary(kind, payload.c)
				emitter.emit_line(f"{subject.c}.wv_job = ({c_type(kind)}){{0}};")
			emitter.scopes[-1][binding] = Binding(payload)
		if emitter.scoped_statements(body):
			continuing.append(emitter.moved.copy())
	emitter.emit_line("}")
	emitter.moved = set().union(*continuing)
	return bool(continuing)
