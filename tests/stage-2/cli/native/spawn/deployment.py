# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import os
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check import manifest_rows
from check_native_header import check_case


# Keep deployment checking in Clang while using the same installed-provider fixtures for both origins.
def main(compiler, runtime, fixtures):
	if sys.platform != 'darwin':
		print('spawn deployment cases require a Darwin SDK; not executed')
		return
	clang = os.environ.get('CLANG', 'clang')
	with TemporaryDirectory(prefix='wove-spawn-deployment-') as temporary:
		root = Path(temporary)
		installed = root / 'wovec'
		shutil.copy2(compiler, installed)
		for origin, deployment, member, source, expected in manifest_rows(fixtures / 'deployment.tsv'):
			header = '<spawn.h>' if origin == 'bundled' else './user.h'
			flags = ['-D_DARWIN_C_SOURCE=1', '-DFIXTURE_KIND=0', '-mmacosx-version-min=' + deployment]
			if member.endswith('_np'):
				flags.append('-Wno-deprecated-declarations')
			label = origin + '-' + deployment + '-' + member
			# The bridge admits the SDK declaration; an actual unsupported call retains Clang's availability error.
			check_case(installed, clang, runtime, fixtures, root / (label + '-check'), header, 'c17', flags,
				source=source, selection=member, check_only=True)
			check_case(installed, clang, runtime, fixtures, root / (label + '-bin'), header, 'c17', flags,
				source=source, selection=member, execute=expected == '-', native_error=None if expected == '-' else expected)
			print(label, flush=True)


if __name__ == '__main__':
	main(*(Path(value).resolve() for value in sys.argv[1:]))
