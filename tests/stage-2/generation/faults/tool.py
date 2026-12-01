#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys


# Forward and record actual Clang target and compilation jobs without scenario-specific tool behavior.
def main():
	arguments = sys.argv[1:]
	log = Path(os.environ["WOVE_STAGE_TOOL_LOG"])
	fault_log = Path(os.environ["WOVE_STAGE_FAULT_LOG"])
	observed = fault_log.read_text() if fault_log.exists() else ""
	# Keep every actual target or build command, including an unexpected command after a fault.
	with log.open("a") as output:
		output.write(json.dumps({"arguments": arguments, "after_fault": "fault\t" in observed}) + "\n")
	return subprocess.run([os.environ["WOVE_STAGE_REAL_CLANG"], *arguments]).returncode


if __name__ == "__main__":
	raise SystemExit(main())
