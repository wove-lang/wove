# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Validate module manifests and compare generated artifacts as opaque bytes."""

import json
from pathlib import Path


# Validate declared flat filenames and object pairs without reading C or header contents.
def module_inventory(manifest, *, allow_private_extras=False):
	document = json.loads(manifest.read_text())
	assert document["version"] in (2, 3), manifest
	assert document.keys() == {"version", "files", "sources"} | ({"units"} if document["version"] == 3 else set()), manifest
	names = set()
	objects = set()
	sources = []
	# Inventory rows, rather than generated source semantics, authorize each retained file.
	for row in document["files"]:
		assert row.keys() == {"name", "input", "object", "module", "support"}, row
		name = row["name"]
		assert isinstance(name, str) and name not in ("", ".", "..") and Path(name).name == name, row
		assert name not in names and not (manifest.parent / name).is_symlink(), row
		assert (manifest.parent / name).is_file(), row
		names.add(name)
		# Each primary C input has one identically spelled object stem, independent of queue order.
		if row["input"]:
			assert name.endswith(".c") and row["object"] == name[:-2] + ".o", row
			assert row["object"] not in objects, row
			assert (manifest.parent / row["object"]).is_file() and not (manifest.parent / row["object"]).is_symlink(), row
			objects.add(row["object"])
			sources.append(name)
		else:
			assert row["object"] is None, row
	# Aggregation membership is ordinary manifest data; generated C remains opaque.
	if document["version"] == 3:
		units = document["units"]
		assert [unit["source"] for unit in units] == sources
		included = []
		ordinals = {row["name"]: index for index, row in enumerate(document["files"])}
		# Each physical unit preserves original artifact order even when membership is balanced.
		for unit in units:
			assert unit.keys() == {"source", "members", "runtime", "product"} and unit["members"], unit
			assert type(unit["runtime"]) is bool and type(unit["product"]) is bool, unit
			assert all(name in ordinals for name in unit["members"]), unit
			positions = [ordinals[name] for name in unit["members"]]
			assert positions == sorted(positions), unit
			included.extend(unit["members"])
		assert len(included) == len(set(included)), included
		by_name = {row["name"]: row for row in document["files"]}
		assert all(name in by_name and name.endswith(".c") and not by_name[name]["input"] for name in included)
		assert all(row["name"] in included for row in document["files"] if row["module"] is not None and row["name"].endswith(".c"))
		assert sum(unit["runtime"] for unit in units) == 1 and sum(unit["product"] for unit in units) <= 1
		assert all(by_name[name]["support"] == 7 and by_name[name]["module"] is None for name in sources)
	assert sources == document["sources"] and sources, document["sources"]
	expected = names | objects | {manifest.name}
	# Darwin may also retain the exact linker-owned LTO object reserved by native debug work.
	if (manifest.parent / "link-debug.o").exists():
		expected.add("link-debug.o")
	present = {entry.name for entry in manifest.parent.iterdir()}
	# Tool-owned side files may exist before publication; retained generations must match exactly.
	if allow_private_extras:
		assert expected <= present, manifest
	else:
		assert present == expected, manifest
	return {manifest.parent / name for name in names if name.endswith(".c")}


# Compare complete owned generations without interpreting emitted source or header text.
def generation_snapshot(manifest):
	module_inventory(manifest)
	document = json.loads(manifest.read_text())
	return {name: (manifest.parent / name).read_bytes() for name in [manifest.name, *(row["name"] for row in document["files"])]}


# Compare every original module and fixed support artifact while keeping physical aggregation rows separate.
def original_snapshot(manifest):
	module_inventory(manifest)
	document = json.loads(manifest.read_text())
	return {row["name"]: (row["module"], row["support"], (manifest.parent / row["name"]).read_bytes())
		for row in document["files"] if row["support"] != 7}
