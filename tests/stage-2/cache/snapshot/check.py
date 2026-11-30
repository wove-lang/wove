# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Stage external byte cases and leave every normalization assertion in the standalone Wove fixture.
def main(probe, manifest):
	settings = json.loads('\n'.join(line for line in manifest.read_text().splitlines() if not line.startswith('//')))
	for case in settings['cases']:
		with TemporaryDirectory(prefix='wove-snapshot-text-') as temporary:
			root = Path(temporary).resolve()
			input = root / 'input.i'
			text = case['input'] + case.get('fill', '') * case.get('fillCount', 0) + case.get('suffix', '')
			data = text.encode() * case.get('repeat', 1)
			input.write_bytes(data)
			expected = '-'
			if 'expected' in case:
				expected = root / 'expected.i'
				expected.write_text(case['expected'])
			result = subprocess.run([probe, str(input), case.get('physical', settings['physical']),
				case.get('logical', settings['logical']), str(expected)], capture_output=True, timeout=30)
			assert (result.returncode, result.stdout, result.stderr) == (0, b'', b''), (case['name'], result)
			assert input.read_bytes() == data, case['name']
		print(case['name'], flush=True)


if __name__ == '__main__':
	main(*(Path(value).resolve() for value in sys.argv[1:]))
