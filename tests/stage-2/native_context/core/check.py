# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_lex import read_manifest
from check_compare import check


# Exercise the pure observation reader through ordinary native builds using external fixture settings.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	spec = read_manifest(fixtures / "cases.jsonc")
	with TemporaryDirectory(prefix="wove-context-core-") as temporary:
		directory = Path(temporary)
		project = directory / "wovec.jsonc"
		project.write_text(json.dumps(spec["project"]))
		programs = {}
		for item in spec["builds"]:
			program = directory / item["name"]
			result = subprocess.run([compiler, "bin", fixtures / item["source"], "-o", program],
				cwd=directory, capture_output=True, text=True, timeout=180)
			assert result.returncode == 0 and not result.stdout and not result.stderr, (item, result)
			programs[item["name"]] = program
			if item["exit"]:
				result = subprocess.run([program], capture_output=True, timeout=30)
				assert result.returncode == item["exit"] and not result.stdout and not result.stderr, (item, result)
		for checker, name in (("check_lex.py", "lex"), ("check_declarations.py", "declarations")):
			subprocess.run([sys.executable, fixtures / checker, programs[name]], check=True, timeout=180)
		subprocess.run([sys.executable, fixtures / "check_punctuation.py", programs["punctuation"], programs["lex"]],
			check=True, timeout=180)
		for manifest in spec["comparison_manifests"]:
			check(programs["compare"], (fixtures / manifest).resolve())
		# The shared compiler source must also retain its intentionally small Python-seed compatibility.
		seed_source = directory / "seed.c"
		with seed_source.open("w") as output:
			subprocess.run([sys.executable, "tests/stage-2/emit_source_probe.py", "--make-deps", directory / "seed.d", fixtures / "seed.wove"],
				stdout=output, check=True, timeout=60)
		seed_program = directory / "seed"
		subprocess.run([os.environ.get("CLANG", "clang"), "-std=c11", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
			seed_source, "runtime/wove_runtime.c", "-Iruntime", "-o", seed_program], check=True, timeout=180)
		result = subprocess.run([seed_program], capture_output=True, timeout=30)
		assert result.returncode == 42 and not result.stdout and not result.stderr, result


if __name__ == "__main__":
	main()
