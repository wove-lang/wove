#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys


# Forward the real tool and apply external post-command filesystem controls inside the private project.
def main():
	root = Path(os.environ["WOVE_NATIVE_PROJECT"]).resolve()
	rules_path = Path(os.environ["WOVE_NATIVE_RULES"])
	rules = json.loads("\n".join(line for line in rules_path.read_text().splitlines() if not line.startswith("//")))
	# Select an actual baseline input from the manifest already validated by the snapshot observer.
	name = json.loads((root / rules["manifest"]).read_text())["sources"][0]
	assert name not in ("", ".", "..") and Path(name).name == name
	arguments = sys.argv[1:]
	result = subprocess.run([os.environ["WOVE_NATIVE_REAL_TOOL"], *arguments])
	created = []
	# The target query names the compiler-owned stage through its explicit quote-include directory.
	for index, word in enumerate(arguments[:-1]):
		# Only the explicit stage include operand can select this controlled private output.
		if word != "-I":
			continue
		path = Path(arguments[index + 1])
		# An occupied canonical directory blocks publication before any native compilation can start.
		if (path.is_dir() and path.name == "modules"
			and path.parent.match(rules["parent"]) and path.resolve().parent.parent == root):
			output = path / name
			output.mkdir()
			(output / rules["marker"]).write_bytes(rules["bytes"].encode())
			created.append(str(output))
	# Record the complete real argv, native status and the one controlled conflict directory.
	with (root / rules["log"]).open("a") as output:
		output.write(json.dumps({"arguments": arguments, "status": result.returncode, "created": created}) + "\n")
	return result.returncode


if __name__ == "__main__":
	raise SystemExit(main())
