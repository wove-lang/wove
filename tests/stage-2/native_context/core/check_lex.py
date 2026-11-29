# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from certify import TOKEN, IDENTIFIER


# Keep all input paths and expected failures in checked-in manifests.
def read_manifest(path):
	return json.loads('\n'.join(line for line in path.read_text().splitlines() if not line.startswith('//')))


# Translate the independent reference's character offsets into byte spans without rescanning a prefix per token.
def reference_tokens(source):
	character = byte = 0
	rows = []
	for match in TOKEN.finditer(source):
		start = byte + len(source[character:match.start()].encode())
		end = start + len(match[0].encode())
		character, byte = match.end(), end
		if match.lastgroup in ('space', 'comment'):
			continue
		kind = {'directive': 5, 'quoted': 3, 'punct': 4}.get(match.lastgroup)
		if kind is None:
			kind = 1 if IDENTIFIER.fullmatch(match[0]) else 2
		rows.append((kind, start, end))
	return rows


# Compare every token boundary and spelling class, including the original minimal certificate inputs.
def main():
	program = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	spec = read_manifest(fixtures / 'cases.jsonc')
	certificate = (fixtures / spec['certificate_manifest']).resolve()
	cases = read_manifest(certificate)['cases']
	files = {certificate.parent / case['serial'] for case in cases}
	files.update(certificate.parent / name for case in cases for name in case['parts'])
	checks = [dict(name=path.name, path=path, exit=0) for path in sorted(files)]
	checks.extend(dict(case, path=fixtures / case['file']) for case in spec['lexer'])
	for case in checks:
		result = subprocess.run([program, case['path'], *case.get('arguments', [])],
			capture_output=True, text=True, timeout=30)
		assert result.returncode == case['exit'] and not result.stderr, (case['name'], result)
		if case['exit']:
			assert not result.stdout, case['name']
		else:
			actual = [tuple(int(word) for word in row.split('\t')) for row in result.stdout.splitlines()]
			expected = reference_tokens(case['path'].read_text())
			assert actual == expected, (case['name'], actual, expected)
		print(case['name'])


if __name__ == '__main__':
	main()
