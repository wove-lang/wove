#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys


# Fail only the manifest-selected native output, forwarding all actual probes unchanged.
def main(arguments):
	with Path(os.environ["WOVE_CLANG_LOG"]).open("a") as log:
		log.write(json.dumps(arguments) + "\n")
	output = Path(arguments[arguments.index("-o") + 1]) if "-o" in arguments else None
	selected = os.environ.get("WOVE_PREPARED_FAIL_OUTPUT")
	if output is not None and output.name == selected and "-###" not in arguments:
		sys.stderr.write(os.environ.get("WOVE_PREPARED_TOOL_STDERR", ""))
		return int(os.environ["WOVE_PREPARED_TOOL_STATUS"])
	program = json.loads(os.environ["WOVE_REAL_CLANG"])
	result = subprocess.run([*program, *arguments])
	# Each successful object or link can ensure the private journal is absent for its failed final read.
	if output is not None and result.returncode == 0 and os.environ.get("WOVE_PREPARED_REMOVE_JOURNAL"):
		root = Path(os.environ["TMPDIR"])
		for directory in root.iterdir():
			if directory.is_dir() and directory.name.startswith("wove-inputs."):
				(directory / "inputs").unlink(missing_ok=True)
	return result.returncode


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
