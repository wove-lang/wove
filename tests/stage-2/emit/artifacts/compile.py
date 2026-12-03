#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compile an opaque generated source manifest once, then link its exact objects."""

import argparse
import json
from pathlib import Path
import subprocess
import sys


# Leave semantic assertions in Wove and retain the actual two native invocations.
def main():
	clang, manifest_name, runtime_name, output_name, *tail = sys.argv[1:]
	parser = argparse.ArgumentParser()
	parser.add_argument("--link", action="append", default=[])
	parser.add_argument("--input", action="append", default=[])
	options, extra = parser.parse_known_args(tail)
	manifest = json.loads(Path(manifest_name).read_text())
	runtime = Path(runtime_name).resolve()
	output = Path(output_name).resolve()
	sources = [Path(name) for name in [*manifest, *options.input]]
	common = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
	commands = [
		[clang, "-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror",
		 "-D_GNU_SOURCE", "-D_DARWIN_C_SOURCE", *common,
		 f"-I{runtime.parent}", *extra, "-c", *map(str, sources), str(runtime)],
		[clang, *common,
		 *[str(output.parent / source.with_suffix(".o").name) for source in sources],
		 str(output.parent / "wove_runtime.o"), *options.link, "-o", str(output)],
	]
	# One compile invocation receives every explicit input; linking is a separate command.
	for phase, command in zip(("compile", "link"), commands):
		result = subprocess.run(command, cwd=output.parent, check=False)
		(output.parent / f"{output.name}.{phase}.json").write_text(json.dumps({
			"argv": command, "cwd": str(output.parent), "returncode": result.returncode,
		}, indent=2) + "\n")
		# Preserve Clang's failure code and diagnostics without inspecting foreign source.
		if result.returncode:
			return result.returncode
	return 0


# The native fixture runner owns execution and the Wove result verifier.
if __name__ == "__main__":
	raise SystemExit(main())
