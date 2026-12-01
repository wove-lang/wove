#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time


# Publish a whole short event through one append so concurrent object jobs cannot interleave JSON.
def record(control, value):
	fd = os.open(control["log"], os.O_APPEND | os.O_CREAT | os.O_WRONLY, 0o600)
	try:
		os.write(fd, (json.dumps(value) + "\n").encode())
	finally:
		os.close(fd)


# Wait for an explicitly named peer to prove that the bounded runner launched both jobs.
def await_file(path):
	deadline = time.monotonic() + 15
	while not path.exists():
		if time.monotonic() >= deadline:
			raise TimeoutError(path)
		time.sleep(0.005)


# Apply only manifest-described regular-file changes around the real selected tool invocation.
def operations(items, stage):
	for item in items:
		path = Path(item["path"].format(stage=stage))
		if "copy" in item:
			path.write_bytes(Path(item["copy"].format(stage=stage)).read_bytes())
		if "append" in item:
			path.write_bytes(path.read_bytes() + Path(item["append"]).read_bytes())
		if "truncate" in item:
			path.write_bytes(path.read_bytes()[:item["truncate"]])
		if item.get("touch"):
			path.touch()
		if item.get("unlink"):
			path.unlink()
		if "wait" in item:
			await_file(Path(item["wait"]))
		if item.get("replace_identity"):
			other = path.with_name(path.name + ".replacement")
			other.write_bytes(path.read_bytes())
			other.replace(path)


# Select an exact physical compile/link or observation, without confusing certificate probes with jobs.
def matching(action, arguments, output, source):
	return (all(word in arguments for word in action.get("query", []))
		and ("output" not in action or action["output"] == output)
		and ("input" not in action or action["input"] == source))


# Observe live compile inputs and forward the real native tool; fault policy remains fixture data.
def main():
	control = json.loads(Path(os.environ["WOVE_PRODUCTION_CONTROL"]).read_text())
	arguments = sys.argv[1:]
	output = Path(arguments[arguments.index("-o") + 1]) if "-o" in arguments else None
	sources = [Path(word) for word in arguments if word.endswith(".c")]
	source = sources[-1] if sources else None
	stage = output.parent if output else source.parent if source else Path.cwd()
	actions = [action for action in control.get("actions", [])
		if matching(action, arguments, output.name if output else None, source.name if source else None)]
	actual = output is not None and "-###" not in arguments
	event = {"arguments": arguments, "output": output.name if output else None, "pid": os.getpid()}
	# Retain the actual complete input for a one-unit compile through the same serial evidence slot.
	if actual and output.name == "program" and source is not None and source.name == "main.c" and "-c" not in arguments:
		Path(control["serial"]).write_bytes(source.read_bytes())
	if actual and (stage / "context-serial.c").exists():
		for name in ("main.c", "context-serial.c"):
			event[name] = hashlib.sha256((stage / name).read_bytes()).hexdigest()
		if output.name == "object-0.o":
			Path(control["serial"]).write_bytes((stage / "context-serial.c").read_bytes())
			# Optional parity evidence copies only manifest-selected inputs before any real frontend reads them.
			for name, destination in control.get("snapshots", {}).items():
				path = stage / name
				# A bounded body list can contain unused ordinals on a host with fewer available cores.
				if path.is_file():
					Path(destination).write_bytes(path.read_bytes())
	record(control, {**event, "event": "start"})
	for action in actions:
		operations(action.get("before", []), stage)
	status = next((action["status"] for action in actions if "status" in action), None)
	if status is None:
		status = subprocess.run([control["program"], *arguments]).returncode
	for action in actions:
		operations(action.get("after", []), stage)
	record(control, {**event, "event": "end", "status": status})
	return status


if __name__ == "__main__":
	raise SystemExit(main())
