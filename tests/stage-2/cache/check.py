# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Execute the Wove assertions with exact streams; Python only stages host filesystem conditions.
def run(probe, operation, parent, key, object, expected, reference, alternate=None):
	arguments = [probe, operation, str(parent), key, str(object), 'yes' if expected else 'no', str(reference)]
	if alternate is not None:
		arguments.append(str(alternate))
	result = subprocess.run(arguments, capture_output=True, timeout=30)
	assert (result.returncode, result.stdout, result.stderr) == (0, b'', b''), (arguments, result)


# Locate the single published record without implementing its key or metadata encoding in the transport.
def record_path(parent):
	entries = [path for path in (parent / 'objects-base62-v1').iterdir() if path.name != 'owner']
	assert len(entries) == 1, entries
	return entries[0]


# Materialize each manifest mutation around an ordinary successful publication.
def check_case(probe, settings, case, root):
	parent = root / 'cache'
	source = root / 'source'
	source.write_bytes(bytes.fromhex(settings['payload']) * case.get('repeat', 1))
	source.chmod(0o644)
	output = root / 'restored'
	key = settings['key']
	# A pre-existing unmarked namespace must never gain the compiler's marker.
	if case.get('open') == 'unmarked':
		namespace = parent / 'objects-base62-v1'
		namespace.mkdir(parents=True, mode=0o700)
		run(probe, 'open', parent, key, output, False, source)
		assert not list(namespace.iterdir())
		return
	# Source admission cases must not publish any entry, even if the namespace can be created.
	if 'source' in case:
		kind = case['source']
		if kind == 'empty':
			source.write_bytes(b'')
		elif kind == 'symlink':
			original = root / 'original'
			source.rename(original)
			source.symlink_to(original)
		else:
			os.link(source, root / 'alias')
		run(probe, 'store', parent, key, source, case['expect'], source)
		assert sorted(path.name for path in (parent / 'objects-base62-v1').iterdir()) == ['owner']
		return
	run(probe, 'store', parent, key, source, True, source)
	entry = record_path(parent)
	namespace = entry.parent
	marker = namespace / 'owner'
	before = entry.read_bytes()
	# Directory and marker cases assert failed admission through the Wove store opener.
	if 'open' in case:
		kind = case['open']
		if kind == 'namespace-symlink':
			actual = root / 'actual-namespace'
			namespace.rename(actual)
			namespace.symlink_to(actual, target_is_directory=True)
		elif kind == 'parent-symlink':
			actual = root / 'actual-parent'
			parent.rename(actual)
			parent.symlink_to(actual, target_is_directory=True)
		elif kind == 'parent-traversal':
			(parent / 'child').mkdir()
			parent = parent / 'child/..'
		elif kind == 'wrong-marker':
			marker.write_bytes(b'unrecognized marker\n')
		elif kind == 'marker-symlink':
			actual = root / 'actual-marker'
			marker.rename(actual)
			marker.symlink_to(actual)
		elif kind == 'namespace-mode':
			namespace.chmod(0o777)
		else:
			marker.chmod(0o644)
		run(probe, 'open', parent, key, output, case['expect'], source)
		return
	# Optional writes into read-only storage must preserve the earlier complete record.
	if case.get('writeBlocked'):
		namespace.chmod(0o500)
		try:
			run(probe, 'store', parent, key, source, case['expect'], source)
			assert entry.read_bytes() == before
		finally:
			namespace.chmod(0o700)
		return
	# Raw record edits are supplied by data, while record acceptance stays in Wove.
	if 'truncate' in case:
		entry.write_bytes(before[:case['truncate']])
	if 'replace' in case:
		offset, value = case['replace']
		changed_bytes = bytearray(before)
		changed_bytes[offset:offset + len(value) // 2] = bytearray.fromhex(value)
		entry.write_bytes(changed_bytes)
	if 'append' in case:
		entry.write_bytes(before + bytes.fromhex(case['append']))
	mutation = case.get('mutation')
	# Special file kinds and aliases test the real no-follow and regular-file checks.
	if mutation:
		if mutation == 'remove':
			entry.unlink()
		elif mutation == 'entry-symlink':
			actual = root / 'external-record'
			entry.rename(actual)
			entry.symlink_to(actual)
		elif mutation == 'entry-hardlink':
			os.link(entry, root / 'record-alias')
		elif mutation == 'entry-directory':
			entry.unlink()
			entry.mkdir()
		elif mutation == 'entry-fifo':
			entry.unlink()
			os.mkfifo(entry, 0o600)
		else:
			entry.chmod(0o644)
	# An occupied private destination belongs to its previous owner and must remain untouched.
	preserved = b'previous output\x00'
	if 'destination' in case:
		if case['destination'] == 'regular':
			output.write_bytes(preserved)
		else:
			actual = root / 'external-output'
			actual.write_bytes(preserved)
			output.symlink_to(actual)
	if case.get('otherKey'):
		key = settings['otherKey']
	run(probe, case.get('operation', 'restore'), parent, key, output, case['expect'], source)
	if 'destination' in case:
		assert output.read_bytes() == preserved
	elif case.get('absent'):
		assert not os.path.lexists(output)
	elif not case['expect']:
		assert not output.exists()
	if mutation == 'entry-symlink':
		assert (root / 'external-record').read_bytes() == before


# Interleave atomic replacement and private restores; every accepted object must match one complete writer payload.
def check_race(probe, settings, root):
	parent = root / 'cache'
	key = settings['key']
	sources = [root / str(index) for index in range(settings['race']['writers'])]
	for index, source in enumerate(sources):
		source.write_bytes(bytes([index]) * (129 + index * 128))
	run(probe, 'store', parent, key, sources[0], True, sources[0])

	# Each publisher reuses its own exclusive staging name only after the preceding rename completed.
	def writer(source):
		for _ in range(settings['race']['writes']):
			run(probe, 'store', parent, key, source, True, source)

	# Each fresh lookup proves either a complete private hit or a clean miss during replacement.
	def reader():
		for index in range(settings['race']['reads']):
			run(probe, 'race-restore', parent, key, root / ('restored-' + str(index)), True, sources[0], sources[1])

	with ThreadPoolExecutor(max_workers=len(sources) + 1) as pool:
		jobs = [pool.submit(writer, source) for source in sources] + [pool.submit(reader)]
		for job in jobs:
			job.result()
	# Once all publishers finish, the stable complete entry must restore successfully.
	run(probe, 'restore', parent, key, root / 'restored-final', True, sources[0], sources[1])
	assert not list((parent / 'objects-base62-v1').glob('*.tmp'))


# Keep captures independent from all source trees and exercise the same manifest on each supported POSIX host.
def main(probe, manifest):
	settings = json.loads('\n'.join(line for line in manifest.read_text().splitlines() if not line.startswith('//')))
	for case in settings['cases']:
		with TemporaryDirectory(prefix='wove-cache-') as temporary:
			check_case(probe, settings, case, Path(temporary).resolve())
		print(case['name'], flush=True)
	with TemporaryDirectory(prefix='wove-cache-race-') as temporary:
		check_race(probe, settings, Path(temporary).resolve())
	print('concurrent complete-record replacement', flush=True)


if __name__ == '__main__':
	main(*(Path(value).resolve() for value in sys.argv[1:]))
