# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Keep the immutable-input and graph assertions in Wove, with host code only staging data and compiling its C consumer.
def main(probe, manifest):
	settings = json.loads('\n'.join(line for line in manifest.read_text().splitlines() if not line.startswith('//')))
	clang = os.environ.get('WOVE_TEST_CLANG', 'clang')
	with TemporaryDirectory(prefix='wove-cache-live-') as temporary:
		reference = Path(temporary).resolve() / 'reference.key'
		for case in settings['cases']:
			root = Path(temporary).resolve() / case['directory']
			root.mkdir()
			for name, text in settings['files'].items():
				(root / name).write_text(text)
			result = subprocess.run([probe, clang, str(root), str(reference) if reference.exists() else '-'], capture_output=True, timeout=30)
			assert (result.returncode, result.stdout, result.stderr) == (0, b'', b''), (case['name'], result)
			if not reference.exists():
				shutil.copyfile(root / 'candidate.key', reference)
			consumer = root / 'consumer'
			linked = subprocess.run([clang, '-std=c11', str(root / 'consumer.c'), str(root / 'unit.o'), '-o', str(consumer)],
				capture_output=True, timeout=30)
			assert (linked.returncode, linked.stdout, linked.stderr) == (0, b'', b''), linked
			run = subprocess.run([str(consumer)], capture_output=True, timeout=30)
			assert (run.returncode, run.stdout, run.stderr) == (0, b'', b''), run
			print(case['name'], flush=True)


if __name__ == '__main__':
	main(*(Path(value).resolve() for value in sys.argv[1:]))
