#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Reuse the existing subprocess timer around unchanged Python fixture commands."""

import fcntl
import json
import os
import resource
import runpy
import subprocess
import sys
import threading
import time

original = subprocess.run
lock = threading.Lock()
active = 0
generation = 0

# Observe commands without changing their argv, streams, flags, timeout or result.
def observed(command, *args, **kwargs):
    global active, generation
    # Track overlapping callers before attributing waited-child CPU.
    with lock:
        uncontended = active == 0
        active += 1
        generation += 1
        token = generation
    started = time.monotonic()
    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    status = None
    # Preserve the original result or exception and record either exit path.
    try:
        result = original(command, *args, **kwargs)
        status = result.returncode
        return result
    finally:
        ended = time.monotonic()
        after = resource.getrusage(resource.RUSAGE_CHILDREN)
        # A concurrent generation makes individual child-CPU attribution unavailable.
        with lock:
            uncontended = uncontended and generation == token
            active -= 1
        record = dict(argv=command, pid=os.getpid(), ppid=os.getppid(), target=os.environ.get('WOVE_OBS_TARGET'),
            cwd=str(kwargs.get('cwd') or os.getcwd()), started_monotonic=started, finished_monotonic=ended,
            wall_seconds=ended-started, exit=status, child_cpu_uncontended=uncontended,
            user_seconds=after.ru_utime-before.ru_utime if uncontended else None,
            system_seconds=after.ru_stime-before.ru_stime if uncontended else None)
        # Never attribute overlapping waited-child CPU to an individual command.
        with open(os.environ['WOVE_PYTHON_EVENTS'], 'a') as output:
            fcntl.flock(output, fcntl.LOCK_EX)
            output.write(json.dumps(record, default=str)+'\n')
            output.flush()
            fcntl.flock(output, fcntl.LOCK_UN)

# Preserve unrelated interpreter switches and module invocations exactly.
if len(sys.argv) < 2 or sys.argv[1].startswith('-'):
    os.execv(sys.executable, [sys.executable, *sys.argv[1:]])
subprocess.run = observed
script = os.path.abspath(sys.argv[1])
sys.argv = sys.argv[1:]
sys.path[0] = os.path.dirname(script)
runpy.run_path(script, run_name='__main__')
