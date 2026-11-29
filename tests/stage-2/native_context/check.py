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

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from native_plan.check import plan_rows


# Capture the internal report without changing the ordinary native build options.
def invoke(compiler, project, arguments, header=None):
	environment = dict(os.environ)
	for name in ("WOVE_NATIVE_PLAN", "WOVE_CONTEXT_PLAN", "WOVE_CONTEXT_HEADER"):
		environment.pop(name, None)
	if header is not None:
		environment["WOVE_CONTEXT_PLAN"] = "1"
		environment["WOVE_CONTEXT_HEADER"] = str(header)
	result = subprocess.run([compiler, *arguments], cwd=project, env=environment,
		text=True, capture_output=True, timeout=120)
	assert result.returncode == 0, (result.args, result.stdout, result.stderr)
	return plan_rows(result.stderr)


# Check complete closure membership and strict standalone syntax from the same checked graph.
def check_case(case, compiler, fixtures, project):
	for name in case["files"]:
		source = fixtures / name
		shutil.copyfile(source, project / source.name)
	options = ["--cflag=" + value for value in case.get("cflags", [])]
	header = project / "context-interface.h"
	ordinary = project / ".wovec-cache/default/ordinary/bin/main.c"
	planned = project / ".wovec-cache/default/planned/bin/main.c"
	invoke(compiler, project, ["cc", case["entry"], "-o", "ordinary"])
	rows = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header)
	assert ordinary.read_bytes() == planned.read_bytes()
	assert not any(row.kind == "closure-incomplete" for row in rows), rows
	bodies = [row for row in rows if row.kind == "closure"]
	assert {row.spelling for row in bodies if row.last == 0} == set(case["eligible"]), bodies
	assert {row.spelling for row in bodies if row.last != 0} == set(case["retained"]), bodies
	assert sum(row.kind == "closure-interface" for row in rows) == 1, rows
	first = header.read_bytes()
	repeated = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header)
	assert rows == repeated
	assert first == header.read_bytes()
	text = first.decode()
	if "generated_name_pattern" in case:
		names = set(re.findall(case["generated_name_pattern"], text))
		assert names and names <= set(re.findall(case["generated_name_pattern"], ordinary.read_text())), names
	for expected in case["header_contains"]:
		assert expected in text, (expected, text)
	for excluded in case["header_excludes"]:
		assert excluded not in text, (excluded, text)
	assert re.findall(r"^#include (.+)$", text, re.M) == case["includes"], text
	clang = os.environ.get("CLANG", "clang")
	runtime = fixtures.parents[2] / "runtime"
	subprocess.run([clang, "-std=c17", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
		"-I", runtime, "-x", "c", "-fsyntax-only", header], cwd=project, check=True, timeout=60)
	program = project / "program"
	invoke(compiler, project, ["bin", case["entry"], *options, "-o", str(program)], header)
	assert subprocess.run([program], cwd=project, timeout=30).returncode == case["exit"]


# Keep all inputs and expected spellings in the fixture manifest and use only regular literal paths.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	manifest = (fixtures / "cases.jsonc").read_text()
	cases = json.loads("\n".join(line for line in manifest.splitlines() if not line.startswith("//")))
	for case in cases:
		with TemporaryDirectory(prefix="native-context-") as directory:
			check_case(case, compiler, fixtures, Path(directory))
		print(case["name"])


if __name__ == "__main__":
	main()
