# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise actual Make selections with observable, compiler-free scheduling children."""

from collections import Counter
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
from tempfile import TemporaryDirectory
import time

from partitions import select_work


# Atomic event writes expose Make's actual worker overlap without shared counters.
def child(log, target, failed):
	def event(kind):
		with open(log, "a") as stream:
			stream.write(json.dumps([time.monotonic_ns(), kind, target]) + "\n")
	event("start")
	time.sleep(0.02)
	event("end")
	return 7 if target == failed else 0


# Compare every completed leaf and ensure a four-worker Make never exceeds its budget.
def completed(log, expected):
	events = sorted(json.loads(line) for line in log.read_text().splitlines())
	starts, ends = [], []
	active = peak = 0
	for _, kind, target in events:
		if kind == "start":
			starts.append(target)
			active += 1
			peak = max(peak, active)
		else:
			ends.append(target)
			active -= 1
		assert 0 <= active <= 4, (kind, target, active)
	assert active == 0 and 1 < peak <= 4, peak
	assert Counter(starts) == Counter(ends) == Counter(expected)
	return peak


# Read only the runner's command arguments, preserving its original context denominator.
def runner_selections(output):
	selections = []
	for line in output.replace("\\\n", " ").splitlines():
		words = shlex.split(line)
		if len(words) >= 8 and words[1].endswith("/check_native_header.py"):
			selections.append((Path(words[-4]).name, int(words[-2]), int(words[-1])))
	return selections


# One registry drives both full local execution and the disjoint CI partitions.
def main():
	root = Path(__file__).resolve().parents[5]
	make = os.environ.get("WOVE_TEST_MAKE", "make")
	with TemporaryDirectory(prefix="wove-header-partitions-") as temporary:
		stage = Path(temporary)
		compiler = stage / "compiler"
		compiler.touch()
		transport = stage / "transport.mk"
		transport.write_text(".PHONY: partition-inventory partition-parent\n"
			"partition-parent: test-stage-2-interop-headers-ci\npartition-inventory:\n"
			"\t@printf '%s\\n' $(NATIVE_HEADER_WORK)\n"
			"$(NATIVE_HEADER_WORK):\n"
			f'\t@$(PYTHON) "{Path(__file__).resolve()}" --child "$(PARTITION_TEST_LOG)" "$@" "$(PARTITION_TEST_FAIL)"\n')
		common = [make, "--no-print-directory", "-s", "-rR", "-f", str(root / "Makefile"),
			"TEST_COMPILER=" + str(compiler), "BUILD_DIR=" + str(stage / "build"), "PYTHON=" + sys.executable,
			"-o", str(compiler), "-o", str(stage / "build/stage-1/runtime.o"),
			"-o", str(stage / "build/stage-2/utime/oracle")]

		# Preserve production prerequisites while substituting only the scheduled leaf actions.
		def run(arguments, *, observed=False, fail="", log=None):
			argv = [*common, *(["-f", str(transport)] if observed else []), *arguments]
			if observed:
				argv.append("MAKE=" + shlex.join([make, "-f", str(root / "Makefile"), "-f", str(transport),
					"-o", str(compiler), "-o", str(stage / "build/stage-1/runtime.o"),
					"-o", str(stage / "build/stage-2/utime/oracle")]))
			return subprocess.run(argv, cwd=root, capture_output=True, text=True, timeout=60,
				env={**os.environ, "PYTHONDONTWRITEBYTECODE": "1", "MAKEFLAGS": "",
					"PARTITION_TEST_LOG": str(log), "PARTITION_TEST_FAIL": fail})

		result = run(["partition-inventory"], observed=True)
		assert result.returncode == 0, result.stderr[-4000:]
		inventory = result.stdout.splitlines()
		assert inventory and len(inventory) == len(set(inventory))
		auxiliary = {"test-stage-2-header-shards", "test-native-utime-oracle",
			"test-native-spawn-deployment", "test-native-stdlib-termination"}
		assert auxiliary <= set(inventory)
		full = run(["-n", "test-stage-2-interop-headers"])
		assert full.returncode == 0, full.stderr
		contexts = runner_selections(full.stdout)
		registered = [line.split()[0] for line in (root / "tests/stage-2/cli/native/headers/targets.tsv").read_text().splitlines()
			if line.strip() and not line.startswith("#")]
		assert Counter((name, index, 4) for name in registered for index in range(4)) == Counter(contexts)
		assert len(contexts) + len(auxiliary) == len(inventory)
		assert all(count == 4 for _, _, count in contexts)
		assert {f"test-native-header/{name}/{index}" for name, index, _ in contexts} == set(inventory) - auxiliary

		selected, selected_contexts = [], []
		for index in range(1, 4):
			arguments = ["test-stage-2-interop-headers-ci", f"NATIVE_HEADER_PARTITION={index}", "NATIVE_HEADER_PARTITIONS=3"]
			planned = select_work(index, 3, inventory)
			log = stage / f"partition-{index}.jsonl"
			goals = ["partition-parent", *arguments[1:]] if index == 1 else arguments
			result = run(["-j4", *goals], observed=True, log=log)
			assert result.returncode == 0, result.stderr[-4000:]
			peak = completed(log, planned)
			dry = run(["-n", *arguments])
			assert dry.returncode == 0, dry.stderr[-4000:]
			partition_contexts = runner_selections(dry.stdout)
			assert {name for name, _, _ in partition_contexts} == set(registered)
			selected_contexts.extend(partition_contexts)
			selected.extend(planned)
			print(f"Headers {index}/3: {len(planned)} intact work units; observed peak {peak}/4 workers")
		assert Counter(selected) == Counter(inventory)
		assert Counter(selected_contexts) == Counter(contexts)
		log = stage / "full.jsonl"
		result = run(["-j4", "test-stage-2-interop-headers"], observed=True, log=log)
		assert result.returncode == 0, result.stderr[-4000:]
		completed(log, inventory)

		# Rejected coordinates and empty inventories cannot run a successful partial or default goal.
		for index, count in (("", "3"), ("0", "3"), ("4", "3"), ("1", "0"), ("x", "3"), ("1", "x"), ("999", "999")):
			result = run(["test-stage-2-interop-headers-ci", f"NATIVE_HEADER_PARTITION={index}", f"NATIVE_HEADER_PARTITIONS={count}"])
			assert result.returncode != 0 and "Invalid or empty native header CI partition" in result.stderr
		result = run(["test-stage-2-interop-headers-ci", "NATIVE_HEADER_PARTITION=1", "NATIVE_HEADER_WORK="])
		assert result.returncode != 0 and "Invalid or empty native header CI partition" in result.stderr
		result = run(["partition-parent", "NATIVE_HEADER_PARTITION="], observed=True)
		assert result.returncode != 0 and "Invalid or empty native header CI partition" in result.stderr
		for work in ([], ["duplicate", "duplicate"]):
			try:
				select_work(1, 3, work)
			except ValueError:
				continue
			raise AssertionError(work)

		# A single selected context still means one of four, never one of one.
		result = run(["-n", "test-native-utsname", "NATIVE_HEADER_SHARDS=1"])
		assert result.returncode == 0 and runner_selections(result.stdout) == [("utsname", 1, 4)]
		log = stage / "failed.jsonl"
		result = run(["-j4", "test-stage-2-interop-headers-ci", "NATIVE_HEADER_PARTITION=1"],
			observed=True, log=log, fail=inventory[0])
		assert result.returncode != 0 and "Error 7" in result.stderr, result.stderr[-4000:]
		assert any(json.loads(line)[1:] == ["end", inventory[0]] for line in log.read_text().splitlines())
		print(f"{len(inventory)} work units preserved exactly once, including all auxiliary targets; invalid selections and failed children rejected")


if __name__ == "__main__":
	if len(sys.argv) > 1 and sys.argv[1] == "--child":
		sys.exit(child(*sys.argv[2:]))
	main()
