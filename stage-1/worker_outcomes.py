# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Lower the copyable two-variant submission outcome used by native PID jobs."""

from syntax import Form, SourceError, form, identifier


# Retain a nominal empty-or-record outcome without adding general seed enum support.
def read_outcome(node, index):
	from compiler import C_TYPE, U32, Record, RecordField, checked_form

	variants, = form(node, "enum", 1).operands
	name, = node.names
	symbol = identifier(name)
	choices = checked_form(variants, "variants").operands
	# The shared consumer needs exactly one empty and one single-record variant.
	if symbol in C_TYPE or len(choices) != 2:
		raise SourceError(node.line)
	written = [checked_form(choice) for choice in choices]
	# Preserve authored tag order and reject duplicate or multi-payload variants.
	if written[0].tag == written[1].tag or sorted(len(choice.operands) for choice in written) != [0, 1]:
		raise SourceError(variants.line)
	payload = next(choice for choice in written if choice.operands)
	kind, = payload.operands
	return symbol, Record(f"wv_seed_record_{index}", {
		"tag": RecordField(U32, "wv_tag", node.line),
		"payload": RecordField(identifier(kind), "wv_job", kind.line),
	}, worker_variants=tuple((choice.tag, bool(choice.operands)) for choice in written))


# Match both copyable variants once, with ordinary lexical cleanup in each selected arm.
def emit_match(emitter, subject, written, node):
	from compiler import Binding, Value, checked_form

	variants = dict(subject.kind.worker_variants)
	arms = []
	seen = set()
	# Resolve exact variant names and the single payload binding before emitting either arm.
	for written_arm in written:
		arm = checked_form(written_arm, "case")
		if not arm.operands:
			raise SourceError(arm.line)
		pattern, *statements = arm.operands
		name = identifier(pattern)
		if name not in variants or name in seen:
			raise SourceError(pattern.line)
		seen.add(name)
		binding = None
		# Only the payload variant introduces a binding, immediately after its pattern.
		if variants[name]:
			if not statements:
				raise SourceError(arm.line)
			let, *statements = statements
			let = form(let, "let", 0)
			binding, = let.names
			binding = identifier(binding)
		arms.append((name, binding, Form("body", tuple(statements), arm.line)))
	# The used statement form is exhaustive and has no implicit unmatched path.
	if seen != variants.keys():
		raise SourceError(node.line)
	incoming = emitter.moved.copy()
	continuing = []
	names = list(variants)
	# Each exhaustive arm starts with the same outer ownership state and a fresh local scope.
	for position, (name, binding, body) in enumerate(arms):
		emitter.moved = incoming.copy()
		emitter.emit_line(f"if ({subject.c}.wv_tag == {names.index(name)}) {{" if position == 0 else "} else {")
		emitter.scopes.append({})
		# The copyable PID payload does not acquire or transfer an owned field.
		if binding is not None:
			emitter.scopes[-1][binding] = Binding(Value(subject.kind.fields["payload"].kind, f"{subject.c}.wv_job"))
		if emitter.scoped_statements(body):
			continuing.append(emitter.moved.copy())
	emitter.emit_line("}")
	emitter.moved = set().union(*continuing)
	return bool(continuing)
