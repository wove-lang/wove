#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Observe one frozen ordinary Native CLI run, retaining flags and the CI worker budget."""

import hashlib
import json
import os
from pathlib import Path
import resource
import shutil
import subprocess
import sys
import threading
import time

source, output = (Path(arg).resolve() for arg in sys.argv[1:])
output.mkdir(parents=True, exist_ok=True)
harness = Path(__file__).resolve().parent

# Retain unavailable native resource facts explicitly rather than infer a quota.
def snapshot():
    paths = ['/sys/fs/cgroup/cpu.max', '/sys/fs/cgroup/cpu.stat', '/sys/fs/cgroup/cpuset.cpus.effective',
        '/sys/fs/cgroup/cpu.pressure', '/proc/self/cgroup', '/proc/pressure/cpu', '/proc/pressure/io', '/proc/stat']
    result = dict(monotonic=time.monotonic(), affinity=sorted(os.sched_getaffinity(0)), load=os.getloadavg())
    # Read only exposed runner facts; unavailable cgroup paths remain explicit.
    for path in paths:
        # Older or restricted runner mounts may omit individual counters.
        try:
            result[path] = Path(path).read_text()
        except OSError as error:
            result[path] = {'unavailable':str(error)}
    return result

# Hash exact tracked bytes, including names and modes, before and after the diagnostic.
def inputs():
    rows = subprocess.check_output(['git','ls-files','-s','-z'],cwd=source).split(b'\0')
    return {row.split(b'\t',1)[1].decode():dict(index=row.split(b'\t',1)[0].decode(),
        sha256=hashlib.sha256((source/os.fsdecode(row.split(b'\t',1)[1])).read_bytes()).hexdigest())
        for row in rows if row and (source/os.fsdecode(row.split(b'\t',1)[1])).is_file()}

# Write compact structured results while keeping full command output in the artifact.
def write(name,value):
    (output/name).write_text(json.dumps(value,indent=2,sort_keys=True)+'\n')

before = inputs()
write('inputs-before.json',before)
real_clang = shutil.which('clang')
recorder = output/'clang'
subprocess.run([real_clang,'-std=c11','-O2',str(harness/'clang.c'),'-o',str(recorder)],check=True)
workers = subprocess.check_output(['nproc'],text=True).strip()
env = dict(os.environ, CLANG=str(recorder), MAKEFILES=str(harness/'target.mk'),
    WOVE_PROFILE_REAL_CLANG=real_clang, WOVE_FRONTEND_EVENTS=str(output/'clang.jsonl'),
    WOVE_TEST_RECIPE_ALL='1', WOVE_TEST_SCRIPT_TIMINGS=str(output/'recipes.jsonl'),
    WOVE_PYTHON_EVENTS=str(output/'commands.jsonl'))
command = ['make','-k','-s','-j'+workers,'--output-sync=target',
    'SHELL='+str(harness/'shell.py'),'PYTHON='+str(harness/'python.py'),'test-stage-2-native-cli']
write('identity.json',dict(source=subprocess.check_output(['git','rev-parse','HEAD','HEAD^{tree}'],cwd=source,text=True).splitlines(),
    command=command,cflags=env.get('CFLAGS'),workers=workers,clang=real_clang,
    clang_version=subprocess.check_output([real_clang,'--version'],text=True),
    scope='one instrumented clean current-source full Native CLI workload; no ordinary-speed or causal comparison',
    reused_observer_source='13062c79ed1ea31e7bed14ce39ca644a8a880def',
    overlap_policy='per-command waited-child CPU omitted if concurrent Python commands overlap'))
# Calibrate wrapper process overhead on this Linux runner without compiling or replaying a fixture.
calibration = []
# Keep plain and observed no-op calibration separate from all fixture work.
for label, arguments in [('plain-shell',['/bin/sh','-c','true']),
        ('observed-shell',[str(harness/'shell.py'),'-c','true']),
        ('plain-exec',['/usr/bin/true']),('observed-exec',[str(recorder)])]:
    trial_env = dict(env, WOVE_OBS_TARGET='__observer_calibration__', WOVE_PROFILE_REAL_CLANG='/usr/bin/true',
        WOVE_FRONTEND_EVENTS=str(output/'calibration-clang.jsonl'),
        WOVE_TEST_SCRIPT_TIMINGS=str(output/'calibration-recipes.jsonl'))
    # Twelve tiny controls expose wrapper startup without a workload timing sweep.
    for ordinal in range(12):
        began=time.monotonic()
        first=resource.getrusage(resource.RUSAGE_CHILDREN)
        subprocess.run(arguments,env=trial_env,check=True)
        last=resource.getrusage(resource.RUSAGE_CHILDREN)
        calibration.append(dict(label=label,ordinal=ordinal,wall_seconds=time.monotonic()-began,
            cpu_seconds=last.ru_utime+last.ru_stime-first.ru_utime-first.ru_stime))
write('observer-calibration.json',calibration)

write('resources-before.json',snapshot())
stop = threading.Event()

# Resource sampling runs separately from fixture timing and never inspects program source.
def sample():
    # One independent stream contains the sampler's raw counters.
    with (output/'resources.jsonl').open('w') as stream:
        # Stop sampling when the ordinary Make child reaches a terminal state.
        while not stop.wait(1):
            stream.write(json.dumps(snapshot())+'\n')
            stream.flush()

sampler=threading.Thread(target=sample,daemon=True)
sampler.start()
started=time.monotonic()
usage=resource.getrusage(resource.RUSAGE_CHILDREN)
# Retain the complete workload output even if an original assertion fails.
try:
    # No observer rewrites diagnostic or program-output bytes.
    with (output/'native-cli.log').open('wb') as log:
        result=subprocess.run(command,cwd=source,env=env,stdout=log,stderr=subprocess.STDOUT)
finally:
    stop.set()
    sampler.join()
elapsed=time.monotonic()-started
finished=resource.getrusage(resource.RUSAGE_CHILDREN)
write('resources-after.json',snapshot())
after=inputs()
write('input-changes.json',{name:[before.get(name),after.get(name)] for name in before.keys()|after.keys() if before.get(name)!=after.get(name)})
write('result.json',dict(exit=result.returncode,wall_seconds=elapsed,user_seconds=finished.ru_utime-usage.ru_utime,
    system_seconds=finished.ru_stime-usage.ru_stime,inputs_unchanged=before==after,
    observer_limits='Instrumented total includes shell/Python recorder startup, logging and resource sampling. Nested CPU records must not be added together. Per-command child CPU excludes recorder self cost; recipe CPU includes its descendants. No ordinary timing or fixed overhead subtraction is claimed.'))
assert before==after,'tracked workload changed'
raise SystemExit(result.returncode)
