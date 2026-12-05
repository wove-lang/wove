#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Time unchanged Make recipe commands for bounded test studies."""

import fcntl
import json
import os
import resource
import subprocess
import sys
import time

command = sys.argv[-1]
selected = (os.environ.get("WOVE_TEST_RECIPE_ALL") == "1"
	or "tests/stage-2/native_context/" in command or command == '"build/stage-2/context-journal"')
# Other Make recipes retain the ordinary shell and their unchanged arguments.
if not selected:
	os.execv("/bin/sh", ["/bin/sh", *sys.argv[1:]])

started = time.monotonic()
result = subprocess.run(["/bin/sh", *sys.argv[1:]], close_fds=False)
elapsed = time.monotonic() - started
usage = resource.getrusage(resource.RUSAGE_CHILDREN)
record = {"command": command, "exit": result.returncode,
	"pid": os.getpid(), "ppid": os.getppid(), "target": os.environ.get("WOVE_OBS_TARGET"), "makelevel": os.environ.get("MAKELEVEL"), "cwd": os.getcwd(),
	"wall_seconds": elapsed, "cpu_seconds": usage.ru_utime + usage.ru_stime,
	"user_seconds": usage.ru_utime, "system_seconds": usage.ru_stime,
	"max_process_rss_kib": usage.ru_maxrss, "started_monotonic": started,
	"finished_monotonic": started + elapsed,
	"observer_cpu_seconds": resource.getrusage(resource.RUSAGE_SELF).ru_utime + resource.getrusage(resource.RUSAGE_SELF).ru_stime}
# Independent Make workers append complete command results under one advisory lock.
with open(os.environ["WOVE_TEST_SCRIPT_TIMINGS"], "a") as output:
	fcntl.flock(output, fcntl.LOCK_EX)
	output.write(json.dumps(record, sort_keys=True) + "\n")
	output.flush()
	fcntl.flock(output, fcntl.LOCK_UN)
sys.exit(result.returncode if result.returncode >= 0 else 128 - result.returncode)
