# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Keep every native observation and verify the exact prepared combined transport.
def check_case(helper, tool, root, capability, budget, status=0, length=17, missing=False, bad_trace=False, wait_library=None):
	root.mkdir()
	receipt = root / "arguments.bin"
	binary = root / "side output"
	trace = root if bad_trace else root / "stdout.trace"
	jobs = root / "clang.jobs"
	source = root / "main.c"
	source.write_text("/* original context */\n")
	configured = "configured clang argv0 with spaces"
	arguments = [str(receipt), str(binary), str(status), str(length), "--literal", "", "with spaces", "@response untouched"]
	program = root / "missing executable" if missing else tool
	environment = os.environ.copy()
	environment.update(WOVE_EXECUTION_CONTROL="inherited value with spaces", CC_PRINT_OPTIONS="previous value",
		CC_PRINT_OPTIONS_FILE=str(root / "inherited-wrong.jobs"))
	# Interposition is scoped to this helper invocation and records a real child before failing collection.
	if wait_library:
		environment["DYLD_INSERT_LIBRARIES" if sys.platform == "darwin" else "LD_PRELOAD"] = str(wait_library)
		environment["WOVE_EXECUTION_WAIT_FAILURE"] = "1"
	args = [str(helper), str(program), configured, str(trace), str(jobs), str(source), str(binary), str(capability), str(budget), *arguments]
	# A known diagnostic descriptor proves the child inherits this exact stream.
	with (root / "stderr").open("wb") as errors:
		identity = os.fstat(errors.fileno())
		result = subprocess.run(args, cwd=root, env=environment, stdout=subprocess.PIPE, stderr=errors, timeout=30)
	(root / "stdout").write_bytes(result.stdout)
	assert result.returncode == 0, (args, result.returncode, (root / "stderr").read_bytes())
	prefix, line = result.stdout.rsplit(b"receipt ", 1)
	values = [int(value) for value in line.split()]
	failed_launch = missing or bad_trace
	attempted = 0 if budget == 0 else 1
	launched = budget != 0 and not failed_launch
	child_status = 128 - status if status < 0 else status
	expected_status = -2 if wait_library and launched else child_status if launched else -1
	assert values[6] == (-1 if wait_library and launched else expected_status), values
	assert values[:5] == [expected_status, int(bad_trace and budget != 0), -1, attempted, 0], values
	assert not (root / "inherited-wrong.jobs").exists()
	# The real tool independently reports its PID and inherited descriptor identity.
	if launched:
		assert receipt.read_bytes().split(b"\0")[:-1] == [word.encode() for word in [configured, *arguments]]
		fields = Path(str(receipt) + ".environment").read_bytes().split(b"\0")[:-1]
		assert fields[:4] == [str(root).encode(), b"inherited value with spaces", b"1", str(jobs).encode()], fields
		dev, ino, pid = map(int, fields[4].split())
		assert (dev, ino, pid) == (identity.st_dev, identity.st_ino, values[5])
		assert pid > 0 and jobs.read_bytes() == b""
		assert binary.read_bytes() == b"combined side effect"
		plain = b"x" * length + b"\n"
		assert prefix == plain[:65536]
		assert trace.read_bytes() == plain + b'digraph "dependencies" {\n}\n'
		assert (root / "stderr").read_bytes() == b"child stderr\n"
	else:
		assert values[5] == -1 and prefix == b"" and not receipt.exists() and not binary.exists()
		# A capture-path failure keeps its ordinary dependency diagnostic precedence.
		if bad_trace and budget != 0:
			assert json.loads((root / "stderr").read_text())["code"] == 72
		else:
			assert (root / "stderr").read_bytes() == b""
	row = dict(capability=capability, budget=budget, tool_status=status, bytes=length, missing=missing,
		bad_trace=bad_trace, wait_failure=bool(wait_library), receipt=values, passed=True)
	(root / "receipt.json").write_text(json.dumps(row, indent=2) + "\n")
	return row


# Build the real native observer and Wove helper, then cover every combined capability at independent widths.
def main():
	compiler = Path(sys.argv[1]).resolve()
	keep = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
	fixtures = Path(__file__).resolve().parent
	clang = shutil.which(os.environ.get("CLANG", "clang"))
	assert clang
	with TemporaryDirectory(prefix="wove-native-execution-") as temporary:
		root = keep if keep else Path(temporary)
		root.mkdir(exist_ok=True)
		tool = root / "native observer"
		helper = root / "execution"
		wait_library = root / ("wait.dylib" if sys.platform == "darwin" else "wait.so")
		shared = ["-dynamiclib"] if sys.platform == "darwin" else ["-shared"]
		links = [] if sys.platform == "darwin" else ["-ldl"]
		for tag, args in [("tool", [clang, "-std=c11", "-Wall", "-Wextra", "-Werror", str(fixtures / "tool.c"), "-o", str(tool)]),
			("wait", [clang, "-std=c11", "-D_GNU_SOURCE", "-Wall", "-Wextra", "-Werror", "-fPIC", *shared, str(fixtures / "wait_failure.c"), "-o", str(wait_library), *links]),
			("helper", [str(compiler), "bin", str(fixtures / "main.wove"), "--jobs", "1", "-o", str(helper)])]:
			result = subprocess.run(args, capture_output=True, timeout=180, env={**os.environ, "CLANG": clang})
			(root / f"{tag}-build.stdout").write_bytes(result.stdout)
			(root / f"{tag}-build.stderr").write_bytes(result.stderr)
			assert (result.returncode, result.stdout, result.stderr) == (0, b"", b""), (tag, result)
		rows = []
		for capability in (1, 2, 3, 4):
			for budget in (1, 2, 4294967295):
				rows.append(check_case(helper, tool, root / f"capability-{capability}-{budget}", capability, budget))
		for budget in (1, 2, 4294967295):
			for status in (7, -15):
				rows.append(check_case(helper, tool, root / f"failure-{budget}-{status}", 4, budget, status=status))
			rows.append(check_case(helper, tool, root / f"stdout-limit-{budget}", 4, budget, length=65537))
			rows.append(check_case(helper, tool, root / f"launch-{budget}", 4, budget, missing=True))
			rows.append(check_case(helper, tool, root / f"capture-{budget}", 4, budget, bad_trace=True))
			rows.append(check_case(helper, tool, root / f"wait-{budget}", 4, budget, wait_library=wait_library))
		rows.append(check_case(helper, tool, root / "zero-budget", 4, 0))
		(root / "results.json").write_text(json.dumps(rows, indent=2) + "\n")
		print(f"{len(rows)} common combined-command controls passed")


if __name__ == "__main__":
	main()
