# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check native run-phase attribution and isolation using declared host programs."""

import importlib.util
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory


# Load the production phase runner independently of this control script's filename.
def main():
	fixtures = Path(__file__).resolve().parent
	spec = importlib.util.spec_from_file_location("native_phase_runner", fixtures.parent / "check.py")
	runner = importlib.util.module_from_spec(spec)
	spec.loader.exec_module(runner)
	original = runner.check_phase
	observations = []

	# Preserve every original stream/status assertion while recording actual process output.
	def observed(label, phase, result, *args, **kwargs):
		observations.append((label, phase, result.stdout))
		return original(label, phase, result, *args, **kwargs)

	runner.check_phase = observed
	# Each control supplies its program arguments, expectations, and expected failing identity.
	for label, encoded in runner.manifest_rows(fixtures / "controls.tsv"):
		control = json.loads(encoded)
		observations.clear()
		with TemporaryDirectory(prefix="native-phase-control-") as directory:
			for expected in control["runs"]:
				try:
					runner.run_program(Path(directory), sys.executable, label, fixtures, expected)
				except AssertionError as error:
					assert list(error.args[0][:2]) == control["failure"], (label, error)
				else:
					assert "failure" not in control, label
		assert len(observations) == len(control["runs"]), label
		# PID-emitting controls prove repeated checks do not reuse a process.
		if control.get("distinct_stdout"):
			assert len({value[2] for value in observations}) == len(observations), label
		print(label)


if __name__ == "__main__":
	main()
