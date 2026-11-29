#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import subprocess
import sys
import time


# Run the real toolchain and alter only the successful observation selected by fixture data.
def main():
	control = json.loads(Path(os.environ["WOVE_CONTEXT_CLANG_CONTROL"]).read_text())
	arguments = sys.argv[1:]
	started = time.perf_counter()
	result = subprocess.run([control["program"], *arguments], capture_output=True)
	if "log" in control:
		record = {"arguments": arguments, "seconds": time.perf_counter() - started, "status": result.returncode}
		with open(control["log"], "a") as stream:
			stream.write(json.dumps(record) + "\n")
	output = result.stdout
	if result.returncode == 0 and all(word in arguments for word in control["query"]) and ("path" not in control or Path(arguments[-1]).name == control["path"]):
		if "stdout" in control:
			text = Path(control["stdout"]).read_text()
			output = ("\n".join(line for line in text.splitlines() if not line.startswith("//")) + "\n").encode()
		if "attribute" in control:
			record = json.loads(output)
			record["inner"].append(control["attribute"])
			output = json.dumps(record).encode()
		if "replace" in control:
			output = output.replace(*(value.encode() for value in control["replace"]))
		if "truncate" in control:
			output = output[:control["truncate"]]
	sys.stdout.buffer.write(output)
	sys.stderr.buffer.write(result.stderr)
	return control.get("status", result.returncode) if all(word in arguments for word in control["query"]) else result.returncode


if __name__ == "__main__":
	raise SystemExit(main())
