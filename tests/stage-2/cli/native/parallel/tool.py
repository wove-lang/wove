#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time


# Recognize consumer validation from its action, language and staged generated-header input.
def public_header_action(arguments):
	ast = "-ast-dump=json" in arguments
	query = "-###" in arguments
	if not (ast or query) or "-x" not in arguments:
		return None
	languages = [arguments[i + 1] for i, value in enumerate(arguments[:-1]) if value == "-x"]
	source = Path(arguments[-1])
	header = source.with_name("library.h")
	if not source.is_file() or not header.is_file():
		return None
	if languages[-1] == "c++":
		return "cpp-normalize" if query else "cpp-ast"
	if languages[-1] == "c" and ast and "-ast-dump-filter" in arguments and "-fsyntax-only" in arguments:
		return "c-ast"
	return None


# Keep the consumer observations visible without applying numbered-preflight fault injections to them.
def run_public_header(action, clang, arguments):
	log = Path(os.environ["WOVE_PARALLEL_LOG"]).with_name("public-header.jsonl")
	with log.open("a") as output:
		output.write(json.dumps({"action": action, "arguments": arguments}) + "\n")
	if action == "cpp-normalize":
		from frontend_probe import record_frontend
		return record_frontend(arguments, clang, Path(__file__), Path(__file__).resolve().parent)
	if action == "cpp-ast":
		from frontend_probe import run_frontend
		run_frontend(arguments, Path(__file__).resolve().parent)
	os.execvp(clang[0], [*clang, *arguments])


# Wait for a peer's marker, with a bounded failure for accidental serial scheduling.
def await_marker(path):
	deadline = time.monotonic() + 8
	while not path.exists():
		if time.monotonic() >= deadline:
			raise TimeoutError(path)
		time.sleep(0.005)


# Record original argv and apply an optional fixture action around the real Clang call.
def main(arguments):
	fd = os.open(os.environ["WOVE_PARALLEL_LOG"], os.O_APPEND | os.O_CREAT | os.O_WRONLY, 0o600)
	try:
		plan = None
		manifest_path = None
		checked = False
		query = "-###" in arguments or "-fsyntax-only" in arguments
		native = not query and ("-c" in arguments or "-o" in arguments)
		# Native input and object identities come from the compiler's declared manifest, never C text.
		if native:
			output_index = max(i for i, word in enumerate(arguments) if word == "-o")
			output_path = Path(arguments[output_index + 1])
			# The explicit compile input and link output identify the prepared inventory independently of cwd.
			manifest = (Path(arguments[output_index - 1]).parent / "modules.json" if "-c" in arguments
				else output_path.parent / "modules" / "modules.json")
			manifest_path = str(manifest)
			plan = json.loads(manifest.read_text())
			# All declared objects must exist before a successful build or ephemeral test can link.
			if "-c" not in arguments:
				from artifacts import module_inventory
				module_inventory(manifest, allow_private_extras=True)
				checked = True
		os.write(fd, (json.dumps({"argv": arguments, "cwd": str(Path.cwd()),
			"manifest": plan, "manifest_path": manifest_path, "inventory_complete": checked}) + "\n").encode())
	finally:
		os.close(fd)
	# Restore normal toolchain lookup inside the fixture process, after Wove launched it.
	if "WOVE_FIXTURE_TOOL_PATH" in os.environ:
		os.environ["PATH"] = os.environ.pop("WOVE_FIXTURE_TOOL_PATH")
	clang = json.loads(os.environ["WOVE_PARALLEL_CLANG"])
	actions = json.loads(os.environ["WOVE_PARALLEL_ACTIONS"])
	clang += actions.get("tool_arguments", [])
	if public := public_header_action(arguments):
		return run_public_header(public, clang, arguments)
	if "-###" in arguments or "-o" not in arguments:
		os.execvp(clang[0], [*clang, *arguments])
	output = Path(arguments[arguments.index("-o") + 1])
	action = actions.get(output.name, {})
	for marker in action.get("start", []):
		Path(marker).touch()
	for marker in action.get("wait", []):
		await_marker(Path(marker))
	time.sleep(action.get("delay", 0))
	# Extra outputs model a compiler's private nested artifacts and symlinks.
	for filename, contents in action.get("files", {}).items():
		path = output.parent / filename
		path.parent.mkdir(parents=True, exist_ok=True)
		path.write_text(contents, encoding="utf-8")
	for filename, target in action.get("symlinks", {}).items():
		path = output.parent / filename
		path.parent.mkdir(parents=True, exist_ok=True)
		path.symlink_to(target)
	if "output" in action:
		output.write_text(action["output"], encoding="utf-8")
	sys.stdout.write(action.get("stdout", ""))
	sys.stdout.flush()
	sys.stderr.write(action.get("stderr", ""))
	sys.stderr.flush()
	status = action["exit"] if "exit" in action else subprocess.run([*clang, *arguments]).returncode
	for marker in action.get("finish", []):
		Path(marker).touch()
	return status if status >= 0 else 128 - status


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
