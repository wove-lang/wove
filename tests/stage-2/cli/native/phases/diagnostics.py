# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Protect focused JSON contracts, exact defaults and staged byte-anchor validation."""

from copy import deepcopy
import importlib.util
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from unittest.mock import patch


# Require the production runner to reject an observed output or malformed manifest.
def rejects(label, action, errors=(AssertionError,)):
	try:
		action()
	except errors:
		print(label)
	else:
		raise AssertionError(f"{label}: unexpectedly accepted")


# Exercise the real phase comparison without launching a compiler or interpreting source.
def main():
	fixtures = Path(__file__).resolve().parent
	spec = importlib.util.spec_from_file_location("native_diagnostic_runner", fixtures.parent / "check.py")
	runner = importlib.util.module_from_spec(spec)
	spec.loader.exec_module(runner)
	control = runner.read_recipe(fixtures / "diagnostics.jsonc")
	with TemporaryDirectory(prefix="native-diagnostic-control-") as directory:
		root = Path(directory)
		source = root / "input.data"
		source.write_bytes(bytes.fromhex(control["source_hex"]))
		focused = runner.diagnostic_expectation(json.dumps(control["focused"]), root, "compiler", {})
		exact = runner.diagnostic_expectation(json.dumps(control["exact"]), root, "compiler", {})
		packet = deepcopy(exact)
		packet.update(control["explanation"])
		packet["related"] = [{"location": deepcopy(exact["location"])}]

		# Every comparison retains the normal status, stdout and NDJSON framing checks.
		def compare(records, diagnostic=focused, status=1, stdout=b"", raw=None, expected=None):
			stderr = raw if raw is not None else b"".join(json.dumps(record).encode() + b"\n" for record in records)
			result = subprocess.CompletedProcess([], status, stdout, stderr)
			runner.check_phase("diagnostic-control", "compile", result, expected or {"exit": 1}, root, diagnostic)

		compare([packet])
		print("focused-explanation-allowed")
		compare([exact], exact)
		print("exact-default-accepted")
		rejects("exact-default-rejects-added-explanation", lambda: compare([packet], exact))
		# Independent mutations protect each stable part of the authored feature contract.
		for label, path, value in control["mutations"]:
			changed = deepcopy(packet)
			parent = changed
			# The external mutation paths select ordinary JSON objects only.
			for key in path[:-1]:
				parent = parent[key]
			parent[path[-1]] = value
			rejects(label, lambda: compare([changed]))
		rejects("extra-record", lambda: compare([packet, packet]))
		rejects("success", lambda: compare([packet], status=0))
		rejects("unexpected-stdout", lambda: compare([packet], stdout=b"unexpected\n"))
		encoded = json.dumps(packet).encode()
		# Compact JSON records need an LF each; neither blank lines nor multiline packets qualify.
		for label, raw in [("missing-lf", encoded), ("blank-line", encoded + b"\n\n"),
			("multiline-record", json.dumps(packet, indent=2).encode() + b"\n"), ("invalid-json", b"not json\n")]:
			rejects(label, lambda: compare([], raw=raw), (AssertionError, ValueError))
		# An explicit byte snapshot remains additional evidence even in focused mode.
		rejects("focused-keeps-byte-snapshot", lambda: compare([packet], expected={"exit": 1, "stderr": "different\n"}))
		wrong_primary = deepcopy(packet)
		wrong_primary["location"]["start"] += 1
		trap = json.dumps(wrong_primary, separators=(",", ":")).encode() + b"\n"
		runner.check_stream("trap", "compile", "stderr", trap, control["regex_trap"], root)
		rejects("related-span-cannot-mask-wrong-primary", lambda: compare([], raw=trap))
		# Expectations own their staged offsets even when the invocation subsequently changes a file.
		source.write_bytes(b"changed after preparation")
		compare([packet])
		print("staged-offsets-retained")
		# Ambiguous, absent and empty anchors must fail before invoking any command.
		for label, data in [("ambiguous-anchor", b"target target"), ("missing-anchor", b"absent")]:
			source.write_bytes(data)
			rejects(label, lambda: runner.diagnostic_expectation(json.dumps(control["focused"]), root, "compiler", {}), (ValueError,))
		empty = deepcopy(control["focused"])
		empty["checks"][2]["equals"]["start"]["offset"]["needle"] = ""
		rejects("empty-anchor", lambda: runner.diagnostic_expectation(json.dumps(empty), root, "compiler", {}), (ValueError,))
		# Invalid envelopes cannot silently become an empty assertion contract.
		for invalid in [{"count": 0, "checks": [{}]}, {"count": True, "checks": [{}]}, {"count": 1, "checks": []}]:
			rejects("invalid-focused-envelope", lambda: runner.diagnostic_expectation(json.dumps(invalid), root, "compiler", {}), (ValueError,))
		# The actual case orchestration validates anchors before subprocess launch and preserves inputs.
		row = ["staged-case", json.dumps({"input.data": {"hex": control["source_hex"]}}), "[]", "1", "out", "-", "-",
			json.dumps(control["focused"]), "{}", "[]", "null", "preserve", "{}"]
		result = subprocess.CompletedProcess([], 1, b"", json.dumps(packet).encode() + b"\n")
		with patch.object(runner.subprocess, "run", return_value=result) as launch:
			runner.check_case(root / "compiler", [], None, fixtures, row)
			assert launch.call_count == 1
		print("focused-case-preserves-inputs")
		row[1] = json.dumps({"input.data": {"hex": b"target target".hex()}})
		with patch.object(runner.subprocess, "run") as launch:
			rejects("case-anchor-before-launch", lambda: runner.check_case(root / "compiler", [], None, fixtures, row), (ValueError,))
			launch.assert_not_called()
		# Input preservation remains independently enforced after a matching rejection.
		row[1] = json.dumps({"input.data": {"hex": control["source_hex"]}})

		# This mock changes only the fixture-owned input to prove the unchanged preservation guard runs.
		def overwrite(*args, **kwargs):
			(Path(kwargs["cwd"]) / "input.data").write_bytes(b"damaged")
			return result

		with patch.object(runner.subprocess, "run", side_effect=overwrite):
			rejects("focused-case-detects-input-mutation", lambda: runner.check_case(root / "compiler", [], None, fixtures, row))


if __name__ == "__main__":
	main()
