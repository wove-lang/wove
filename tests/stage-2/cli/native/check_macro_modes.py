# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run native CLI fixtures against the macro inventory of the configured C header."""

from functools import cache
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check import check_case, manifest_rows


# Decode only the named Clang JSON enum generated for explicit fixture requirements.
@cache
def macro_inventory(frontend, standard, header, flags=(), names=()):
	lines = []
	# Clang owns conditional preprocessing; the harness never reads macro definitions.
	for ordinal, name in enumerate(names):
		lines.extend((f"#if defined({name})", f"enum {{ wove_present_{ordinal} = 1 }};", "#else",
			f"enum {{ wove_present_{ordinal} = 0 }};", "#endif"))
	capture = subprocess.check_output([frontend, f"-std={standard}", *flags,
		"-Xclang", "-ast-dump=json", "-fsyntax-only", "-x", "c", "-include", header, "-"],
		input=("\n".join(lines) + "\n").encode(), timeout=30)
	values = {}
	# AST nodes are structured data supplied by Clang, including folded enumerator values.
	def visit(node):
		if node.get("kind") == "EnumConstantDecl" and node.get("name", "").startswith("wove_present_"):
			stack = list(node.get("inner", ()))
			while stack:
				child = stack.pop()
				if child.get("kind") == "ConstantExpr" and "value" in child:
					values[node["name"]] = child["value"]
				stack.extend(child.get("inner", ()))
		for child in node.get("inner", ()):
			visit(child)
	visit(json.loads(capture))
	assert len(values) == len(names), (header, names, values)
	return frozenset(name.encode() for ordinal, name in enumerate(names)
		if values[f"wove_present_{ordinal}"] == "1")


# Query the native declaration itself when a fixture needs a function, not a macro.
@cache
def declaration_available(frontend, standard, header, name, flags=()):
	result = subprocess.run(
		[frontend, f"-std={standard}", *flags, "-Werror", "-fsyntax-only", "-x", "c", "-include", header, "-"],
		input=f"void wove_header_declaration(void) {{ (void)&{name}; }}\n".encode(),
		capture_output=True, timeout=30)
	return result.returncode == 0


# Reuse ordinary publication, diagnostic, and execution expectations for matching cases.
def main():
	compiler, manifest = (Path(value).resolve() for value in sys.argv[1:])
	frontend = os.environ.get("CLANG", "clang")
	clang = [os.environ.get("WOVE_TEST_CLANG", "clang"), "-std=c11",
		*shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))]
	runtime = Path(os.environ.get("WOVE_TEST_RUNTIME", "runtime/wove_runtime.c")).resolve()
	with TemporaryDirectory(prefix="native-macro-modes-") as install:
		installed = Path(install) / compiler.name
		shutil.copy2(compiler, installed)
		for standard, header, name, required, *row in manifest_rows(manifest):
			present = name.encode() in macro_inventory(frontend, standard, header, names=(name,))
			if present == (required == "present"):
				check_case(installed, clang, runtime, manifest.parent, row)


if __name__ == "__main__":
	main()
