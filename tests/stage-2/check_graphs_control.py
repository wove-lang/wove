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


# Exercise frame validation and failure propagation through the existing consumer.
def main():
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
