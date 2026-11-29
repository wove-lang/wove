# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run command manifests against the native supplied-graph emitter."""

import importlib.util
import json
import os
from pathlib import Path
import sys


# Reuse the seed's command-only fixture machinery with a native emitter argv prefix.
def main(probe, emitter, runtime, manifest):
	path = Path(__file__).resolve().parents[2] / "stage-1/environment/check.py"
	spec = importlib.util.spec_from_file_location("command_fixture", path)
	commands = importlib.util.module_from_spec(spec)
	spec.loader.exec_module(commands)
	settings = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
	tools = {"{seed}": [sys.executable, str(emitter), str(probe)],
		"{clang}": [os.environ.get("WOVE_TEST_CLANG", "clang")]}
	os.environ["WOVE_TEST_PROBE"] = str(probe)
	# Source behavior, environment changes and expected results belong to manifest-owned fixtures.
	for case in settings["cases"]:
		commands.check_case(case, settings, manifest.parent, tools, runtime)
		print(case["name"], flush=True)


# Run the manifest only when invoked as a command.
if __name__ == "__main__":
	main(*(Path(value).resolve() for value in sys.argv[1:]))
