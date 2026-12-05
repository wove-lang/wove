# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import platform
import subprocess
import sys
from pathlib import Path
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


# Exercise frame validation and failure propagation through the existing consumer.
def main():
	check_trap_span()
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
