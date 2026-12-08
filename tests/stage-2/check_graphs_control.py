# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import platform
import io
import os
import subprocess
import sys
from pathlib import Path
from contextlib import redirect_stderr
from tempfile import TemporaryDirectory
from unittest.mock import patch

import check_graphs


# Select only the native consumer; the opaque emission frame remains unconditional.
def write_manifest(path, architecture):
	path.write_text(
		"case\thost selection\t0\t128\t--emit-graph\t128\n"
		"expect-emitted\t0\t0\t7\n"
		f"native-compile-on\t{sys.platform}\t{architecture}\t-fsyntax-only\n"
	)


# Bound a production location while preserving the complete runtime diagnostic identity.
def check_trap_span():
	diagnostic = {"file": 1, "declaration": "append_bytes", "message": "integer conversion out of range", "bounds": (100, 200)}
	stderr = b"file 1 bytes [120,160): runtime error: integer conversion out of range\n"
	result = subprocess.CompletedProcess([], 1, b"", stderr)
	check_graphs.check_native_result("valid production trap", result, 1, b"", diagnostic)
	# Literal fixture diagnostics still compare every byte, including exact coordinates.
	check_graphs.check_native_result("valid fixture trap", result, 1, b"", stderr)
	invalid = [
		(0, b"", stderr), (1, b"continued", stderr),
		(1, b"", stderr.replace(b"file 1", b"file 0")),
		(1, b"", stderr.replace(b"[120,160)", b"[99,160)")),
		(1, b"", stderr.replace(b"[120,160)", b"[120,201)")),
		(1, b"", stderr.replace(b"[120,160)", b"[120,120)")),
		(1, b"", stderr.replace(b"[120,160)", b"[160,120)")),
		(1, b"", stderr.replace(b"integer conversion out of range", b"array index out of bounds")),
		(1, b"", stderr[:-1]), (1, b"", stderr + b"continued\n"),
	]
	for status, stdout, output in invalid:
		try:
			check_graphs.check_native_result("invalid production trap",
				subprocess.CompletedProcess([], status, stdout, output), 1, b"", diagnostic)
		except AssertionError:
			pass
		else:
			raise AssertionError("invalid production trap accepted")
	try:
		check_graphs.check_native_result("changed fixture span", result, 1, b"", stderr.replace(b"160", b"161"))
	except AssertionError:
		pass
	else:
		raise AssertionError("literal fixture span weakened")


# Verify feature primaries through the production matcher while dedicated evidence remains exact.
def check_primary_errors():
	key = "WOVE_TEST_DIAGNOSTIC_CONTEXT"
	primary = "error 34 0 10 17 2 3"
	header = "case\tprimary rejection\t0\t128\t--emit-graph\t128\n"
	with TemporaryDirectory() as temporary:
		manifest = Path(temporary) / "case.tsv"

		def write_case(records, selection=None, prefix=False):
			kind = "expect-prefix" if prefix else "expect"
			manifest.write_text(header + 'environment\t{"' + key + '":'
				+ ("null" if selection is None else '"' + selection + '"') + '}\n'
				+ "".join(kind + "\t" + row + "\n" for row in records))

		def compare(output, status=1, stderr="", accepted=False):
			result = subprocess.CompletedProcess([], status, output, stderr)
			log = io.StringIO()
			with patch.object(check_graphs, "run_graph", return_value=result), redirect_stderr(log):
				actual = check_graphs.check_manifest("probe", manifest)
			assert actual == (0 if accepted else 1), (output, status, stderr, log.getvalue())

		write_case([primary])
		compare(primary + "\n", accepted=True)
		# Every primary coordinate and the namespace/code are independent rejection contracts.
		for index in range(7):
			fields = primary.split()
			fields[index] = "warning" if index == 0 else str(int(fields[index]) + 1)
			compare(" ".join(fields) + "\n")
		# An unrelated note repeating the correct coordinates cannot mask a wrong primary.
		compare(primary.replace("10 17", "11 17") + "\nnote 34 0 10 17 2 3\n")
		for output in [primary, primary + "\r\n", primary + "\n\n",
			primary + "\n" + primary + "\n", primary + "\ncontext 87\n", "\n" + primary + "\n"]:
			compare(output)
		compare(primary + "\n", status=0)
		compare(primary + "\n", stderr="unexpected\n")

		# Invalid focused contracts fail before any probe launch rather than selecting prefix semantics.
		for records, prefix in [([primary], True), ([primary, "context 0"], False),
			(["error 34 0 10 17 2"], False)]:
			write_case(records, prefix=prefix)
			with patch.object(check_graphs, "run_graph") as launch:
				try:
					check_graphs.check_manifest("probe", manifest)
				except ValueError:
					pass
				else:
					raise AssertionError("invalid primary contract accepted")
				launch.assert_not_called()

		# Presence-based diagnostic selection, exact evidence and reason-specific facts keep their old contracts.
		packets = [
			[primary, "context 87", "binding -1 -1 -1", "evidence 0 2 8"],
			[primary, "context 7", "binding -1 -1 -1", "evidence -1 -1 -1", "arguments 2 1"],
			[primary, "context 28", "binding -1 -1 -1", "evidence -1 -1 -1", "integer_type 4"],
			[primary, "context 29", "binding -1 -1 -1", "evidence -1 -1 -1", "integer_type 4"],
			[primary, "context 72", "binding -1 -1 -1", "evidence -1 -1 -1", "function_sections 1 0"],
			[primary, "context 73", "binding -1 -1 -1", "evidence -1 -1 -1", "function_sections 0 1"],
		]
		for records in packets:
			write_case(records, selection="1")
			compare("\n".join(records) + "\n", accepted=True)
			compare("\n".join(records[:-1]) + "\n")
			changed = records.copy()
			changed[-1] += "0"
			compare("\n".join(changed) + "\n")
			changed = records.copy()
			changed[1] = "context 0"
			compare("\n".join(changed) + "\n")
		for selection in ("", "0"):
			write_case(packets[0], selection=selection)
			compare("\n".join(packets[0]) + "\n", accepted=True)
			compare(primary + "\n")

		# Use the actual environment transport and raw byte decode to expose inherited selection and CRLF.
		write_case([primary])
		wire = subprocess.CompletedProcess([], 1, (primary + "\n").encode(), b"")
		with patch.dict(os.environ, {key: "inherited"}), \
			patch.object(check_graphs.subprocess, "run", return_value=wire) as launch:
			assert check_graphs.check_manifest("probe", manifest) == 0
			assert launch.call_count == 1 and key not in launch.call_args.kwargs["env"]
			assert "text" not in launch.call_args.kwargs
			wire.stdout = (primary + "\r\n").encode()
			wire.stderr = b""
			with redirect_stderr(io.StringIO()):
				assert check_graphs.check_manifest("probe", manifest) == 1
		print("strict primary errors and retained exact diagnostic controls passed")


# Exercise frame validation and failure propagation through the existing consumer.
def main():
	check_trap_span()
	check_primary_errors()
	# Isolate only graph transport and the native endpoint, retaining the actual runner.
	with TemporaryDirectory() as temporary:
		manifest = Path(temporary) / "case.tsv"
		write_manifest(manifest, "unmatched-architecture")
		frame = subprocess.CompletedProcess([], 0, "ok 1 0 0 7\nx", "")
		failure = subprocess.CalledProcessError(1, ["clang"])
		# An unmatched architecture consumes its frame without invoking native compilation.
		with patch.object(check_graphs, "run_graph", return_value=frame) as transported, \
			patch.object(check_graphs, "check_native", side_effect=failure) as compiled:
			assert check_graphs.check_manifest("probe", manifest) == 0
			assert transported.call_count == 1 and compiled.call_count == 0
			frame.stdout = "ok 2 0 0 7\nx"
			# Even an unmatched host must reject an incomplete emission frame.
			try:
				check_graphs.check_manifest("probe", manifest)
			except AssertionError:
				pass
			else:
				raise AssertionError("unmatched host bypassed emission-frame validation")
			assert compiled.call_count == 0
			frame.stdout = "ok 1 0 0 7\nx"
			write_manifest(manifest, platform.machine())
			# A matching host propagates its native compiler failure to the caller.
			try:
				check_graphs.check_manifest("probe", manifest)
			except subprocess.CalledProcessError as error:
				assert error is failure
			else:
				raise AssertionError("matching host swallowed native compiler failure")
			assert compiled.call_count == 1
	return 0


# Keep the focused consumer controls runnable from the ordinary language target.
if __name__ == "__main__":
	sys.exit(main())
