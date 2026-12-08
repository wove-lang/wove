# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check Seed syntax trees, decoded strings and source lines from manifests."""

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "stage-1"))
from syntax import Atom, Form, SourceError, parse, type_prefix_form


# Check the doc value and the source line of the declaration after it.
def check_value(source: str, expected: list[str]) -> None:
	text, literal_line, following_line = expected
	module = parse(source)
	doc, = (entry for entry in module.metadata if entry.tag == "@doc")
	value, = doc.operands
	assert value == Atom(json.loads(text), int(literal_line), quoted=True), value
	following = module.operands[-1]
	assert isinstance(following, Form) and following.line == int(following_line), following


# Require parse failures to identify the source line from the fixture.
def check_rejected(source: str, expected: list[str]) -> None:
	line, = expected
	try:
		parse(source)
	except SourceError as error:
		assert error.line == int(line), error.line
		return
	raise AssertionError("expected a source error")


# Require equivalent source spellings to retain every parsed node and source-line field.
def check_equivalent(source: str, expected: list[str]) -> None:
	canonical, = expected
	assert parse(source) == parse(json.loads(canonical))


# Normalize only the explicitly selected type specimen, retaining all source-line and metadata facts.
def check_type_equivalent(source: str, expected: list[str]) -> None:
	canonical, = expected

	# The manifest wrapper identifies exactly one type operand; value expressions are never normalized.
	def selected(text: str) -> Form:
		module = parse(text)
		declaration, = module.operands
		assert isinstance(declaration, Form) and declaration.tag == "let"
		operand, = declaration.operands

		# Every child of this selected specimen has a type role; metadata remains byte-for-byte syntax.
		def normalized(node):
			node = type_prefix_form(node)
			if isinstance(node, Atom):
				return node
			return Form(node.tag, tuple(normalized(child) for child in node.operands),
				node.line, node.metadata, node.names, node.tag_line)

		return Form(module.tag, (Form(declaration.tag, (normalized(operand),), declaration.line,
			declaration.metadata, declaration.names, declaration.tag_line),), module.line,
			module.metadata, module.names, module.tag_line)

	assert selected(source) == selected(json.loads(canonical))


# Read cases from the same manifest for both lexer spellings.
def main(manifest: Path) -> None:
	checks = {"value": check_value, "reject": check_rejected, "equivalent": check_equivalent,
		"type-equivalent": check_type_equivalent}
	for line in manifest.read_text(encoding="utf-8").splitlines():
		if line and not line.startswith("#"):
			mode, label, source, *expected = line.split("\t")
			try:
				checks[mode](json.loads(source), expected)
			except AssertionError as error:
				raise AssertionError(label, *error.args) from error


if __name__ == "__main__":
	main(Path(sys.argv[1]))
