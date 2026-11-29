# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Measure native/Python gates over the same saved graph-derived staged inputs."""

import hashlib
import json
import os
from pathlib import Path
import resource
import shutil
import subprocess
import sys
import time

from certify import certify


# The replay program only consumes a graph-derived witness produced by the real compiler experiment.
def measure(mode, program, header, units):
	project = header.parent
	tool = project / 'clang-certificate.py'
	log = project / ('certificate-' + mode + '.calls.jsonl')
	control = project / ('certificate-' + mode + '.control.json')
	if log.exists():
		log.unlink()
	control.write_text(json.dumps({'program': os.environ.get('WOVE_MEASURE_CLANG', 'clang'), 'query': [], 'log': str(log)}))
	environment = dict(os.environ, CLANG=str(tool), WOVE_CONTEXT_CLANG_CONTROL=str(control))
	parts = [f'unit-{index:07d}.c' for index in range(units)]
	files = ['main.c', 'context-serial.c', 'context-interface.h', 'context-witness.h', 'context-callbacks.bin',
		'context-options.bin', 'wove_runtime.h', 'wove_runtime.c', *parts]
	before = {name: hashlib.sha256((project / name).read_bytes()).hexdigest() for name in files}
	started = time.perf_counter()
	if mode == 'native':
		result = subprocess.run([program, header, str(units)], cwd=project, env=environment, capture_output=True, text=True, timeout=180)
		assert result.returncode == 0 and not result.stderr, result
		error, reason, declarations, definitions, inputs = (int(value) for value in result.stdout.split())
		assert error == reason == 0, result
		usage = resource.getrusage(resource.RUSAGE_CHILDREN)
		cpu = usage.ru_utime + usage.ru_stime
	else:
		os.environ.update(environment)
		options = [word.decode() for word in (project / 'context-options.bin').read_bytes().split(b'\0')[:-1]]
		callbacks = [word.decode() for word in (project / 'context-callbacks.bin').read_bytes().split(b'\0') if word]
		proof = certify(str(tool), options, project, parts, r'(?:wg[A-Za-z0-9_]+|wvrt_[A-Za-z0-9_]+|main)', callbacks, abi_verified=True)
		declarations, definitions, inputs = proof['declarations'], proof['definitions'], len(proof['include_sha256'])
		usage = resource.getrusage(resource.RUSAGE_SELF)
		children = resource.getrusage(resource.RUSAGE_CHILDREN)
		cpu = usage.ru_utime + usage.ru_stime + children.ru_utime + children.ru_stime
	elapsed = time.perf_counter() - started
	assert all(hashlib.sha256((project / name).read_bytes()).hexdigest() == digest for name, digest in before.items())
	calls = [json.loads(line) for line in log.read_text().splitlines()]
	preprocessing = [call for call in calls if '-Werror=date-time' in call['arguments']]
	abi = [call for call in calls if 'wvrt_context_certificate' in call['arguments']]
	assert len(preprocessing) == units + 2 and len(abi) == (3 if mode == 'native' else 0), calls
	assert len(calls) == units + (6 if mode == 'native' else 3), calls
	return {'mode': mode, 'units': units, 'wall_seconds': elapsed, 'cpu_seconds': cpu,
		'peak_rss_bytes': usage.ru_maxrss * (1 if sys.platform == 'darwin' else 1024),
		'declarations': declarations, 'definitions': definitions, 'inputs': inputs, 'clang_calls': len(calls),
		'abi_frontends': len(abi), 'preprocess_frontends': len(preprocessing),
		'capture_bytes': sum(call['stdout_bytes'] for call in preprocessing),
		'capture_sha256': [call['stdout_sha256'] for call in preprocessing], 'source_sha256': before}


# Isolate each mode in a fresh measuring process so peak memory and CPU do not inherit earlier builds or object-runner work.
def main():
	if sys.argv[1] in ('native', 'python'):
		mode, program, header, units = sys.argv[1:]
		print(json.dumps(measure(mode, Path(program).resolve(), Path(header).resolve(), int(units))))
		return
	program, header, units = sys.argv[1:]
	header = Path(header).resolve()
	tool = header.parent / 'clang-certificate.py'
	shutil.copyfile(Path(__file__).with_name('clang-fault.py'), tool)
	tool.chmod(0o755)
	environment = dict(os.environ, WOVE_MEASURE_CLANG=os.environ.get('CLANG', 'clang'))
	reports = []
	for mode in ('native', 'python'):
		result = subprocess.run([sys.executable, __file__, mode, str(Path(program).resolve()), str(header), units],
			env=environment, capture_output=True, text=True, check=True, timeout=240)
		reports.append(json.loads(result.stdout))
	assert reports[0]['capture_sha256'] == reports[1]['capture_sha256'], reports
	assert reports[0]['declarations'] == reports[1]['declarations'] and reports[0]['definitions'] == reports[1]['definitions'], reports
	(header.parent / 'certificate-measurements.json').write_text(json.dumps(reports, indent=2) + '\n')
	for report in reports:
		print(json.dumps({key: value for key, value in report.items() if key not in ('capture_sha256', 'source_sha256')}))


if __name__ == '__main__':
	main()
