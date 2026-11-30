#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys

from frontend_probe import record_frontend, run_frontend


# Retain the exact batch inputs before forwarding the original selected Clang argv.
def main():
	arguments = sys.argv[1:]
	with Path("clang.jsonl").open("a") as log:
		log.write(json.dumps(arguments) + "\n")
	command = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	if "-###" in arguments and "c++" in arguments:
		return record_frontend(arguments, command, Path(__file__))
	# Header validation uses one complete AST action for each consumer language.
	if "-ast-dump=json" in arguments:
		language = arguments[arguments.index("-x") + 1]
		name = "validation-cpp.c" if language == "c++" else "validation-c.c"
		Path(name).write_bytes(Path(arguments[-1]).read_bytes())
		# An earlier inclusion of the same physical header must not certify a skipped proof include.
		if language == "c" and os.environ.get("WOVE_TEST_INCLUDE_PUBLIC") == "1":
			arguments = ["-include", str(Path(arguments[-1]).with_name("library.h")), *arguments]
	else:
		# The canonical product remains the C verification prefix at every runner width; retain the actual numbered owner separately.
		for argument in arguments:
			if argument.endswith("/main.c"):
				Path("canonical-c.c").write_bytes(Path(argument).read_bytes())
			elif argument.endswith("/unit-0000000.c"):
				Path("compiled-unit-0000000.c").write_bytes(Path(argument).read_bytes())
				Path("canonical-c.c").write_bytes(Path(argument).with_name("main.c").read_bytes())
	if arguments[:1] == ["-cc1"]:
		run_frontend(arguments)
	# Keep the actual filtered dump available for the large-data workspace regression.
	if "-ast-dump=json" in arguments:
		run = subprocess.run([*command, *arguments], capture_output=True)
		Path("validation-c.json").write_bytes(run.stdout)
		sys.stdout.buffer.write(run.stdout)
		sys.stderr.buffer.write(run.stderr)
		return run.returncode
	os.execvp(command[0], [*command, *arguments])


if __name__ == "__main__":
	sys.exit(main())
