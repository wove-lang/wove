# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check import manifest_rows
from check_native_header import check_case


# Keep deployment checking in Clang for the installed spawn provider.
def main(compiler, runtime, fixtures):
	# Only Darwin SDKs define the selected deployment versions.
	if sys.platform != 'darwin':
		print('spawn deployment cases require a Darwin SDK; not executed')
		return
	clang = os.environ.get('CLANG', 'clang')
	# Stage the installed compiler and each deployment case in isolation.
	with TemporaryDirectory(prefix='wove-spawn-deployment-') as temporary:
		root = Path(temporary)
		installed = root / 'wovec'
		shutil.copy2(compiler, installed)
		# Compare the same action on supported and unsupported targets.
		for deployment, member, source, expected, supplied_flags in manifest_rows(fixtures / 'deployment.tsv'):
			header = '<spawn.h>'
			flags = json.loads(supplied_flags)
			label = deployment + '-' + member
			# Prove Wove admission independently before the expected Clang rejection.
			if expected != '-':
				check_case(installed, clang, runtime, fixtures, root / (label + '-check'), header, 'c17', flags,
					source=source, selection=member, check_only=True)
			check_case(installed, clang, runtime, fixtures, root / (label + '-bin'), header, 'c17', flags,
				source=source, selection=member, execute=expected == '-', native_error=None if expected == '-' else expected)
			print(label, flush=True)


if __name__ == '__main__':
	main(*(Path(value).resolve() for value in sys.argv[1:]))
