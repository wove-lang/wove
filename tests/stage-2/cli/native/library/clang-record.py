#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shlex
import sys


# Retain the exact batch inputs before forwarding the original selected Clang argv.
def main():
	arguments = sys.argv[1:]
	with Path("clang.jsonl").open("a") as log:
		log.write(json.dumps(arguments) + "\n")
	# Header validation uses one complete AST action for each consumer language.
	if "-ast-dump=json" in arguments:
		language = arguments[arguments.index("-x") + 1]
		name = "validation-cpp.c" if language == "c++" else "validation-c.c"
		Path(name).write_bytes(Path(arguments[-1]).read_bytes())
	else:
		# The production input must be the unchanged prefix of the C verification input.
		for argument in arguments:
			if argument.endswith("/main.c"):
				Path("compiled-c.c").write_bytes(Path(argument).read_bytes())
	command = shlex.split(os.environ.get("WOVE_TEST_CLANG", "clang"))
	os.execvp(command[0], [*command, *arguments])


if __name__ == "__main__":
	main()
