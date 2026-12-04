#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compile each explicit manifest input serially, then link its exact object."""

import argparse
import json
from pathlib import Path
import subprocess
import sys


# Leave semantic assertions in Wove and retain every actual native invocation.
def main():
	clang, manifest_name, output_name, *tail = sys.argv[1:]
	parser = argparse.ArgumentParser()
	parser.add_argument("--link", action="append", default=[])
	parser.add_argument("--input", action="append", default=[])
	parser.add_argument("--headers")
	options, extra = parser.parse_known_args(tail)
	manifest = json.loads(Path(manifest_name).read_text())
	output = Path(output_name).resolve()
	sources = [output.parent / name for name in manifest["sources"]] + [Path(name).resolve() for name in options.input]
	working_directory = Path.cwd()
	objects_directory = output.parent / "objects"
	objects_directory.mkdir()
	common = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
	objects_by_source = {item["name"]: item["object"] for item in manifest["files"] if item["input"]}
	objects = [objects_directory / objects_by_source[name] for name in manifest["sources"]]
	objects.extend(objects_directory / Path(name).with_suffix(".o").name for name in options.input)
	header_receipts = []
	header_names = [item["name"] for item in manifest["files"] if item["name"].endswith(".h")]
	probes = []
	# Each published interface must stand alone with its declared native context.
	for index, name in enumerate(header_names):
		probe = output.parent / f"{output.name}.header-probe-{index}.c"
		probe.write_text(f'#include "{name}"\n#include "{name}"\n')
		probes.append(probe)
	# Both include orders must compose without repeated value or slot definitions.
	for label, names in [("forward", header_names), ("reverse", list(reversed(header_names)))]:
		probe = output.parent / f"{output.name}.headers-{label}.c"
		probe.write_text("".join(f'#include "{name}"\n' for name in names))
		probes.append(probe)
	# Wove generates assertions about effective native context; Clang evaluates them.
	if options.headers:
		probes.extend(Path(name.decode()) for name in Path(options.headers).read_bytes().split(b"\0") if name)
	for probe in probes:
		command = [clang, "-std=gnu11", "-Wall", "-Wextra", "-Werror",
			"-D_GNU_SOURCE", "-D_DARWIN_C_SOURCE", f"-I{output.parent}", *extra,
			"-x", "c", "-fsyntax-only", str(probe)]
		result = subprocess.run(command, cwd=working_directory, check=False)
		header_receipts.append({"argv": command, "cwd": str(working_directory),
			"returncode": result.returncode})
		(output.parent / f"{output.name}.headers.json").write_text(
			json.dumps(header_receipts, indent=2) + "\n")
		# Native errors retain Clang's original status and diagnostics.
		if result.returncode:
			return result.returncode
	compile_receipts = []
	# Explicit private outputs avoid basename collisions and preserve original-cwd flags.
	for source, object_path in zip(sources, objects):
		command = [clang, "-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror",
		 "-D_GNU_SOURCE", "-D_DARWIN_C_SOURCE", *common,
		 f"-I{output.parent}", *extra, "-c", str(source), "-o", str(object_path)]
		result = subprocess.run(command, cwd=working_directory, check=False)
		compile_receipts.append({"argv": command, "cwd": str(working_directory),
			"returncode": result.returncode})
		(output.parent / f"{output.name}.compile.json").write_text(
			json.dumps(compile_receipts, indent=2) + "\n")
		# Preserve Clang's failure code and diagnostics without inspecting foreign source.
		if result.returncode:
			return result.returncode
	command = [clang, *common, *map(str, objects), *options.link, "-o", str(output)]
	result = subprocess.run(command, cwd=working_directory, check=False)
	(output.parent / f"{output.name}.link.json").write_text(json.dumps({
		"argv": command, "cwd": str(working_directory), "returncode": result.returncode,
	}, indent=2) + "\n")
	return result.returncode


# The native fixture runner owns execution and the Wove result verifier.
if __name__ == "__main__":
	raise SystemExit(main())
