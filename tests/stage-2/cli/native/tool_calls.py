# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Match complete host argv observations against external bounded call groups."""

import json
import os
import re
import sys


# Substitute only named fixture values, leaving regular-expression braces intact.
def text(pattern, values):
	for name, value in values.items():
		pattern = pattern.replace("{" + name + "}", value)
	return pattern


# Expand reusable argument groups and finite inventory operands without splitting words.
def arguments(words, values, groups, inventories):
	result = []
	for word in words:
		if isinstance(word, dict):
			for item in inventories[word["each"]]:
				result.extend(arguments(word["argv"], {**values, **item}, groups, inventories))
		elif word in groups:
			result.extend(arguments(groups[word], values, groups, inventories))
		else:
			result.append(text(word, values))
	return result


# Expand ordered calls and explicitly unordered groups from finite fixture inventories.
def sequence(entries, values, groups, inventories):
	result = []
	for entry in entries:
		if isinstance(entry, list):
			result.append(arguments(entry, values, groups, inventories))
		elif "unordered" in entry:
			result.append({"unordered": sequence(entry["unordered"], values, groups, inventories)})
		elif "calls" in entry:
			bound = {name: text(value, values) for name, value in entry["values"].items()}
			result.extend(sequence(entry["calls"], {**values, **bound}, groups, inventories))
		else:
			for item in inventories[entry["each"]]:
				result.append(arguments(entry["argv"], {**values, **item}, groups, inventories))
	return result


# Resolve host observations and fixture data before constructing the exact expected call set.
def load_calls(reference, fixtures, root, calls, manifest=None):
	path = fixtures / reference["file"]
	document = json.loads("\n".join(line for line in path.read_text().splitlines()
		if not line.lstrip().startswith("//")))
	case = document["cases"][reference["case"]]
	values = {"workspace": re.escape(str(root.resolve()))}
	# A captured private path must have the fixture-declared parent and remain identical in every call.
	for name, capture in case["captures"].items():
		actual = calls[capture["call"]][capture["argument"]]
		match = re.fullmatch(text(capture["pattern"], values), actual)
		assert match, (actual, capture)
		values[name] = re.escape(match[1])
	# Separate prepared entries must not alias each other's captured staging directory.
	for names in case.get("distinct", []):
		assert len({values[name] for name in names}) == len(names), names
	groups = {**document["groups"], **case.get("groups", {})}
	# Platform-specific groups still expand to complete, exact argv operands.
	groups = {name: group.get(sys.platform, group["default"]) if isinstance(group, dict) else group
		for name, group in groups.items()}
	inventories = {}
	# The data bounds cardinality independently of the observed trace; unknown extra calls cannot enlarge it.
	for name, inventory in case.get("inventories", {}).items():
		# Published source/object pairs replace private unit-count assumptions for successful builds.
		if inventory.get("generation"):
			from artifacts import module_inventory
			assert manifest is not None, reference
			module_inventory(manifest)
			generation = json.loads(manifest.read_text())
			files = {row["name"]: row for row in generation["files"]}
			inventories[name] = [{"source": re.escape(source), "object": re.escape(files[source]["object"])}
				for source in generation["sources"]]
			continue
		items = inventory["items"]
		if "online_cpus" in inventory:
			limit = inventory["online_cpus"]
			cpus = max(1, os.sysconf("SC_NPROCESSORS_ONLN"))
			count = min(len(items), max(limit["minimum"], cpus * limit["scale"] + limit["offset"]))
			items = items[:count]
		inventories[name] = items
	return sequence(case["calls"], values, groups, inventories)


# Match every operand, including exact cardinality, before consuming a recorded command.
def matches(actual, expected):
	return len(actual) == len(expected) and all(re.fullmatch(pattern, word)
		for word, pattern in zip(actual, expected, strict=True))


# Keep probe/link ordering while allowing only a declared object-launch group to race.
def check_calls(calls, expected):
	position = 0
	for entry in expected:
		if isinstance(entry, dict):
			pending = list(entry["unordered"])
			observed = calls[position:position + len(pending)]
			assert len(observed) == len(pending), (observed, pending)
			for actual in observed:
				found = next((index for index, patterns in enumerate(pending) if matches(actual, patterns)), None)
				assert found is not None, (actual, pending)
				pending.pop(found)
			position += len(observed)
		else:
			assert position < len(calls) and matches(calls[position], entry), (calls[position:position + 1], entry)
			position += 1
	assert position == len(calls), calls[position:]
