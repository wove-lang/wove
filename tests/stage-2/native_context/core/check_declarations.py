# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from pathlib import Path
import re
import subprocess
import sys

from check_lex import read_manifest, reference_tokens
from certify import declarations, Declined


# Compare full selected keys, token sequences and ordered unselected native context against the independent reference.
def main():
	program = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	spec = read_manifest(fixtures / 'cases.jsonc')
	manifest = (fixtures / spec['certificate_manifest']).resolve()
	certificate = read_manifest(manifest)
	files = {manifest.parent / case['serial'] for case in certificate['cases']}
	files.update(manifest.parent / name for case in certificate['cases'] for name in case['parts'])
	files.update(fixtures / case['file'] for case in spec['lexer'] if not case['exit'])
	files.update(Path(value).resolve() for value in sys.argv[2:])
	kinds = {1: 'type', 2: 'function', 3: 'prototype', 4: 'object', 5: 'type-context'}
	for path in sorted(files):
		source = path.read_text()
		data = source.encode()
		tokens = reference_tokens(source)
		words = [data[first:last].decode() for _, first, last in tokens]
		for closed in (False, True):
			names = re.compile(r'[A-Za-z_][A-Za-z_0-9]*' if closed else certificate['names'])
			context = []
			try:
				expected = list(declarations(source, names, closed=closed, context=context))
			except Declined:
				expected = None
			result = subprocess.run([program, path, str(int(closed))], capture_output=True, text=True, timeout=30)
			assert not result.stderr, (path, closed, result)
			if expected is None:
				assert result.returncode == 65 and not result.stdout, (path, closed, result)
				continue
			assert result.returncode == 0, (path, closed, result)
			actual = []
			native = []
			for line in result.stdout.splitlines():
				kind, start, end, first, last, body, flags = (int(word) for word in line.split('\t'))
				assert 0 <= first < last <= len(tokens), (path, line)
				value = tuple(words[first:last])
				if kind in (0, 6):
					native.append(value)
				else:
					name = data[start:end].decode() if start >= 0 else ''
					actual.append(((kinds[kind], name), value))
			assert actual == expected, (path, closed, len(actual), len(expected),
				next(((repr(a)[:1000], repr(b)[:1000]) for a, b in zip(actual, expected) if a != b), None))
			assert native == context, (path, closed, len(native), len(context),
				next(((repr(a)[:1000], repr(b)[:1000]) for a, b in zip(native, context) if a != b), None))
			print(path.name, 'closed' if closed else 'native')


if __name__ == '__main__':
	main()
