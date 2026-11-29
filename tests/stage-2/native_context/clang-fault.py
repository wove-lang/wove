#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import hashlib
import json
import os
from pathlib import Path
import subprocess
import resource
import sys
import time


# Run the real toolchain and alter only the successful observation selected by fixture data.
def main():
	control = json.loads(Path(os.environ["WOVE_CONTEXT_CLANG_CONTROL"]).read_text())
	arguments = sys.argv[1:]
	before = resource.getrusage(resource.RUSAGE_CHILDREN)
	started = time.perf_counter()
	result = subprocess.run([control["program"], *arguments], capture_output=True)
	if "log" in control:
		after = resource.getrusage(resource.RUSAGE_CHILDREN)
		record = {"arguments": arguments, "seconds": time.perf_counter() - started, "status": result.returncode,
			"cpu_seconds": after.ru_utime + after.ru_stime - before.ru_utime - before.ru_stime,
			"stdout_bytes": len(result.stdout), "stdout_sha256": hashlib.sha256(result.stdout).hexdigest(), "stderr_bytes": len(result.stderr), "maxrss": after.ru_maxrss}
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
		if "dependency_truncate" in control:
			position = max(index for index, value in enumerate(arguments) if value == "-dependency-dot") + 2
			graph = Path(arguments[position])
			graph.write_bytes(graph.read_bytes()[:control["dependency_truncate"]])
		if "append_input" in control:
			change = control["append_input"]
			target = Path(change["target"])
			target.write_bytes(target.read_bytes() + Path(change["source"]).read_bytes())
	sys.stdout.buffer.write(output)
	sys.stderr.buffer.write(result.stderr)
	return control.get("status", result.returncode) if all(word in arguments for word in control["query"]) else result.returncode


if __name__ == "__main__":
	raise SystemExit(main())
