# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys


# Route the normalized frontend through the recording proxy without changing its options.
def record_frontend(arguments, command, proxy, root=Path(".")):
	run = subprocess.run([*command, *arguments], capture_output=True)
	lines = []
	for line in run.stderr.decode().splitlines(keepends=True):
		if line.startswith(' "') and ' "-cc1"' in line:
			words = shlex.split(line)
			assert words[1] == "-cc1", words
			(root / "frontend.json").write_text(json.dumps({"program": words[0], "arguments": words[1:]}))
			line = re.sub(r'^ "(?:[^"\\]|\\.)*"', lambda _: " " + json.dumps(str(proxy.resolve())), line, count=1)
		lines.append(line)
	sys.stdout.buffer.write(run.stdout)
	sys.stderr.write("".join(lines))
	return run.returncode


# Execute the resolved frontend directly, with cc1 ahead of any SDK wrapper options.
def run_frontend(arguments, root=Path(".")):
	program = json.loads((root / "frontend.json").read_text())["program"]
	os.execvp(program, [program, *arguments])


# Check target, ABI and header-search state against the canonical driver job.
def check_frontend(calls, root=Path(".")):
	jobs = [arguments for arguments in calls if arguments[:1] == ["-cc1"]]
	assert len(jobs) == 1, jobs
	actual = jobs[0]
	expected = json.loads((root / "frontend.json").read_text())["arguments"]
	for option in ("-triple", "-target-abi", "-target-cpu", "-isysroot", "-resource-dir",
		"-I", "-isystem", "-internal-isystem", "-internal-externc-isystem", "-internal-iframework"):
		assert [actual[i + 1] for i, word in enumerate(actual[:-1]) if word == option] == [
			expected[i + 1] for i, word in enumerate(expected[:-1]) if word == option], (option, actual, expected)
	for word in expected:
		if word.startswith(("-fwchar-type=", "-fshort-wchar", "-fno-signed-char")):
			assert word in actual, (word, actual)
	assert not set(actual) & {"-include", "-include-pch", "-imacros", "-preamble-bytes"}, actual
	assert actual[actual.index("-x") + 1] == "c++", actual
	assert [word for word in actual if word.startswith("-std=")][-1] == "-std=c++20", actual
	return jobs
