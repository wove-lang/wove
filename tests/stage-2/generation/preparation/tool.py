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
	arguments = sys.argv[1:]
	result = subprocess.run([os.environ["WOVE_NATIVE_REAL_TOOL"], *arguments])
	created = []
	# Rules select actual regular input paths; the controlled side output never replaces an admitted input.
	for word in arguments:
		path = Path(word)
		if (path.suffix == rules["suffix"] and path.is_file() and path.parent.match(rules["parent"])
			and path.resolve().is_relative_to(root)):
			output = path.parent / rules["output"]
			output.write_bytes(rules["bytes"].encode())
			created.append(str(output))
	with (root / rules["log"]).open("a") as output:
		output.write(json.dumps({"arguments": arguments, "status": result.returncode, "created": created}) + "\n")
	return result.returncode


if __name__ == "__main__":
	raise SystemExit(main())
