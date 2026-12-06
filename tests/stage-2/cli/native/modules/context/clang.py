#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Retain native invocation metadata without interpreting compiler inputs."""

import json
import os
import subprocess
import sys
import time


# Preserve the actual tool streams and record its completed child-directory context.
def main():
	started = time.monotonic_ns()
	result = subprocess.run([os.environ['WOVE_TEST_CLANG'], *sys.argv[1:]], check=False)
	row = {'directory': os.getcwd(), 'trace': os.environ.get('CC_PRINT_OPTIONS_FILE', ''),
		'arguments': sys.argv[1:], 'status': result.returncode}
	# Timing is an opt-in execution observation; ordinary fixture rows retain their existing fields.
	if os.environ.get('WOVE_TEST_TIMING') == '1':
		import resource
		usage = resource.getrusage(resource.RUSAGE_CHILDREN)
		row.update(started_ns=started, elapsed_ns=time.monotonic_ns() - started,
			child_user_seconds=usage.ru_utime, child_system_seconds=usage.ru_stime)

	descriptor = os.open(os.environ['WOVE_TEST_INVOCATIONS'], os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600)
	try:
		os.write(descriptor, json.dumps(row).encode() + b'\0')
	finally:
		os.close(descriptor)
	return result.returncode if result.returncode >= 0 else 128 - result.returncode


# Execute only when selected as the external Clang observer.
if __name__ == '__main__':
	sys.exit(main())
