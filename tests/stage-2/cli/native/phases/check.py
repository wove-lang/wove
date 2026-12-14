# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check native run-phase attribution and isolation using declared host programs."""

from contextlib import redirect_stderr, redirect_stdout
import importlib.util
from io import StringIO
import json
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch


# Prove inventory-backed call groups reject missing, extra and mismatched native work.
def check_generation_calls(runner, fixtures):
	from copy import deepcopy
	with TemporaryDirectory(prefix="native-phase-inventory-") as directory:
		root = Path(directory).resolve()
		stage = root / "build/.wovec-bin.control"
		modules = stage / "modules"
		modules.mkdir(parents=True)
		# Opaque artifact names deliberately differ from the former numbered-unit spelling.
		files = [{"name": name, "input": True, "object": name[:-2] + ".o", "module": None, "support": 0}
			for name in ("body.with-dot.c", "runtime.c")]
		for row in files:
			(modules / row["name"]).write_bytes(b"")
			(modules / row["object"]).write_bytes(b"")
		manifest = modules / "modules.json"
		manifest.write_text(json.dumps({"version": 2, "files": files, "sources": [row["name"] for row in files]}))
		base = ["-D_GNU_SOURCE", "-D_DARWIN_C_SOURCE", "-I", str(modules), "-O1"]
		dot = ["-Xclang", "-dependency-dot", "-Xclang", "-"]
		compiles = [[*base, "-Qunused-arguments", "-c", "-x", "c", str(modules / row["name"]),
			"-o", str(modules / row["object"]), *dot] for row in files]
		objects = [str(modules / row["object"]) for row in files]
		link = [*base, "-MJ", "/dev/null", "-Qunused-arguments", "-x", "none", *objects,
			*(["-lm"] if sys.platform == "linux" else []), "-o", str(stage / "program"), *dot]
		calls = [*compiles, link]
		# Both phase manifests require complete pairs and ordered linking without fixed cardinality.
		for reference in ({"file": "phases/calls.jsonc", "case": "archive-console-stdin-and-argv"},
			{"file": "bin/module-calls.jsonc", "case": "numbered"}):
			options = {"arguments": reference}
			log = root / "clang.jsonl"
			# Compile order may race; object order remains the manifest order.
			for valid in (calls, [compiles[1], compiles[0], link]):
				log.write_text("\n".join(json.dumps(call) for call in valid))
				runner.check_tool_calls(root, options, fixtures, manifest.relative_to(root).as_posix())
			mutations = {"missing-compile": [compiles[0], link], "extra-compile": [*compiles, compiles[0], link],
				"duplicate-compile": [compiles[0], compiles[0], link], "missing-link": compiles,
				"extra-link": [*calls, link]}
			# Keep each altered argv independent so a different defect cannot mask its intended rejection.
			for label, word, replacement in (("wrong-source", files[0]["name"], "bodyXwith-dot.c"),
				("wrong-object", files[0]["object"], files[1]["object"]),
				("wrong-flags", "-O1", "-O3"), ("wrong-dependency-option", "-dependency-dot", "-other")):
				changed = deepcopy(calls)
				changed[0] = [argument.replace(word, replacement) for argument in changed[0]]
				mutations[label] = changed
			changed = deepcopy(calls)
			first = changed[-1].index(objects[0])
			changed[-1][first:first + 2] = list(reversed(objects))
			mutations["reordered-link-objects"] = changed
			for label, changed in mutations.items():
				log.write_text("\n".join(json.dumps(call) for call in changed))
				try:
					runner.check_tool_calls(root, options, fixtures, manifest.relative_to(root).as_posix())
				except AssertionError:
					pass
				else:
					raise AssertionError((reference, label))
		print("published-generation-call-inventory")


# Load the production phase runner independently of this control script's filename.
def main():
	fixtures = Path(__file__).resolve().parent
	spec = importlib.util.spec_from_file_location("native_phase_runner", fixtures.parent / "check.py")
	runner = importlib.util.module_from_spec(spec)
	spec.loader.exec_module(runner)
	check_generation_calls(runner, fixtures.parent)
	original = runner.check_phase
	observations = []

	# Preserve every original stream/status assertion while recording actual process output.
	def observed(label, phase, result, *args, **kwargs):
		observations.append((label, phase, result.stdout))
		with redirect_stdout(StringIO()) as stdout, redirect_stderr(StringIO()) as stderr:
			try:
				return original(label, phase, result, *args, **kwargs)
			finally:
				assert not stdout.getvalue() and not stderr.getvalue(), (label, phase, "unexpected phase logging")

	runner.check_phase = observed
	# Each control supplies its program arguments, expectations, and expected failing identity.
	for label, encoded in runner.manifest_rows(fixtures / "controls.tsv"):
		control = json.loads(encoded)
		observations.clear()
		with TemporaryDirectory(prefix="native-phase-control-") as directory, \
			patch.dict(os.environ, control.get("environment", {})):
			root = Path(directory).resolve()
			inherited = dict(os.environ)
			# Shared compile transport preserves wrapper values and its unmodified base.
			if "compile" in control:
				actual = runner.phase_environment(root, control["compile"], inherited)
				assert all(actual.get(key) == value for key, value in control["compile_environment"].items()), label
				assert inherited == dict(os.environ), label
			for expected in control["runs"]:
				try:
					runner.run_program(root, sys.executable, label, fixtures, expected)
				except AssertionError as error:
					assert list(error.args[0][:2]) == control["failure"], (label, error)
					# An early stdout mismatch must still expose the real exit status and arbitrary stderr bytes.
					if "failure_output" in control:
						expected_output = control["failure_output"]
						assert error.args[0][2] == {
							"returncode": expected_output["returncode"],
							"stdout": runner.phase_bytes(expected_output["stdout"], fixtures),
							"stderr": runner.phase_bytes(expected_output["stderr"], fixtures),
						}, error
						assert error.__cause__.args[0][2] == "stdout", error
				else:
					assert "failure" not in control, label
				# No run may mutate its parent or supply settings to a later sibling.
				assert dict(os.environ) == inherited, label
		assert len(observations) == len(control["runs"]), label
		# PID-emitting controls prove repeated checks do not reuse a process.
		if control.get("distinct_stdout"):
			assert len({value[2] for value in observations}) == len(observations), label
		print(label)


if __name__ == "__main__":
	main()
