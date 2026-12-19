# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Expand graph expectations from the supplied Wove provider's semantic tree."""

import json
from pathlib import Path
import subprocess


# Read typed Wove categories and original data fields without parsing source text.
def provider_tree(probe, path):
	result = subprocess.run([str(probe), "--semantic-tree", str(path)],
		capture_output=True, text=True, timeout=30)
	assert result.returncode == 0 and not result.stderr, (path, result)
	header_text, *node_texts = result.stdout.splitlines()
	header = tuple(map(int, header_text.split()))
	rows = []
	# Preserve numeric identity and coordinates without reconstructing enum values.
	for line in node_texts:
		fields = line.split()
		rows.append((int(fields[0]), fields[1], *map(int, fields[2:])))
	assert header[3] == 0 and header[0] == len(rows), (path, header)
	assert all(len(row) == 9 and row[0] == index for index, row in enumerate(rows)), path
	return Path(path).read_bytes(), rows


# Retain the semantic tree's original child order and node identities.
def children(nodes, index):
	result = []
	child = nodes[index][5]
	# A malformed sibling chain cannot make an expectation expansion hang.
	while child >= 0:
		assert child < len(nodes) and child not in result, (index, child)
		result.append(child)
		child = nodes[child][6]
	return result


# Compare only the spelling already located by the Wove semantic tree.
def spelling(source, node):
	return source[node[2]:node[3]].decode("utf-8")


# Keep complete graph rows while deriving provider coordinates from its actual Wove declarations.
def provider_rows(source, nodes, expected):
	kind, declaration = expected["kind"], expected["declaration"]
	assert kind in {"fn", "type"}, expected
	matches = []
	# A declaration is selected by its Wove tag and immediately following authored name.
	for index, node in enumerate(nodes):
		if node[1] != "form":
			continue
		members = children(nodes, index)
		if len(members) >= 2 and spelling(source, nodes[members[0]]) == kind and spelling(source, nodes[members[1]]) == declaration:
			matches.append((index, members))
	assert len(matches) == 1, (expected, matches)
	index, members = matches[0]
	forms = {}
	# Named declaration operands remain identified by the existing Wove parser, not text patterns.
	for member in members[2:]:
		if nodes[member][1] == "form":
			parts = children(nodes, member)
			assert parts, (expected, member)
			forms[spelling(source, nodes[parts[0]])] = member
	parent = nodes[index][4]
	header = None
	# The defining declaration must belong to the requested native provider bridge.
	while parent >= 0:
		parts = children(nodes, parent)
		if parts and spelling(source, nodes[parts[0]]) == "bridge":
			assert len(parts) >= 3 and spelling(source, nodes[parts[1]]) == "c-header", expected
			header = nodes[parts[2]]
			break
		parent = nodes[parent][4]
	assert header is not None and json.loads(spelling(source, header)) == expected["header"], expected
	native = nodes[members[1]]
	# Native type and explicit symbol spellings remain exact authored Wove assertions.
	marker = "c-type" if kind == "type" else "c-name"
	if marker in forms:
		parts = children(nodes, forms[marker])
		assert len(parts) == 2, expected
		native = nodes[parts[1]]
		assert json.loads(spelling(source, native)) == expected["native"], expected
	else:
		assert kind == "fn" and spelling(source, native) == expected["native"], expected
	# An imported result type contributes only its defining declaration and native spelling span.
	if expected.get("native_type") == "reference":
		assert kind == "type", expected
		return [f'c-integer {index} {native[2]} {native[3]}']
	start, end = nodes[index][2:4]
	# A native function's signature spans its original parameter and result forms.
	if kind == "fn":
		start = nodes[forms["params"]][2]
		end = nodes[forms["returns"]][3]
	prefix = "c-type-binding" if kind == "type" else "c-binding"
	rows = [f'{prefix} {expected["owner"]} {expected["name"]} {expected["file"]} {index} {expected["start"]} {expected["end"]}',
		f'c-target {header[2]} {header[3]} {native[2]} {native[3]} {start} {end}']
	# Keep the native type reference tied to the same canonical declaration.
	if "native_type" in expected:
		assert kind == "type" and expected["native_type"] == "self", expected
		rows.append(f'c-integer {index} {native[2]} {native[3]}')
	return rows


# Cache each provided Wove tree once and preserve all ordinary exact stream expectations.
def expand_provider_expectations(probe, arguments, expected):
	if not any(isinstance(row, dict) for row in expected):
		return expected
	first = arguments.index("--graph") + 3
	supplied = arguments[first:]
	assert len(supplied) % 3 == 0, arguments
	files = {int(supplied[index]): Path(supplied[index + 2]) for index in range(0, len(supplied), 3)}
	trees, expanded = {}, []
	# Each symbolic record still expands into the complete original graph packet rows.
	for row in expected:
		if isinstance(row, str):
			expanded.append(row)
			continue
		# Private dependencies identify a selector in the importing bridge, not a declaration in its provider.
		if "selector" in row:
			owner = row["owner"]
			# Reuse the same semantic tree for every private selector in this bridge.
			if owner not in trees:
				trees[owner] = provider_tree(probe, files[owner])
			source, nodes = trees[owner]
			matches = []
			# A public re-export can repeat a private selector with exactly the same spelling.
			for index, node in enumerate(nodes):
				if node[1] != "form" or spelling(source, node) != row["selector"]:
					continue
				only = node[4]
				if only < 0 or nodes[only][4] < 0:
					continue
				directive = nodes[only][4]
				if spelling(source, nodes[nodes[only][5]]) == "only" and spelling(source, nodes[nodes[directive][5]]) == "use":
					matches.append(index)
			assert len(matches) == 1, (row, matches)
			expanded.append(f'type-binding {owner}  {row["file"]} {matches[0]} -1 -1')
			continue
		# Only direct bindings have a selector in the importing source.
		if row.get("native_type") != "reference":
			owner = files[row["owner"]].read_bytes()
			assert owner[row["start"]:row["end"]].decode("utf-8") == row["name"], row
		file = row["file"]
		if file not in trees:
			trees[file] = provider_tree(probe, files[file])
		expanded.extend(provider_rows(*trees[file], row))
	return expanded


# Bound one imported runtime diagnostic by its public Wove function declaration.
def native_trap_bounds(probe, arguments, expected):
    first = arguments.index("--emit-graph") + 4
    supplied = arguments[first:]
    assert len(supplied) % 3 == 0, arguments
    files = {int(supplied[index]): Path(supplied[index + 2]) for index in range(0, len(supplied), 3)}
    source, nodes = provider_tree(probe, files[expected["file"]])
    matches = []
    for index, node in enumerate(nodes):
        if node[1] != "form" or node[4] < 0:
            continue
        members = children(nodes, index)
        parent = children(nodes, node[4])
        if (len(members) >= 2 and parent
            and spelling(source, nodes[parent[0]]) == "module"
            and spelling(source, nodes[members[0]]) == "fn"
            and spelling(source, nodes[members[1]]) == expected["declaration"]):
            matches.append(node[2:4])
    assert len(matches) == 1, (expected, matches)
    return {**expected, "bounds": matches[0]}
