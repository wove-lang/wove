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

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests/stage-2/cli/native/headers"))
from partitions import select_work as select_headers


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
def check_headers():
	root = ROOT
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
			"-o", str(stage / "build/stage-2/utime/oracle"),
			"-o", str(stage / "build/stage-2/regex/native-startend")]

		# Preserve production prerequisites while substituting only the scheduled leaf actions.
		def run(arguments, *, observed=False, fail="", log=None):
			argv = [*common, *(["-f", str(transport)] if observed else []), *arguments]
			if observed:
				argv.append("MAKE=" + shlex.join([make, "-f", str(root / "Makefile"), "-f", str(transport),
					"-o", str(compiler), "-o", str(stage / "build/stage-1/runtime.o"),
					"-o", str(stage / "build/stage-2/utime/oracle"),
					"-o", str(stage / "build/stage-2/regex/native-startend")]))
			return subprocess.run(argv, cwd=root, capture_output=True, text=True, timeout=60,
				env={**os.environ, "PYTHONDONTWRITEBYTECODE": "1", "MAKEFLAGS": "",
					"PARTITION_TEST_LOG": str(log), "PARTITION_TEST_FAIL": fail})

		result = run(["partition-inventory"], observed=True)
		assert result.returncode == 0, result.stderr[-4000:]
		inventory = result.stdout.splitlines()
		assert inventory and len(inventory) == len(set(inventory))
		auxiliary = {"test-stage-2-header-shards", "test-native-utime-oracle", "test-native-regex-startend-oracle", "test-native-catalog",
			"test-native-spawn-deployment", "test-native-stdlib-termination", "test-native-loader-paths"}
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
		for index in range(1, 5):
			arguments = ["test-stage-2-interop-headers-ci", f"NATIVE_HEADER_PARTITION={index}", "NATIVE_HEADER_PARTITIONS=4"]
			planned = select_headers(index, 4, inventory)
			log = stage / f"partition-{index}.jsonl"
			goals = ["partition-parent", *arguments[1:]] if index == 1 else arguments
			result = run(["-j4", *goals], observed=True, log=log)
			assert result.returncode == 0, result.stderr[-4000:]
			peak = completed(log, planned)
			dry = run(["-n", *arguments])
			assert dry.returncode == 0, dry.stderr[-4000:]
			partition_contexts = runner_selections(dry.stdout)
			assert {name for name, _, _ in partition_contexts} == set(registered)
			indices = Counter(context for _, context, _ in partition_contexts)
			assert set(indices) == set(range(4)) and max(indices.values()) - min(indices.values()) <= 1, indices
			expected_auxiliary = {target for offset, target in enumerate(inventory)
				if target in auxiliary and offset % 4 == index - 1}
			assert {target for target in planned if target in auxiliary} == expected_auxiliary
			selected_contexts.extend(partition_contexts)
			selected.extend(planned)
			print(f"Headers {index}/4: {len(planned)} intact work units; observed peak {peak}/4 workers")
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
				select_headers(1, 4, work)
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


# Read GNU Make's evaluated database, never the Makefile source or foreign source code.
def make_graph(output):
	files = output.split("# Files\n", 1)[1].split("# files hash-table stats:", 1)[0]
	graph, target = {}, None
	for line in files.splitlines():
		if line.startswith("\t") and target is not None:
			graph[target]["recipe"].append(line[1:])
		elif line and not line.startswith(("#", " ", "\t")) and ":" in line:
			name, _, operands = line.partition(":")
			if "=" in operands:
				target = None
				continue
			target = name
			graph[name] = {"dependencies": operands.split(), "recipe": []}
	return graph


# Behavioral dependencies stay with their owning root; compiler build inputs may repeat.
def test_closure(graph, roots):
	seen, pending = set(), list(roots)
	while pending:
		target = pending.pop()
		if target in seen:
			continue
		seen.add(target)
		pending.extend(name for name in graph[target]["dependencies"] if name.startswith("test-"))
	return seen


# Compare live aggregate dependency closures, so future additions and lost parents are covered.
def check_coverage(full, partitions, families):
	complete = set().union(*(test_closure(full, full[goal]["dependencies"]) for goal, _, _ in families))
	# CI schedules these children directly. A new parent recipe must never disappear.
	for parent in ("test-native-parallel", "test-native-emission-metadata"):
		assert not full[parent]["recipe"], parent
		complete.remove(parent)
	owners = Counter()
	builds = Counter()
	for graph, goal in partitions:
		owned = test_closure(graph, graph[goal]["dependencies"])
		owners.update(owned)
		# Each numbered scenario has its own independent build.
		assert len([target for target in owned if target.startswith("test-native-parallel-")]) <= 1
		# Count actual prerequisite builds once per Make process, including indirect consumers.
		builds.update({dependency for target in owned for dependency in graph[target]["dependencies"]})
		for target in owned:
			assert graph[target] == full[target], (target, "changed recipe or dependencies")
	assert set(owners) == complete, ("missing", complete - set(owners), "extra", set(owners) - complete)
	assert all(count == 1 for count in owners.values()), ("duplicate behavior", owners - Counter(complete))
	# Both consumers must share the sanitizer build, including the pair split across local families.
	for left, right, suffix in (
		("test-stage-2-callable-storage-keys", "test-native/native-scalar-callables/cases.tsv", "/generics/callable-keys"),
		("test-native-module-ownership", "test-native-module-interface-headers", "/emit/shared/sanitized/driver"),
	):
		shared = set(full[left]["dependencies"]).intersection(full[right]["dependencies"])
		probe, = [name for name in shared if name.endswith(suffix)]
		assert builds[probe] == 1, (probe, builds[probe])
	return owners


# Exercise actual Utilities/CLI/native aggregate expansion, recursive jobserver inheritance and failure status.
def check_native():
	make = os.environ.get("WOVE_TEST_MAKE", "make")
	families = (("test-stage-2-utilities", "UTILITY", 2),
		("test-stage-2-native-cli", "NATIVE_CLI", 5),
		("test-stage-2-interop-native", "NATIVE_INTEROP", 3))
	with TemporaryDirectory(prefix="wove-native-partitions-") as temporary:
		stage = Path(temporary)
		common = [make, "--no-print-directory", "-s", "-rR", "-f", str(ROOT / "Makefile"),
			"BUILD_DIR=" + str(stage / "build"), "PYTHON=" + sys.executable]
		environment = {**os.environ, "PYTHONDONTWRITEBYTECODE": "1", "MAKEFLAGS": ""}

		# Query real native goals so Make discovers all tagged manifests before expanding their inventory.
		def database(arguments=(), overlay=None):
			result = subprocess.run([*common, *(["-f", str(overlay)] if overlay else []), "-qp",
				*arguments, *(goal for goal, _, _ in families)], cwd=ROOT, env=environment,
				capture_output=True, text=True, timeout=60)
			assert result.returncode in (0, 1), result.stderr[-4000:]
			return make_graph(result.stdout)

		# Check the actual partition closures against local behavior independently of the placement algorithm.
		def partitions(full, overlay=None):
			selected = []
			for goal, variable, count in families:
				inventory = full[goal]["dependencies"]
				assert inventory and len(inventory) == len(set(inventory))
				for index in range(1, count + 1):
					graph = database([f"{variable}_CI=1", f"{variable}_PARTITION={index}"], overlay)
					roots = graph[goal]["dependencies"]
					assert roots and len(roots) == len(set(roots)), (goal, index)
					selected.append((graph, goal))
			check_coverage(full, selected, families)
			return selected

		full = database()
		selected = partitions(full)
		assert "test-native-array-syntax-ledgers" in test_closure(full, ["test-native-array-type-constructors"])
		# Add new work after the production Makefile, exercising deferred final expansion and CI coverage.
		future = stage / "future.mk"
		future.write_text("".join(f"{variable}_WORK += test-ci-future-{variable.lower()}\n" for _, variable, _ in families)
			+ ".PHONY: " + " ".join(f"test-ci-future-{variable.lower()}" for _, variable, _ in families) + "\n"
			+ " ".join(f"test-ci-future-{variable.lower()}" for _, variable, _ in families) + ":\n\t@:\n")
		future_full = database(overlay=future)
		partitions(future_full, future)
		assert all("test-ci-future-" + variable.lower() in future_full[goal]["dependencies"]
			for goal, variable, _ in families)

		# Removing the CLI parent must expose the now-unowned native ledger rather than silently losing it.
		removed = stage / "removed.mk"
		removed.write_text("NATIVE_CLI_WORK := $(filter-out test-native-array-type-constructors,$(NATIVE_CLI_WORK))\n")
		try:
			partitions(database(overlay=removed), removed)
		except AssertionError as error:
			assert "test-native-array-syntax-ledgers" in str(error), error
		else:
			raise AssertionError("lost CLI ledger parent was not detected")

		all_tests = set().union(*(test_closure(full, full[goal]["dependencies"]) for goal, _, _ in families))
		ignored = sorted({dependency for target in all_tests for dependency in full[target]["dependencies"]
			if not dependency.startswith("test-") and dependency != "|"})
		transport = stage / "observe.mk"
		ledger = "test-native-array-syntax-ledgers"
		transport.write_text(".PHONY: ci-indirect\nci-indirect: $(CI_OBSERVER_WRAPPER)\n"
			+ " ".join(sorted(all_tests - {ledger})) + ":\n"
			+ f'\t@$(PYTHON) "{Path(__file__).resolve()}" --child "$(CI_OBSERVER_LOG)" "$@" "$(CI_OBSERVER_FAIL)"\n'
			+ "define CI_LEDGER_RECIPE\n" + "\n".join(full[ledger]["recipe"]) + "\nendef\n"
			+ ledger + ":\n"
			+ '\t$(if $(CI_OBSERVER_CONTEXT),$(info CI_LEDGER_BEGIN)$(info $(CI_LEDGER_RECIPE))$(info CI_LEDGER_END))\n'
			+ f'\t@$(PYTHON) "{Path(__file__).resolve()}" --child "$(CI_OBSERVER_LOG)" "$@" "$(CI_OBSERVER_FAIL)"\n'
			+ '\t$(if $(CI_OBSERVER_CONTEXT),env > "$(CI_OBSERVER_CONTEXT).env",:)\n')
		recursive = [make, "-f", str(ROOT / "Makefile"), "-f", str(transport)]
		for dependency in ignored:
			recursive.extend(("-o", dependency))

		# Substitute only behavioral recipes; their production dependencies and exported settings remain intact.
		def observe(arguments, name, failed=""):
			log = stage / (name + ".jsonl")
			result = subprocess.run([*common, "-f", str(transport), "-j4", *recursive[5:],
				"MAKE=" + shlex.join(recursive), "CI_OBSERVER_LOG=" + str(log),
				"CI_OBSERVER_FAIL=" + failed, *arguments], cwd=ROOT, env=environment,
				capture_output=True, text=True, timeout=60)
			return result, log

		for (graph, goal), (variable, index) in zip(selected,
			[(variable, index) for _, variable, count in families for index in range(1, count + 1)]):
			expected = test_closure(graph, graph[goal]["dependencies"])
			result, log = observe(["ci-indirect", "CI_OBSERVER_WRAPPER=" + goal + "-ci",
				f"{variable}_PARTITION={index}"], f"{variable}-{index}")
			assert result.returncode == 0, result.stderr[-4000:]
			peak = completed(log, expected)
			print(f"{variable} {index}: {len(expected)} behavioral targets exactly once; observed peak {peak}/4 workers")

		# Keep-going runs the remaining selected work and returns a failing child's status through both wrappers.
		for goal, variable, _ in families:
			expected_graph = next(graph for graph, name in selected if name == goal)
			failed = expected_graph[goal]["dependencies"][0]
			result, log = observe(["-k", goal + "-ci", f"{variable}_PARTITION=1"], variable + "-failure", failed)
			assert result.returncode != 0 and "Error 7" in result.stderr, result.stderr[-4000:]
			completed(log, test_closure(expected_graph, expected_graph[goal]["dependencies"]))
			for coordinate in ("", "0", "x", "999"):
				result, _ = observe([goal + "-ci", f"{variable}_PARTITION={coordinate}"], variable + "-invalid")
				assert result.returncode != 0 and "Invalid or empty" in result.stderr, result.stderr[-4000:]

		# Observe inherited environment and the same expanded real ledger recipe through both local parents.
		for goal, _, _ in families[1:]:
			context = stage / goal
			result, _ = observe([goal, "NATIVE_CLI_WORK=test-native-array-type-constructors",
				"NATIVE_INTEROP_WORK=" + ledger, "CI_OBSERVER_CONTEXT=" + str(context)], goal + "-context")
			assert result.returncode == 0, result.stderr[-4000:]
			Path(str(context) + ".recipe").write_text(result.stdout.split("CI_LEDGER_BEGIN\n", 1)[1].split("CI_LEDGER_END", 1)[0])
		left, right = (stage / goal for goal, _, _ in families[1:])
		assert Path(str(left) + ".recipe").read_bytes() == Path(str(right) + ".recipe").read_bytes()
		def inherited(context):
			return sorted(line for line in Path(str(context) + ".env").read_text().splitlines()
				if not line.startswith(("MAKE", "MFLAGS=", "CI_OBSERVER_")))
		assert inherited(left) == inherited(right), (inherited(left), inherited(right))
		print("Utilities/CLI/native coverage, future additions, indirect discovery, nested dependencies, ledger context and failures preserved")


if __name__ == "__main__":
	if len(sys.argv) > 1 and sys.argv[1] == "--child":
		sys.exit(child(*sys.argv[2:]))
	check_headers()
	check_native()
