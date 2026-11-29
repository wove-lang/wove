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
		assert {bodies[row.body].origin for row in selected} == set(expect["units"]), selected
	if expect.get("one_definition"):
		assert len({(row.origin, row.first, row.last) for row in selected}) == 1, selected
	for row in selected:
		if "use" in expect:
			assert expect["use"].encode() in files[row.file].read_bytes()[row.start:row.end], row
		if "definition" in expect:
			assert expect["definition"].encode() in files[row.origin].read_bytes()[row.first:row.last], row


# Let Clang resolve the actual linkage of the compiler's retained C.
def check_ir(expect, project, runtime):
	clang = os.environ.get("CLANG", "clang")
	retained = project / ".wovec-cache/default" / expect["output"] / "bin/main.c"
	probe = subprocess.run([clang, "-std=c11", "-I", str(project), "-I", str(runtime),
		"-S", "-emit-llvm", retained, "-o", "-"], cwd=project,
		text=True, capture_output=True, timeout=30, check=True)
	assert len(re.findall(expect["pattern"], probe.stdout)) == expect["count"], probe.stdout


# Check a diagnostic plan and any optional compilation or execution controls.
def check_case(case, compiler, fixtures, project):
	for name in case["files"]:
		source = fixtures / name
		shutil.copyfile(source, project / source.name)
	rows = invoke(compiler, project, case["build"], plan=True)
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
	files = source_paths(rows, project)
	for expect in case["rows"]:
		check_rows(expect, rows, files, bodies)
	if "ir" in case:
		check_ir(case["ir"], project, fixtures.parents[2] / "runtime")


# Run each fixture with its own project configuration and file identities.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	lines = (fixtures / "cases.jsonc").read_text().splitlines()
	for case in json.loads("\n".join(line for line in lines if not line.startswith("//"))):
		with TemporaryDirectory(prefix="native-plan-") as directory:
			check_case(case, compiler, fixtures, Path(directory))
		print(case["name"])


if __name__ == "__main__":
	main()
