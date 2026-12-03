#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Observe real native subprocess resource usage without interpreting its inputs."""

import json
import os
from pathlib import Path
import sys
import time


# Let the native tool own its argv, streams, signal outcome and compiler semantics.
def main():
	started = time.monotonic_ns()
	tool = os.environ["WOVE_MEASURE_CLANG"]
	pid = os.posix_spawn(tool, [tool, *sys.argv[1:]], os.environ)
	_, status, usage = os.wait4(pid, 0)
	code = os.waitstatus_to_exitcode(status)
	trace = os.environ.get("CC_PRINT_OPTIONS_FILE", "")
	name = Path(trace).name
	phase = "compile" if name.startswith("object-") else "link" if name == "link.jobs" else "observation"
	record = {"phase": phase, "pid": pid, "parent": os.getppid(), "cwd": os.getcwd(),
		"argv": sys.argv[1:], "trace": trace, "status": code, "started_ns": started,
		"finished_ns": time.monotonic_ns(), "user_seconds": usage.ru_utime,
		"system_seconds": usage.ru_stime}
	descriptor = os.open(os.environ["WOVE_MEASURE_RECEIPTS"], os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600)
	try:
		os.write(descriptor, json.dumps(record).encode() + b"\n")
	finally:
		os.close(descriptor)
	return code if code >= 0 else 128 - code


if __name__ == "__main__":
	sys.exit(main())
