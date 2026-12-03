# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run native CLI fixtures against the macro inventory of the configured C header."""

from functools import cache
import argparse
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
from tempfile import TemporaryDirectory

from check import check_case, manifest_rows


# Decode only named integer facts produced by Clang for explicit fixture requirements.
@cache
def macro_facts(frontend, standard, names, flags=(), header=None, measured=False):
	lines = []
	# Clang owns macro syntax and conditional preprocessing; the harness reads only JSON values.
	for ordinal, name in enumerate(names):
		value = name if measured else "1"
		lines.extend((f"#if defined({name})", f"enum {{ wove_present_{ordinal} = ({value}) }};", "#else",
			f"enum {{ wove_present_{ordinal} = 0 }};", "#endif"))
	program = (frontend,) if isinstance(frontend, str) else frontend
	include = ("-include", header) if header else ()
	capture = subprocess.check_output([*program, f"-std={standard}", *flags,
		"-Xclang", "-ast-dump=json", "-fsyntax-only", "-x", "c", *include, "-"],
		input=("\n".join(lines) + "\n").encode(), timeout=30)
	values = {}
	# Folded enumerator values and node kinds are structured tool output.
	def visit(node):
		if node.get("kind") == "EnumConstantDecl" and node.get("name", "").startswith("wove_present_"):
			stack = list(node.get("inner", ()))
			while stack:
				child = stack.pop()
				if child.get("kind") == "ConstantExpr" and "value" in child:
					values[node["name"]] = int(child["value"])
				stack.extend(child.get("inner", ()))
		for child in node.get("inner", ()):
			visit(child)
	visit(json.loads(capture))
	assert len(values) == len(names), (header, names, values)
	return {name: values[f"wove_present_{ordinal}"] for ordinal, name in enumerate(names)}


# Query presence for the finite names supplied by a fixture, without reading definitions.
@cache
def macro_inventory(frontend, standard, header, flags=(), names=()):
	return frozenset(name.encode() for name, value in macro_facts(frontend, standard, names, flags, header).items()
		if value == 1)


# Observe target numeric formats through the same structured-data boundary.
def numeric_facts(frontend, standard="c11"):
	return macro_facts(tuple(frontend), standard,
		("__SIZEOF_INT128__", "__FLT16_MANT_DIG__", "__LDBL_MANT_DIG__", "__SIZEOF_FLOAT128__"), measured=True)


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
	parser = argparse.ArgumentParser()
	parser.add_argument("compiler", type=Path)
	parser.add_argument("manifest", type=Path)
	parser.add_argument("--value", nargs=2, action="append", default=[])
	options = parser.parse_args()
	compiler, manifest = options.compiler.resolve(), options.manifest.resolve()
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
				check_case(installed, clang, runtime, manifest.parent, row, dict(options.value))


if __name__ == "__main__":
	main()
