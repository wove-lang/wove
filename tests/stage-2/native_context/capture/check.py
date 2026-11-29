# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from certify import dependency_trace, include_paths


# Keep project flags, file inventories and expected output spellings in external fixture data.
def read_manifest(path):
	return json.loads("\n".join(line for line in path.read_text().splitlines() if not line.startswith("//")))


# Exercise native complete capture, dependency resolution, exact freshness and restoration with real selected Clang jobs.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	spec = read_manifest(fixtures / "cases.jsonc")
	manifest = (fixtures / spec["dependencies"]).resolve()
	dependencies = read_manifest(manifest)
	clang = os.environ.get("CLANG", "clang")
	with TemporaryDirectory(prefix="context-capture-probe-") as temporary:
		directory = Path(temporary).resolve()
		(directory / "wovec.jsonc").write_text(json.dumps(spec["project"]))
		program = directory / "probe"
		subprocess.run([compiler, "bin", fixtures / spec["source"], "-o", program], cwd=directory, check=True, timeout=180)
		dependency_program = directory / "dependencies"
		subprocess.run([compiler, "bin", fixtures / spec["dependency_source"], "-o", dependency_program], cwd=directory, check=True, timeout=180)
		for case in dependencies["cases"]:
			with TemporaryDirectory(prefix="context-capture-inputs-") as inner:
				project = Path(inner).resolve()
				for name in dependencies["files"]:
					shutil.copyfile(manifest.parent / name, project / name)
				options = project / spec["options"]
				options.write_bytes(b"".join(value.encode() + b"\0" for value in [*dependencies["compile"], *case["compile"]]))
				source = project / dependencies["source"]
				operand = source.name if case.get("source_relative") else source
				before = source.read_bytes()
				outputs = [project / name for name in spec["outputs"]]
				result = subprocess.run([program, clang, options, operand, *outputs], cwd=project, capture_output=True, timeout=60)
				assert result.returncode == 0 and not result.stdout and not result.stderr, (case, result)
				assert source.read_bytes() == before
				root = Path(case["root"]) if case["root"] is not None else None
				trace = dependency_trace(outputs[2].read_text(), source, project, root)
				assert set(include_paths(trace, project)) == {project / name for name in dependencies["files"]}, case
				query = [dependency_program, outputs[2], operand, str(root) if root is not None else ""]
				resolved = subprocess.run(query, cwd=project, capture_output=True, text=True, timeout=30)
				assert resolved.returncode == 0 and not resolved.stderr, (case, resolved)
				assert set(resolved.stdout.splitlines()) == {str(path) for path in include_paths(trace, project)}, (case, resolved)
				assert outputs[3].is_file() and Path(outputs[3].read_text()).is_dir()
				(project / dependencies["missing"]).unlink()
				unresolved = subprocess.run(query, cwd=project, capture_output=True, timeout=30)
				assert unresolved.returncode == 65 and not unresolved.stdout and not unresolved.stderr, (case, unresolved)
				result = subprocess.run([program, clang, options, operand, *outputs], cwd=project, capture_output=True, timeout=60)
				assert result.returncode == 65 and not result.stdout and not result.stderr, (case, result)
				assert source.read_bytes() == before
				print(case["name"])


if __name__ == "__main__":
	main()
