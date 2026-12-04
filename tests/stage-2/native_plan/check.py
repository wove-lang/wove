# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from typing import NamedTuple

# Consume the owned artifact inventory without interpreting generated native source.
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support/native"))
from artifacts import module_inventory


class Row(NamedTuple):
	kind: str
	body: int
	file: int
	start: int
	end: int
	origin: int
	first: int
	last: int
	spelling: str


# Decode the diagnostic rows while preserving the original source spellings.
def plan_rows(stderr):
	rows = []
	for line in stderr.splitlines():
		if line.startswith("native-plan "):
			_, kind, body, file, start, end, origin, first, last, spelling = line.split(" ", 9)
			rows.append(Row(kind, int(body), int(file), int(start), int(end),
				int(origin), int(first), int(last), spelling))
	return rows


# Run the requested compiler mode in a private fixture project.
def invoke(compiler, project, args, plan):
	environment = dict(os.environ)
	environment.pop("WOVE_NATIVE_PLAN", None)
	if plan:
		environment["WOVE_NATIVE_PLAN"] = "1"
	run = subprocess.run([compiler, *args], cwd=project, env=environment,
		text=True, capture_output=True, timeout=60)
	assert run.returncode == 0, (run.args, run.stdout, run.stderr)
	rows = plan_rows(run.stderr)
	assert bool(rows) == plan, run.stderr
	return rows


# Resolve virtual file paths against the fixture project for source-span checks.
def source_paths(rows, project):
	files = {}
	for row in rows:
		if row.kind == "file":
			path = Path(row.spelling)
			files[row.body] = path if path.is_file() else project / row.spelling.lstrip("/")
	return files


# Compare a selected dependency's locations and body assignments with the manifest.
def check_rows(expect, rows, files, bodies):
	selected = [row for row in rows if row.kind == expect["kind"] and row.spelling == expect["spelling"]]
	assert selected, (expect, rows)
	if "count" in expect:
		assert len(selected) == expect["count"], selected
	if "bodies" in expect:
		assert {bodies[row.body].spelling for row in selected} == set(expect["bodies"]), selected
	if "units" in expect:
		assert {row.body if row.kind.startswith("unit-") else bodies[row.body].origin
			for row in selected} == set(expect["units"]), selected
	# Require one dependency per owning unit even when named bodies share or split a unit.
	if "units_for_bodies" in expect:
		names = set(expect["units_for_bodies"])
		owners = [body for body in bodies.values() if body.spelling in names]
		assert {body.spelling for body in owners} == names, (names, owners)
		units = {body.origin for body in owners}
		assert units <= {row.body for row in rows if row.kind == "unit"}, (units, rows)
		assert {row.body for row in selected} == units and len(selected) == len(units), selected
	if expect.get("one_definition"):
		assert len({(row.origin, row.first, row.last) for row in selected}) == 1, selected
	for row in selected:
		if "use" in expect:
			assert expect["use"].encode() in files[row.file].read_bytes()[row.start:row.end], row
		if "definition" in expect:
			assert expect["definition"].encode() in files[row.origin].read_bytes()[row.first:row.last], row


# Derive the same exact per-unit sets independently from the emitted checked-use rows.
def check_unit_sets(rows, bodies):
	kinds = {"type", "field", "owner-type", "retain-drop", "foreign-call", "foreign-macro",
		"foreign-value", "retain-variadic", "retain-adapter", "retain-source-context", "retain-release",
		"retain-address", "header-context", "helper-type", "helper-field", "helper-formal", "helper-constant"}
	for summary in (row for row in rows if row.kind == "unit"):
		unit = summary.body
		expected = {}
		for row in rows:
			if row.kind in kinds and bodies[row.body].origin == unit:
				key = (row.kind, row.origin, row.first, row.last)
				expected.setdefault(key, row._replace(kind="unit-" + row.kind, body=unit))
		actual = [row for row in rows if row.kind.startswith("unit-")
			and row.kind[5:] in kinds and row.body == unit]
		assert actual == list(expected.values()), (unit, actual, expected)
		counts = [row for row in rows if row.kind == "unit-dependencies" and row.body == unit]
		assert len(counts) == 1 and counts[0].start == len(actual), counts
		assert counts[0].end == summary.end, counts
		widths = [row for row in rows if row.kind == "unit-source-bytes" and row.body == unit]
		assert len(widths) == 1 and int(widths[0].spelling) > 0, widths


# Inspect retained native object records, leaving C and inline assembly interpretation to Clang.
def check_linkage(expect, project):
	manifest = project / ".wovec-cache/default" / expect["output"] / "bin/modules/modules.json"
	module_inventory(manifest)
	document = json.loads(manifest.read_text())
	names = set()
	# Only the explicit original object inventory supplies linkage evidence; native support inputs link separately.
	for row in document["files"]:
		# Each compiled unit owns its unresolved references before the final link.
		if row["input"]:
			capture = subprocess.run(["nm", "-u", manifest.parent / row["object"]], cwd=project,
				text=True, capture_output=True, timeout=30, check=True)
			names.update(line.split()[-1].removeprefix("_") for line in capture.stdout.splitlines() if line.split())
	assert expect["symbol"] in names, names
	assert names.isdisjoint(expect["absent"]), names


# Check a diagnostic plan and any optional compilation or execution controls.
def check_case(case, compiler, fixtures, project, baseline=None):
	for name in case["files"]:
		source = fixtures / name
		shutil.copyfile(source, project / source.name)
	control_rows = invoke(baseline, project, case["build"], plan=True) if baseline else None
	rows = invoke(compiler, project, case["build"], plan=True)
	repeated = invoke(compiler, project, case["build"], plan=True)
	assert [row for row in rows if row.kind != "original-context"] == [
		row for row in repeated if row.kind != "original-context"], (rows, repeated)
	if control_rows is not None:
		assert [row for row in rows if row.kind != "original-context"] == [
			row for row in control_rows if row.kind != "original-context"], (rows, control_rows)
	context = [row for row in rows if row.kind in {"original-context", "pending-context"}]
	assert len(context) == 1, context
	assert bool(context[0].spelling) == (context[0].kind == "original-context"), context
	if "control" in case:
		invoke(compiler, project, case["control"], plan=False)
	if "identical" in case:
		first, second = case["identical"]
		assert (project / first).read_bytes() == (project / second).read_bytes()
	for name, code in case.get("exits", {}).items():
		assert subprocess.run([project / name], cwd=project, timeout=30).returncode == code
	if "units" in case:
		assert [[row.start, row.end] for row in rows if row.kind == "unit"] == case["units"]
	bodies = {row.body: row for row in rows if row.kind == "body"}
	if "retained" in case:
		assert {bodies[row.body].spelling for row in rows if row.kind == "full-context"} == set(case["retained"])
	if "linkage" in case:
		check_linkage(case["linkage"], project)
	check_unit_sets(rows, bodies)
	files = source_paths(rows, project)
	for expect in case["rows"]:
		check_rows(expect, rows, files, bodies)


# Run each fixture with its own project configuration and file identities.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	baseline = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
	lines = (fixtures / "cases.jsonc").read_text().splitlines()
	for case in json.loads("\n".join(line for line in lines if not line.startswith("//"))):
		with TemporaryDirectory(prefix="native-plan-") as directory:
			check_case(case, compiler, fixtures, Path(directory), baseline)
		print(case["name"])


if __name__ == "__main__":
	main()
