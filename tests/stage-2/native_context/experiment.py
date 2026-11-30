# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Measure the internal body-context prototype over one fixed compiler source snapshot."""

import json
import os
from pathlib import Path
import platform
import re
import resource
import shutil
import subprocess
import sys
import time

from certify import certify
from check import invoke


# Retain every command's output and exact duration beside the experiment artifacts.
def run(arguments, directory, name, environment):
	started = time.perf_counter()
	result = subprocess.run(arguments, cwd=directory, env=environment, capture_output=True, timeout=600)
	(directory / (name + '.stdout')).write_bytes(result.stdout)
	(directory / (name + '.stderr')).write_bytes(result.stderr)
	assert result.returncode == 0, (arguments, result.returncode, result.stderr[-4000:])
	return time.perf_counter() - started


# Use matching project settings and source/build metadata for every normal and partitioned emission.
def measure(compiler, source, directory, names, spec, clang):
	directory.mkdir()
	(directory / 'wovec.jsonc').write_text(json.dumps(spec['project']))
	entry = source / spec['entry']
	environment = {key: value for key, value in os.environ.items() if not key.startswith('WOVE_CONTEXT_') and key != 'WOVE_NATIVE_PLAN'}
	tool = directory / 'clang-count.py'
	shutil.copyfile(Path(__file__).with_name('clang-fault.py'), tool)
	tool.chmod(0o755)
	log = directory / 'clang-calls.jsonl'
	control = directory / 'clang-control.json'
	control.write_text(json.dumps({'program': clang, 'query': [], 'log': str(log)}))
	environment['CLANG'] = str(tool)
	environment['WOVE_CONTEXT_CLANG_CONTROL'] = str(control)
	os.environ['WOVE_CONTEXT_CLANG_CONTROL'] = str(control)
	header = directory / 'context-interface.h'
	started = time.perf_counter()
	invoke(compiler, directory, ['cc', str(entry), '-o', 'serial'], overrides=environment)
	serial_emission = time.perf_counter() - started
	serial = directory / '.wovec-cache/default/serial/bin/main.c'
	started = time.perf_counter()
	rows = invoke(compiler, directory, ['cc', str(entry), '-o', 'planned'], header, len(names), environment)
	emission = time.perf_counter() - started
	assert any(row.kind == 'closure-interface' for row in rows) and not any(row.kind == 'closure-incomplete' for row in rows)
	planned = directory / '.wovec-cache/default/planned/bin/main.c'
	assert serial.read_bytes() == planned.read_bytes()
	callbacks = re.findall(spec['callback_pattern'], header.read_text())
	packed = (directory / 'context-options.bin').read_bytes()
	assert packed.endswith(b'\0')
	selected = [word.decode() for word in packed.split(b'\0')[:-1]]
	assert all(word in selected for word in spec['compile']), selected
	assert not any(word.startswith(prefix) for word in selected for prefix in spec['excluded_compile_prefixes']), selected
	native_started = time.perf_counter()
	native_before = resource.getrusage(resource.RUSAGE_CHILDREN)
	native_rows = invoke(compiler, directory, ['cc', str(entry), '-o', 'planned'], header, len(names),
		dict(environment, WOVE_CONTEXT_CERTIFICATE='1'))
	native_seconds = time.perf_counter() - native_started
	native_after = resource.getrusage(resource.RUSAGE_CHILDREN)
	native_cpu = native_after.ru_utime + native_after.ru_stime - native_before.ru_utime - native_before.ru_stime
	native_proofs = [row for row in native_rows if row.kind == 'closure-certificate']
	assert len(native_proofs) == 1 and native_proofs[0].start == native_proofs[0].end == 0, native_proofs
	proof = certify(str(tool), selected, directory, names, spec['proof_pattern'], callbacks, abi_verified=True)
	parts = [directory / 'main.c', *(directory / name for name in names)]
	objects = [part.with_suffix('.o') for part in parts]
	started = time.perf_counter()
	for index, (part, output) in enumerate(zip(parts, objects)):
		flags = ['-ffreestanding'] if index else []
		run([str(tool), *selected, *flags, '-c', str(part), '-o', str(output)], directory, f'object-{index}', environment)
	run([str(tool), *spec['link'], *(str(path) for path in objects), '-o', str(directory / 'wovec')], directory, 'link', environment)
	native = time.perf_counter() - started
	global_definitions = {}
	for output in objects:
		symbols = subprocess.check_output(['nm', '-g', str(output)], text=True)
		(directory / (output.name + '.symbols')).write_text(symbols)
		for line in symbols.splitlines():
			fields = line.split()
			if len(fields) >= 2 and fields[-2] != 'U' and re.fullmatch(spec['symbol_pattern'], fields[-1].lstrip('_')):
				name = fields[-1].lstrip('_')
				assert name not in global_definitions, name
				global_definitions[name] = output.name
	assert callbacks and all(name in global_definitions for name in callbacks)
	# Compile the serial source at the identical main.c path, then restore the selected native object input.
	saved = parts[0].read_bytes()
	try:
		parts[0].write_bytes((directory / 'context-serial.c').read_bytes())
		serial_native = run([str(tool), *selected, *spec['link'], str(parts[0]), '-o', str(directory / 'serial-wovec')], directory, 'serial-build', environment)
	finally:
		parts[0].write_bytes(saved)
	# Execute the resulting compiler, compare its complete compiler C, and run an ordinary final-compiler smoke.
	run([str(directory / 'wovec'), 'cc', str(entry), '-o', 'verified'], directory, 'compiler-parity', environment)
	assert (directory / '.wovec-cache/default/verified/bin/main.c').read_bytes() == serial.read_bytes()
	smoke = Path(__file__).resolve().parent / spec['smoke']
	run([str(directory / 'wovec'), 'bin', str(smoke), '-o', str(directory / 'smoke')], directory, 'smoke-build', environment)
	result = subprocess.run([str(directory / 'smoke')], capture_output=True, timeout=30)
	assert result.returncode == spec['exit'] and not result.stdout and not result.stderr
	body_rows = [row for row in rows if row.kind == 'closure']
	calls = [json.loads(line) for line in log.read_text().splitlines()]
	abi = [call for call in calls if 'wvrt_context_certificate' in call['arguments']]
	assert len(abi) == 6, abi
	for call in calls:
		call['frontend'] = not any(word in call['arguments'] for word in ('-print-resource-dir', '-###', '--version')) and (any(str(word).endswith('.c') for word in call['arguments']) or '-E' in call['arguments'])
	return {'body_units': len(names), 'bodies': len(body_rows), 'admitted': sum(row.last == 0 for row in body_rows),
		'reasons': {str(reason): sum(row.last == reason for row in body_rows) for reason in sorted({row.last for row in body_rows})},
		'bytes': {path.name: path.stat().st_size for path in parts}, 'serial_emission_seconds': serial_emission,
		'emission_and_abi_seconds': emission, 'serial_native_seconds': serial_native, 'split_native_seconds': native,
		'certificate': proof, 'native_certificate': native_proofs[0]._asdict(), 'native_emission_and_certificate_seconds': native_seconds, 'native_emission_and_certificate_cpu_seconds': native_cpu, 'abi_frontends': len(abi), 'abi_seconds': sum(call['seconds'] for call in abi), 'clang_calls': calls, 'object_frontends': len(objects), 'links': 1, 'global_symbols': len(global_definitions), 'callbacks': len(callbacks),
		'build_seconds': emission + proof['seconds'] + native, 'smoke': result.returncode}


# Only this opt-in development runner builds compiler experiments; ordinary native jobs admission is untouched.
def main():
	compiler, source, destination = (Path(value).resolve() for value in sys.argv[1:4])
	fixtures = Path(__file__).resolve().parent
	spec = json.loads('\n'.join(line for line in (fixtures / 'experiment.jsonc').read_text().splitlines() if not line.startswith('//')))
	clang = os.environ.get('CLANG', '/usr/bin/clang')
	destination.mkdir()
	report = {'host': platform.platform(), 'machine': platform.machine(), 'cpus': os.cpu_count(),
		'clang': subprocess.check_output([clang, '--version'], text=True), 'configuration': spec, 'runs': []}
	for repetition in range(spec['repetitions']):
		for names in spec['parts']:
			result = measure(compiler, source, destination / f'run-{repetition}-units-{len(names)}', names, spec, clang)
			report['runs'].append(result)
			(destination / 'results.json').write_text(json.dumps(report, indent=2) + '\n')
			print(json.dumps(result), flush=True)


if __name__ == '__main__':
	main()
