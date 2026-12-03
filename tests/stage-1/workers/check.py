# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise retained-worker lowering specifically through the Python seed."""

import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
from tempfile import mkdtemp


# Retain commands and streams for native or sanitizer failures.
def execute(command, directory, label, environment=None):
	result = subprocess.run(command, cwd=directory, capture_output=True, timeout=60, env=environment)
	(directory / (label + ".argv.json")).write_text(json.dumps(command, indent=2) + "\n")
	(directory / (label + ".stdout")).write_bytes(result.stdout)
	(directory / (label + ".stderr")).write_bytes(result.stderr)
	return result


# Compile the exact seed output and intercept only runtime allocations and native thread operations.
def main():
	root = Path(__file__).resolve().parents[3]
	fixture = Path(__file__).resolve().parent
	build = Path(sys.argv[1]).resolve()
	build.mkdir(parents=True, exist_ok=True)
	build = Path(mkdtemp(prefix="run-", dir=build))
	clang = os.environ.get("WOVE_TEST_CLANG", "clang")
	flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", "-O3 -Wall -Wextra -Wpedantic -Werror"))
	base = [clang, "-std=c11", *flags, "-pthread", "-I", str(root / "runtime"), "-I", str(fixture)]
	result = execute([sys.executable, str(root / "stage-1/wovec.py"), str(fixture / "retained.wove")], build, "seed")
	assert result.returncode == 0, result.stderr
	generated = build / "retained.c"
	generated.write_bytes(result.stdout)
	runtime = build / "runtime.o"
	result = execute([*base, "-Dmalloc=seed_worker_malloc", "-Dcalloc=seed_worker_calloc", "-Dfree=seed_worker_free",
		"-Dpthread_create=seed_worker_create", "-Dpthread_join=seed_worker_join",
		"-c", str(root / "runtime/wove_runtime.c"), "-o", str(runtime)], build, "runtime")
	assert result.returncode == 0, result.stderr
	program = build / "retained"
	result = execute([*base, str(generated), str(fixture / "probe.c"), str(runtime), "-o", str(program)], build, "link")
	assert result.returncode == 0, result.stderr
	# Both widths use the same seed-generated source and actual native handler.
	for label, arguments in [("jobs1", []), ("wide", ["wide"])]:
		result = execute([str(program), *arguments], build, label, dict(os.environ))
		assert result.returncode == 42 and not result.stdout and not result.stderr, (label, result)
	print(build)


# This harness is deliberately seed-specific, independently of TEST_COMPILER.
if __name__ == "__main__":
	main()
