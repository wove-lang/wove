# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import subprocess


# Read the existing Wove-only checked-name transport for this exact supplied graph.
def checked_name_facts(naming, graph):
	files = [str(value) for row in graph["files"] for value in row]
	selection = []
	# Preserve only the mode prefix explicitly selected by the supplied graph.
	if "mode" in graph:
		selection.extend(("--mode", graph["mode"]))
	# An absent target remains absent, matching the source probe selection.
	if "target" in graph:
		selection.extend(("--target", *graph["target"]))
	command = [naming, *selection, str(graph["entry"]), *files]
	result = subprocess.run(command, check=True, capture_output=True, text=True, timeout=30)
	assert not result.stderr, result
	facts = {}
	# These rows are checked Wove facts, independent of emitted C and native object discovery.
	for line in result.stdout.splitlines():
		kind, index, name, key = line.split("\t")
		identity = kind, int(index), name
		assert identity not in facts, identity
		facts[identity] = key
	return facts


# Resolve one unambiguous source-declaration selector independently of native objects.
def selected_private_symbol(facts, selector):
	keys = {key for (kind, _, name), key in facts.items()
		if kind == selector["kind"] and name == selector["name"]}
	assert len(keys) == 1, (selector, keys)
	return "wg" + selector["role"] + "_" + next(iter(keys))
