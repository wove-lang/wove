# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Fixture-declared groups of consecutive positive constant comparisons."""

from dataclasses import dataclass
import json
import re

from check import manifest_rows


@dataclass(frozen=True)
class Definition:
	template: str
	oracle: str
	symbols: tuple


@dataclass(frozen=True)
class Case:
	project: object
	header: str
	standard: str
	flags: tuple
	source: str
	unavailable: object
	execute: bool
	macro: object
	selection: object

	def options(self):
		return dict(source=self.source, unavailable=self.unavailable, execute=self.execute,
			macro=self.macro, selection=self.selection)

	def key(self, definitions):
		if (self.source not in definitions or self.unavailable is not None or self.execute
				or self.selection is not None or self.macro is None
				or re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", self.macro) is None):
			return None
		return self.header, self.standard, self.flags, self.source


# Opt-in belongs to the fixture; the generic runner has no native-name allowlist.
def definitions(fixtures):
	path = fixtures / "constant-batches.tsv"
	selected = {}
	if path.is_file():
		for source, template, oracle, symbols in manifest_rows(path):
			names = tuple(json.loads(symbols))
			assert source not in selected and oracle in names and names
			assert len(set(names)) == len(names)
			assert all(re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", name) for name in names)
			selected[source] = Definition(template, oracle, names)
	return selected


# An ineligible row ends the group, preserving every logical case's original order.
def groups(cases, selected):
	pending, previous = [], None
	for case in cases:
		key = case.key(selected)
		if pending and (key is None or key != previous):
			yield pending
			pending = []
		pending.append(case)
		previous = key
		if key is None:
			yield pending
			pending = []
	if pending:
		yield pending


# Replace complete identifiers, leaving unrelated names and comments intact.
def substitute(text, values):
	return re.sub(r"\b(" + "|".join(map(re.escape, values)) + r")\b",
		lambda match: values[match[0]], text)


# Duplicate only explicit TEST_MEMBER conditional blocks, retaining the common oracle.
def oracle_text(text, members, definition):
	lines, output, index, count = text.splitlines(keepends=True), [], 0, 0
	while index < len(lines):
		if lines[index].strip() != "#ifdef TEST_MEMBER":
			output.append(lines[index])
			index += 1
			continue
		start, depth = index, 1
		index += 1
		while index < len(lines) and depth:
			if re.match(r"\s*#\s*(if|ifdef|ifndef)\b", lines[index]):
				depth += 1
			elif re.match(r"\s*#\s*endif\b", lines[index]):
				depth -= 1
			index += 1
		assert depth == 0, "unterminated TEST_MEMBER block"
		block = "".join(lines[start:index])
		for ordinal, member in enumerate(members):
			values = {name: f"{name}_batch_{ordinal}" for name in definition.symbols}
			values["TEST_MEMBER"] = member
			output.append(substitute(block, values))
		count += 1
	result = "".join(output)
	assert count and "TEST_MEMBER" not in result, "member substitution outside an explicit block"
	for ordinal in range(len(members)):
		assert all(re.search(r"\b" + name + f"_batch_{ordinal}\\b", result) for name in definition.symbols)
	return result


# Expand the same typed Wove comparison once per selected member.
def source_text(text, members, definition):
	output = []
	for line in text.splitlines(keepends=True):
		if "BATCH_" not in line:
			output.append(line)
			continue
		for ordinal, member in enumerate(members):
			output.append(substitute(line, {"BATCH_MEMBER": member,
				"BATCH_ORACLE": f"{definition.oracle}_batch_{ordinal}",
				"BATCH_FUNCTION": f"constant_case_{ordinal}"}))
	result = "".join(output)
	assert "BATCH_" not in result, "unknown batch placeholder"
	return result
