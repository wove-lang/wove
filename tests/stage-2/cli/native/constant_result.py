# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import re
import subprocess


# Read each requested Wove function using one unchanged optimized C compilation.
def folded_i32_results(clang, runtime, project, standard, flags, functions):
	source = project / ".wovec-cache/default/out/bin/main.c"
	result = subprocess.run([clang, f"-std={standard}", *flags, "-I", project, "-I", runtime,
		"-O2", "-S", "-emit-llvm", source, "-o", "-"],
		cwd=project, capture_output=True, text=True, timeout=30)
	assert result.returncode == 0, (project.name, result.stderr)
	values = {}
	for name in functions:
		entries = re.findall(r"^define [^\n]* @w+gf[A-Za-z0-9]+_" + re.escape(name)
			+ r"\([^\n]*\{\n(.*?)^}", result.stdout, re.S | re.M)
		assert len(entries) == 1, (project.name, name, result.stdout)
		body = entries[0].strip().removeprefix("entry:").strip()
		returned = re.fullmatch(r"ret i32 ([0-9]+)", body)
		assert returned, (project.name, name, entries[0])
		values[name] = int(returned[1])
	return values


# Read the optimized Wove entry's constant return without running the executable.
def folded_i32_result(clang, runtime, project, standard, flags):
	return folded_i32_results(clang, runtime, project, standard, flags, ("main",))["main"]
