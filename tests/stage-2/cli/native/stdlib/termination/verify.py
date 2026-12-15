# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare installed stdlib bridge calls with real C termination subprocesses."""

import json
import os
from pathlib import Path
import resource
import shutil
import signal
import subprocess
import sys
from tempfile import TemporaryDirectory

FIXTURES = Path(__file__).resolve().parent
STDLIB = FIXTURES.parent
NATIVE = STDLIB.parent
sys.path.insert(0, str(NATIVE))

from check import check_phase, manifest_rows, run_program
from check_native_header import stage_project


# Give Clang the same frontend options for the native control and Wove bridge.
def compile_program(command, project, env):
	result = subprocess.run(command, cwd=project, env=env, capture_output=True, timeout=60)
	check_phase(project.name, "compile", result, {"exit": 0}, FIXTURES)


# Compare exact exit status or signal and the order of flushed callback bytes.
def check_exits(project, program, origin, cases):
	for label, expectation in cases:
		run_program(project, program, f"{origin}-{label}", FIXTURES, expectation)


# Compare the shipped binding with the native termination control in one C17 profile.
def main():
	compiler = Path(sys.argv[1]).resolve()
	clang = os.environ.get("CLANG", "clang")
	env = {**os.environ, "CLANG": clang}
	standard = "c17"
	profiles = dict(manifest_rows(NATIVE / "header-profiles.tsv"))
	cases = [(label, json.loads(expectation)) for label, expectation in manifest_rows(FIXTURES / "cases.tsv")]
	# subprocess reports a terminating signal as a negative return code on both hosts.
	for _, expectation in cases:
		if "signal" in expectation:
			expectation["exit"] = -getattr(signal, expectation.pop("signal"))
	# Deliberate SIGABRT cases need only the signal, so suppress core files in child processes.
	_, limit = resource.getrlimit(resource.RLIMIT_CORE)
	resource.setrlimit(resource.RLIMIT_CORE, (0, limit))
	strict = ["-I.", "-fno-builtin", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]
	with TemporaryDirectory(prefix="wove-stdlib-termination-") as directory:
		stage = Path(directory)
		installed = stage / compiler.name
		shutil.copy2(compiler, installed)
		flags = [*json.loads(profiles["extensions"]), *strict]
		reference = stage / "native"
		reference.mkdir()
		compile_program([clang, *flags, f"-std={standard}", FIXTURES / "native.c", "-o", "out"],
			reference, env)
		check_exits(reference, reference / "out", reference.name, cases)

		project = stage / "bundled"
		stage_project(STDLIB, project, "<stdlib.h>", "termination/run.wove", standard, flags)
		shutil.copy2(FIXTURES / "trace.h", project / "trace.h")
		compile_program([installed, "build", "main.wove", "-o", "out"], project, env)
		check_exits(project, project / "out", project.name, cases)
	print(f"stdlib termination checked {len(cases)} outcomes through native C and bundled Wove")


if __name__ == "__main__":
	main()
