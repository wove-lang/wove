# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from certify import dependency_trace, include_paths, Declined


# Resolve real Clang DOT captures with implicit and explicit default roots, then reject missing files.
def main():
	fixtures = Path(__file__).resolve().parent / 'dependencies'
	spec = json.loads('\n'.join(line for line in (fixtures / 'cases.jsonc').read_text().splitlines() if not line.startswith('//')))
	clang = os.environ.get('CLANG', 'clang')
	for case in spec['cases']:
		with TemporaryDirectory(prefix='native-context-dependencies-') as temporary:
			project = Path(temporary).resolve()
			for name in spec['files']:
				shutil.copyfile(fixtures / name, project / name)
			source = project / spec['source']
			graph = project / spec['graph']
			operand = source.name if case.get('source_relative') else source
			subprocess.run([clang, *spec['compile'], *case['compile'], '-Xclang', '-dependency-dot', '-Xclang', graph, operand],
				cwd=project, check=True, capture_output=True, timeout=60)
			root = Path(case['root']) if case['root'] is not None else None
			trace = dependency_trace(graph.read_text(), source, project, root)
			assert set(include_paths(trace, project)) == {project / name for name in spec['files']}, case['name']
			(project / spec['missing']).unlink()
			try:
				dependency_trace(graph.read_text(), source, project, root)
			except Declined as error:
				assert spec['decline'] in str(error), (case['name'], str(error))
			else:
				raise AssertionError(case['name'])
			print(case['name'])


if __name__ == '__main__':
	main()
