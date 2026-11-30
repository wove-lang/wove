# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Stage complete and incomplete capture records while Wove checks the parsed jobs and snapshot results.
def main(job_probe, read_probe, manifest):
	settings = json.loads('\n'.join(line for line in manifest.read_text().splitlines() if not line.startswith('//')))
	for case in settings['cases']:
		with TemporaryDirectory(prefix='wove-cache-observed-') as temporary:
			root = Path(temporary).resolve()
			files = settings['files'] | case.get('files', {})
			for name, text in files.items():
				(root / name).write_text(text)
			for name in case.get('missing', []):
				(root / name).unlink(missing_ok=True)
			for name, extent in case.get('oversized', {}).items():
				with (root / name).open('r+b') as stream:
					stream.truncate(extent)
			if case['kind'] == 'job':
				argv = [job_probe, str(root / 'trace'), *case.get('paths', settings['paths'])]
				argv += [str(root / 'expected') if 'expected' in files else '-', case.get('program', '/tool/clang')]
			else:
				argv = [read_probe, str(root / 'raw'), str(root / 'stdout'), str(root / 'stderr')]
				argv += [case.get('context', settings['context']), *settings['paths'][2:]]
				argv += [str(root / 'expected') if 'expected' in files else '-', case.get('status', 'ok')]
			result = subprocess.run(argv, capture_output=True, timeout=30)
			assert (result.returncode, result.stdout, result.stderr) == (0, b'', b''), (case['name'], result)
		print(case['name'], flush=True)


if __name__ == '__main__':
	main(*(Path(value).resolve() for value in sys.argv[1:]))
