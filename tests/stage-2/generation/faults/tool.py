#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys


# Forward actual Clang probes and jobs, declining only the deliberate post-staging cleanup check.
def main():
	arguments = sys.argv[1:]
	log = Path(os.environ["WOVE_STAGE_TOOL_LOG"])
	fault_log = Path(os.environ["WOVE_STAGE_FAULT_LOG"])
	observed = fault_log.read_text() if fault_log.exists() else ""
	with log.open("a") as output:
		output.write(json.dumps({"arguments": arguments, "after_fault": "fault\t" in observed}) + "\n")
	ready = "ready\tunits\t" in observed
	if (os.environ.get("WOVE_STAGE_FAULT") == "unit-discard" and ready
		and "-ast-dump=json" in arguments and arguments[-1].endswith("/unit-0000000.c")):
		return 7
	return subprocess.run([os.environ["WOVE_STAGE_REAL_CLANG"], *arguments]).returncode


if __name__ == "__main__":
	raise SystemExit(main())
