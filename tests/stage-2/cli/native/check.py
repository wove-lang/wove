# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check native compiler scenarios and host probes against their manifests."""

import argparse
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

# Keep sibling helpers available when controls load this runner through importlib.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from host_recipe import check_step, read_recipe, snapshot, resolve, check_json
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "support/native"))
from artifacts import module_inventory
from staging import stage_files


# Interpret inline UTF-8 and file-backed data without normalizing newlines.
def phase_bytes(value, fixtures):
	if isinstance(value, str):
		return value.encode("utf-8")
	# Raw byte expectations also cover preserved binary inputs.
	if isinstance(value, dict) and value.keys() == {"hex"}:
		return bytes.fromhex(value["hex"])
	# File references are relative to the case manifest.
	if isinstance(value, dict) and value.keys() == {"file"}:
		return (fixtures / value["file"]).read_bytes()
	raise ValueError(f"invalid phase data {value!r}")


# Keep spaces, empty strings, and raw argument fixtures as separate operands.
def supplied_arguments(arguments):
	return [value if isinstance(value, str) else bytes.fromhex(value["hex"]) for value in arguments]


# Apply child-local overrides without changing inherited or sibling environments.
def phase_environment(root, options, inherited=None):
	# Undeclared settings retain normal subprocess inheritance or the compile wrapper.
	if "environment" not in options:
		return inherited
	env = dict(inherited if inherited is not None else os.environ)
	# Each override changes only the new child environment.
	for name, value in options["environment"].items():
		# Null, empty strings and raw bytes retain the existing compile transport semantics.
		if value is None:
			env.pop(name, None)
		elif isinstance(value, str):
			env[name] = value.replace("{workspace}", str(root.resolve()))
		else:
			env[name] = supplied_arguments([value])[0]
	return env


# Resolve the existing byte-anchor vocabulary and reject missing or ambiguous source data.
def source_offset(value, root, compiler="", values=None):
	anchor = value["offset"]
	needle = resolve(anchor["needle"], root, str(compiler), values or {}).encode()
	data = (root / anchor["file"]).read_bytes()
	first = data.find(needle)
	if not needle or first < 0 or data.find(needle, first + 1) >= 0:
		raise ValueError(f"source-bound anchor must occur exactly once: {anchor}")
	return resolve(value, root, str(compiler), values or {})


# Matcher offsets refer to manifest-owned bytes; literal regular expressions keep their existing meaning.
def stream_pattern(value, fixtures):
	if isinstance(value, str):
		return value
	if not isinstance(value, dict) or set(value) != {"concat"}:
		raise ValueError(f"invalid anchored stream pattern {value!r}")
	parts = []
	for part in value["concat"]:
		if isinstance(part, str):
			parts.append(part)
		elif isinstance(part, dict) and set(part) == {"offset"}:
			parts.append(str(source_offset(part, fixtures)))
		else:
			raise ValueError(f"invalid anchored stream part {part!r}")
	return "".join(parts)


# Compare an exact stream or check patterns in tool output with variable paths.
def check_stream(label, phase, name, actual, expected, fixtures):
	# Match against bytes so path spelling and source positions remain exact.
	if isinstance(expected, dict) and expected.keys() == {"matches"}:
		for pattern in expected["matches"]:
			pattern = stream_pattern(pattern, fixtures)
			assert re.search(pattern.encode("utf-8"), actual), (label, phase, name, pattern, actual)
		return
	values = expected if isinstance(expected, list) else [expected]
	snapshots = [phase_bytes(value, fixtures) for value in values]
	assert actual in snapshots, (label, phase, name, actual, snapshots)


# Check the final timing report and return the original diagnostic bytes for the usual checks.
def check_timing(label, stderr, expected):
	phases = expected["phases"]
	lines = stderr.splitlines(keepends=True)
	# Human reports use one line per phase and a final total line.
	if expected.get("style") == "human":
		count = len(phases) + 1
		assert len(lines) >= count, (label, stderr)
		parsed = [re.fullmatch(rb"time ([a-z-]+) ([0-9]+) ms\n", line) for line in lines[-count:]]
		assert all(parsed), (label, stderr)
		assert [line[1].decode() for line in parsed] == [*phases, "total"], (label, stderr)
		assert sum(int(line[2]) for line in parsed[:-1]) <= int(parsed[-1][2]), (label, stderr)
		return b"".join(lines[:-count])
	# JSON contains every phase and the independent total in one newline-terminated object.
	assert lines and lines[-1].endswith(b"\n"), (label, stderr)
	report = json.loads(lines[-1])
	assert report.keys() == {"kind", "phases", "total_ms"} and report["kind"] == "timing", (label, report)
	assert [entry["phase"] for entry in report["phases"]] == phases, (label, report)
	# A report can include zero-millisecond phases on a fast host.
	for entry in report["phases"]:
		assert entry.keys() == {"phase", "elapsed_ms"}, (label, report)
		assert type(entry["elapsed_ms"]) is int and entry["elapsed_ms"] >= 0, (label, report)
	assert type(report["total_ms"]) is int, (label, report)
	assert sum(entry["elapsed_ms"] for entry in report["phases"]) <= report["total_ms"], (label, report)
	return b"".join(lines[:-1])


# Freeze generic assertion values from staged inputs, retaining unique byte-anchor checks.
def diagnostic_checks(value, root, compiler, values):
	# List values retain their assertion order.
	if isinstance(value, list):
		return [diagnostic_checks(item, root, compiler, values) for item in value]
	# Resolve anchors before recursively visiting ordinary assertion objects.
	if isinstance(value, dict):
		# Byte offsets require unique staged needles before generic value resolution.
		if set(value) == {"offset"}:
			return source_offset(value, root, compiler, values)
		prepared = {key: diagnostic_checks(item, root, compiler, values) for key, item in value.items()}
		return resolve(prepared, root, str(compiler), values or {})
	return resolve(value, root, str(compiler), values or {})


# Resolve explicit source-bound anchors from staged bytes before the command can touch inputs.
def diagnostic_expectation(diagnostic, root, compiler, values):
	if diagnostic == "-":
		return diagnostic
	records = json.loads(diagnostic)
	# Only the explicit count/checks envelope opts out of full packet equality.
	if isinstance(records, dict) and "checks" in records:
		if (set(records) != {"count", "checks"} or type(records["count"]) is not int
			or records["count"] < 1 or not isinstance(records["checks"], list) or not records["checks"]):
			raise ValueError(f"invalid focused diagnostic expectation {records!r}")
		return {"count": records["count"], "checks": diagnostic_checks(records["checks"], root, compiler, values)}
	# Every unanchored packet field remains an exact part of the existing comparison.
	for record in records if isinstance(records, list) else [records]:
		sites = [record, record.get("binding"), *record.get("related", [])]
		# Primary and declaration spans may refer to different staged files.
		for site in sites:
			if not isinstance(site, dict):
				continue
			location = site.get("location", {})
			# Preserve every literal field while resolving explicit byte anchors.
			for bound in ("start", "end"):
				value = location.get(bound)
				if isinstance(value, dict) and set(value) == {"offset"}:
					location[bound] = source_offset(value, root, compiler, values)
	return records


# Check statuses and streams independently for compilation and execution.
def check_phase_result(label, phase, result, expected, fixtures, diagnostic="-"):
	assert result.returncode == int(expected["exit"]), (label, phase, result)
	check_stream(label, phase, "stdout", result.stdout, expected.get("stdout", ""), fixtures)
	stderr = check_timing(label, result.stderr, expected["timing"]) if "timing" in expected else result.stderr
	# Compare one compact JSON record per line, retaining the order of check entries.
	if diagnostic != "-":
		records = json.loads(diagnostic) if isinstance(diagnostic, str) else diagnostic
		# Generic JSON pointers address primary and related fields independently.
		if isinstance(records, dict) and "checks" in records:
			lines = stderr.splitlines(keepends=True)
			assert len(lines) == records["count"] and all(line.endswith(b"\n") for line in lines), (label, phase, stderr)
			check_json([json.loads(line) for line in lines], records["checks"], fixtures, "", {})
		# Retain the original whole-packet comparison for every ordinary diagnostic cell.
		else:
			if not isinstance(records, list):
				records = [records]
			assert stderr.count(b"\n") == len(records), (label, phase, stderr)
			assert [json.loads(line) for line in stderr.splitlines()] == records, (label, phase, stderr)
	# A byte-level snapshot can additionally check the original formatting.
	if diagnostic == "-" or "stderr" in expected:
		check_stream(label, phase, "stderr", stderr, expected.get("stderr", ""), fixtures)


# Keep both raw streams visible when the first failed comparison prevents later checks.
def check_phase(label, phase, result, expected, fixtures, diagnostic="-"):
	try:
		check_phase_result(label, phase, result, expected, fixtures, diagnostic)
	except Exception as error:
		raise AssertionError((label, phase, {
			"returncode": result.returncode, "stdout": result.stdout, "stderr": result.stderr,
		})) from error


# Execute a published program with its declared arguments, input and child environment.
def run_program(root, program, label, fixtures, expected, phase="run"):
	label = expected.get("label", label)
	inputs = {"input": phase_bytes(expected["stdin"], fixtures)} if "stdin" in expected else {"stdin": subprocess.DEVNULL}
	arguments = supplied_arguments(expected.get("argv", []))
	env = phase_environment(root, expected)
	result = subprocess.run([program, *arguments], cwd=root, env=env, capture_output=True, timeout=30, **inputs)
	check_phase(label, phase, result, expected, fixtures)


# Provide an executable wrapper and preserve a previous binary's bytes for failed builds.
def prepare_tool(root, clang, options, target):
	probe = root / options["probe"]
	probe.chmod(0o700)
	binary = root / target
	previous = binary.read_bytes() if binary.is_file() else None
	# An existing fixture executable must remain runnable after a failed tool invocation.
	if previous is not None:
		binary.chmod(0o700)
	env = {**os.environ, "CLANG": str(probe), "WOVE_CLANG_LOG": str(root / "clang.jsonl"),
		"WOVE_REAL_CLANG": json.dumps(clang)}
	# Exercise the default Clang lookup with a miss before the fixture executable.
	if options.get("search"):
		env.pop("CLANG", None)
		first = root / "empty-path"
		first.mkdir()
		env["PATH"] = os.pathsep.join((str(first), str(probe.parent), os.environ.get("PATH", os.defpath)))
		real_clang = Path(shutil.which(clang[0])).resolve()
		env["WOVE_REAL_CLANG"] = json.dumps([str(real_clang), *clang[1:]])
	env.pop("WOVE_CLANG_STATUS", None)
	env.pop("WOVE_CLANG_LINK_TARGET", None)
	env.pop("WOVE_CLANG_STDOUT", None)
	env.pop("WOVE_CLANG_EXECUTABLE", None)
	env.pop("WOVE_CLANG_FAILURE_LOG", None)
	# Only the explicit controlled-failure consumer requests completion evidence.
	if "failure_diagnostics" in options:
		env["WOVE_CLANG_FAILURE_LOG"] = str(root / "clang-failures.jsonl")
	# Keep fixture-controlled header probe outcomes local to this invocation.
	for key in ("ast_status", "ast_output", "target_status", "target_output", "target_repeat"):
		name = "WOVE_CLANG_" + key.upper()
		env.pop(name, None)
		# Forward supplied outputs verbatim, including an empty capture.
		if key in options:
			env[name] = str(options[key])
	# The fixture controls whether the probe delegates or writes a failed partial stage.
	if "tool_status" in options:
		env["WOVE_CLANG_STATUS"] = str(options["tool_status"])
	# A successful simulated tool can supply a fixture-backed relative symlink.
	if "tool_link_target" in options:
		env["WOVE_CLANG_LINK_TARGET"] = str(root / options["tool_link_target"])
	# A simulated successful tool can report a staged file as a consumed dependency.
	env.pop("WOVE_CLANG_DEPENDENCY", None)
	if "tool_dependency" in options:
		env["WOVE_CLANG_DEPENDENCY"] = options["tool_dependency"]
	env.update(options.get("environment", {}))
	# A fixture can exercise compiler stdout independently of the program's output.
	if "tool_stdout" in options:
		env["WOVE_CLANG_STDOUT"] = options["tool_stdout"]
	return env, previous


# Bind controlled native errors to completed failed object commands rather than private unit names.
def checked_tool_failure(root, options, stderr):
	count = options["failure_diagnostics"]
	status = options["tool_status"]
	assert type(count) is int and count > 0 and type(status) is int and status > 0, options
	lines = stderr.splitlines(keepends=True)
	assert len(lines) == count and all(line.endswith(b"\n") and not line.endswith(b"\r\n") for line in lines), stderr
	records = [json.loads(line) for line in lines]
	calls = [json.loads(line) for line in (root / "clang.jsonl").read_text().splitlines()]
	failures = [json.loads(line) for line in (root / "clang-failures.jsonl").read_text().splitlines()]
	pending = [call for call in calls if "-c" in call and "-o" in call]
	assert pending and len(pending) == len(failures), (pending, failures)
	# Each completion must correspond to one recorded full command and the declared injected failure.
	for failure in failures:
		assert failure.keys() == {"arguments", "status"} and failure["status"] == status, failure
		assert failure["arguments"] in pending, (failure, pending)
		pending.remove(failure["arguments"])
	owners = {}
	# Journal order keeps separate prepared entries aligned with their ordered primary diagnostics.
	for call in calls:
		if "-c" not in call or "-o" not in call:
			continue
		output = call.index("-o")
		assert output >= 3 and call[output - 3:output - 1] == ["-x", "c"], call
		source, object_path = Path(call[output - 1]), Path(call[output + 1])
		assert source.is_absolute() and source.suffix == ".c" and source.parent == object_path.parent, call
		owners.setdefault(source.parent, set()).add(source.name)
	assert len(owners) == count, (owners, records)
	# A parallel diagnostic may name only a completed failed input belonging to that prepared entry.
	for record, names in zip(records, owners.values(), strict=True):
		prefix = f"clang failed with status {status}"
		messages = {prefix + " while compiling " + name for name in names}
		if len(names) == 1:
			messages.add(prefix)
		assert record.get("message") in messages, (record, messages)
		assert record == {"code": 68, "message": record["message"], "location": {"kind": "argv", "index": 0}}, record
	return records


# Check header queries and the optional compiler launch in their original order.
def check_tool_calls(root, options, fixtures, retained=None):
	log = root / "clang.jsonl"
	calls = [json.loads(line) for line in log.read_text().splitlines()] if log.exists() else []
	# External host recipes may select native argv by complete words, preserving the original journal.
	if "select" in options:
		selected = options["select"]
		calls = [call for call in calls if all(word in call for word in selected.get("all", []))
			and all(word not in call for word in selected.get("none", []))]
	# Lifecycle fixtures can count every launch without duplicating the complete argv matrix.
	if "call_count" in options:
		assert len(calls) == options["call_count"], calls
		return
	expected = list(options.get("queries", []))
	# Compare the normalized consumer with the recorded canonical target, ABI and header-search job.
	if options.get("consumer_frontend"):
		from frontend_probe import check_frontend
		jobs = check_frontend(calls, (root / options["probe"]).resolve().parent)
		calls = [arguments for arguments in calls if arguments not in jobs]
	# Target selection is an independent query before any header or final compiler invocation.
	if "target_query" in options:
		expected.insert(0, options["target_query"])
	else:
		calls = [arguments for arguments in calls if "-###" not in arguments]
	# Binary cases also verify their final build invocation and platform link flags.
	if "arguments" in options:
		builds = options.get(sys.platform, options["arguments"])
		# External call groups bind complete commands to fixture or published generation inventories.
		if isinstance(builds, dict):
			from tool_calls import load_calls
			manifest = root / artifact_path(root, retained) if retained not in (None, "-") else None
			expected.extend(load_calls(builds, fixtures, root, calls, manifest))
		# Multi-entry cases assert each native compilation before publication.
		elif builds and isinstance(builds[0], list):
			expected.extend(builds)
		else:
			expected.append(builds)
	# Cost fixtures count selected invocation shapes without fixing unrelated frontend queries.
	if "counts" in options:
		patterns = {}
		if any("{source}" in pattern or "{object}" in pattern for pattern in options["counts"]):
			from generation_calls import generation_patterns
			patterns = generation_patterns(root / artifact_path(root, retained), calls)
		for pattern, count in options["counts"].items():
			from tool_calls import text
			pattern = text(pattern, patterns)
			actual = sum(bool(re.search(pattern, json.dumps(arguments))) for arguments in calls)
			assert actual == count, (pattern, actual, count, calls)
		# Exact call ordering remains available when the manifest also declares it.
		if not any(key in options for key in ("queries", "arguments", "target_query")):
			return
	# Scalar classification is one batched phase, checked separately from declaration and build queries.
	scalar = [argv for argv in calls if any(arg.startswith("-ast-dump-filter=wvpr_native_scalar_types_") for arg in argv)]
	assert len(scalar) <= 1, scalar
	calls = [argv for argv in calls if argv not in scalar]
	from tool_calls import check_calls
	check_calls(calls, expected)


# Check the published module inventory and executable independently of foreign source text.
def check_binary(label, root, options, target, retained, result, previous, existing_c, extra_retained=(), retained_directory=None):
	check_module_artifacts(root, retained, existing_c, extra_retained, required=result.returncode == 0)
	# Additional outputs use manifest-supplied path and regex assertions.
	for path, checks in options.get("files", {}).items():
		content = (root / path).read_text()
		for pattern in checks.get("matches", []):
			assert re.search(pattern, content), (path, pattern)
		for pattern in checks.get("omits", []):
			assert not re.search(pattern, content), (path, pattern)
	# Toolchain flags can request side outputs, which belong with retained C.
	declared_directory = None
	# An explicit directory artifact binds the retained source subtree to its unique owner.
	if retained_directory is not None:
		declared_directory = root / artifact_path(root, retained_directory, directory=True)
		assert (root / retained).is_relative_to(declared_directory), retained
	for stage in root.rglob(".wovec-bin.*"):
		assert stage == declared_directory or (root / retained).is_relative_to(stage), stage
		assert not (stage / "program").exists(), stage
		# Driver-owned objects and stream files must not be retained as optional caller outputs.
		assert not any(re.fullmatch(r"link-debug\.o|object-[0-9]+\.(?:o|stdout|stderr|jobs)|(?:link|symbols)\.(?:stdout|stderr|jobs)", entry.name)
			for entry in stage.iterdir()), stage
	binary = root / target
	# A failed build with an existing target must preserve its executable bytes.
	if result.returncode and previous is not None:
		assert not binary.is_symlink() and binary.read_bytes() == previous
	elif result.returncode == 0:
		assert binary.is_file(), target


# Resolve one explicitly named artifact, including a unique retained debug stage.
def artifact_path(root, specification, *, directory=False):
	# Debug staging has a fresh native directory name for each invocation.
	if isinstance(specification, dict):
		assert specification.keys() == {"glob"}, specification
		matches = list(root.glob(specification["glob"]))
		assert len(matches) == 1, (specification, matches)
		# Directory artifacts describe a real retained owner rather than a symlink destination.
		if directory:
			assert matches[0].is_dir() and not matches[0].is_symlink(), (specification, matches)
		else:
			assert matches[0].is_file(), (specification, matches)
		return matches[0].relative_to(root).as_posix()
	return specification


# Confirm that only complete declared module sets can add generated C files.
def check_module_artifacts(root, retained, existing, extra_retained=(), *, required=True):
	artifacts = {path.relative_to(root).as_posix() for path in root.rglob("*.c") if path.is_file()}
	expected = set(existing)
	# Additional entry points each own a separate complete inventory.
	for specification in ([retained] if retained != "-" else []) + list(extra_retained):
		name = artifact_path(root, specification)
		manifest = root / name
		# A failed compile or publication must not require a replacement generation to be visible.
		if not required and not manifest.exists():
			continue
		assert manifest.name == "modules.json", name
		expected.update(path.relative_to(root).as_posix() for path in module_inventory(manifest))
	assert artifacts == expected, sorted(artifacts)
	assert all((root / path).read_bytes() == data for path, data in existing.items())


# Capture an entry without following its final symlink.
def entry_snapshot(path):
	# An absent target has no identity to preserve.
	try:
		stamp = path.lstat()
	except (FileNotFoundError, NotADirectoryError):
		return None
	content = None
	# Symlink spellings are part of the state publication must preserve.
	if path.is_symlink():
		content = os.readlink(path)
	elif path.is_file():
		content = path.read_bytes()
	return (stamp.st_dev, stamp.st_ino, stamp.st_mode, content)


# Capture all prior entries without traversing directory symlinks.
def publication_snapshot(root):
	return {path.relative_to(root): entry_snapshot(path) for path in root.rglob("*")}


# Reuse the host recipe runner for manifest-owned observations of the same staged project.
def check_queries(compiler, fixtures, root, label, queries, before, env, values):
	saved = dict(values or {})
	# Each command resolves its byte anchors and JSON comparisons from external data.
	for step in queries:
		check_step(compiler, fixtures, root, root, {"label": label}, step, before, {}, env, saved)


# Exercise one invocation with the project and files specified by its fixture row.
def check_case(compiler, clang, runtime, fixtures, row, values=None):
	label, inputs, argv, status, target, retained, value, diagnostic, *options = row
	assert not options or not json.loads(options[0]), f"{label}: generated C text assertions must use native or structured facts"
	assert len(options) <= 1 or not json.loads(options[1]), f"{label}: native flags belong in the public build invocation"
	tool = json.loads(options[2]) if len(options) > 2 else None
	preserve = len(options) > 3 and options[3] == "preserve"
	phases = json.loads(options[4]) if len(options) > 4 else {}
	queries = read_recipe(fixtures / phases["queries"]["file"]) if "queries" in phases else []
	# Post-build observations must follow a successful invocation whose artifacts were checked.
	if queries and (preserve or int(status)):
		raise ValueError(f"{label}: query phases require a successful emitting invocation")
	# Host-adaptive cases keep platform choices and expectations in their external manifest.
	if "platforms" in phases and sys.platform not in phases["platforms"]:
		return
	arguments = supplied_arguments(json.loads(argv))
	build_command = any(argument in ("build", b"build") for argument in arguments[:2])
	compile_options = phases.get("compile", {})
	if "exit" in compile_options:
		raise ValueError(f"{label}: the compiler exit belongs in the TSV status column")
	compile_expected = {"exit": int(status), **compile_options}
	run_expected = phases.get("run")
	# An explicit run phase always needs a successful build invocation with an executable to check.
	if "run" in phases:
		if not isinstance(run_expected, dict) or "exit" not in run_expected:
			raise ValueError(f"{label}: a run phase must declare its exit status")
		if preserve or not build_command or retained == "-" or int(status) or value != "-":
			raise ValueError(f"{label}: a run phase requires successful build publication and its own exit expectation")
	# Older successful cases declare an exit-only run after emitting or linking retained C.
	elif value != "-" and int(status) == 0:
		if preserve or retained == "-":
			raise ValueError(f"{label}: a native exit expectation requires retained C")
		run_expected = {"exit": int(value)}
	with TemporaryDirectory(prefix="native-cli-", dir=compiler.parent) as workspace:
		root = Path(workspace)
		# Some Clang cases need the physical path of the isolated workspace.
		physical = str(root.resolve())
		entries = {path.replace("{workspace}", physical): source for path, source in json.loads(inputs).items()}
		# Stage only declared files or bounded source trees before resolving any source-bound assertions.
		staged_files = stage_files(root, fixtures, entries)

		diagnostic = diagnostic_expectation(diagnostic, root, compiler, values)
		query_before = {name: snapshot(root / name) for name in staged_files} if queries else {}
		# Existing C paths can also be Wove inputs. A failed command must preserve their bytes.
		existing_c = {path.relative_to(root).as_posix(): path.read_bytes() for path in root.rglob("*.c") if path.is_file()}
		stages = {path.relative_to(root): path.read_bytes() for path in root.rglob("main.c.*") if path.is_file()}
		compiler_argv = [argument.replace("{workspace}", physical) if isinstance(argument, str) else argument
			for argument in arguments]
		preserved = {root / path: (root / path).read_bytes() for path in (tool or {}).get("unchanged", [])}
		env, previous = prepare_tool(root, clang, tool, target) if tool else (None, None)
		env = phase_environment(root, compile_options, env)
		before = publication_snapshot(root) if preserve else None
		target_before = entry_snapshot(root / target)
		result = subprocess.run([compiler, *compiler_argv], cwd=root, env=env, capture_output=True, timeout=30)
		# Keep native-failure identity checks opt-in and separate from ordinary diagnostic snapshots.
		if tool and "failure_diagnostics" in tool:
			assert diagnostic == "-" and "stderr" not in compile_expected, label
			diagnostic = checked_tool_failure(root, tool, result.stderr)
		check_phase(label, "compile", result, compile_expected, fixtures, diagnostic)
		# Compare changed output files against the manifest's exact byte expectations.
		for path, expected in compile_options.get("files", {}).items():
			check_stream(label, "compile", path, (root / path).read_bytes(), expected, fixtures)
		assert all(path.read_bytes() == original for path, original in preserved.items()), label
		# Check optional probes before inspecting published artifacts.
		if tool:
			check_tool_calls(root, tool, fixtures, retained)
		# Check-only runs and rejected publication preserve the existing entries and their contents.
		if preserve:
			after = publication_snapshot(root)
			# The manifest already checked any compiler observation recorded by the wrapper.
			if tool:
				after.pop(Path("clang.jsonl"), None)
				# Checked completion receipts are observer output, like the existing argument journal.
				if "failure_diagnostics" in tool:
					after.pop(Path("clang-failures.jsonl"), None)
				# The canonical job was checked against the actual standalone frontend above.
				if tool.get("consumer_frontend"):
					after.pop((root / tool["probe"]).resolve().parent.relative_to(root.resolve()) / "frontend.json", None)
			# A native tool can create its own scratch files under a fixture's TMPDIR.
			for scratch in compile_options.get("tool_scratch", []):
				after = {path: entry for path, entry in after.items()
					if path in before or not path.is_relative_to(scratch)}
			assert after == before, label
			return
		retained = artifact_path(root, compile_options.get("retained_path", retained))
		# Build runs the published program only after a successful compilation.
		if build_command and (result.returncode == 0 or (tool and "arguments" in tool)):
			check_binary(label, root, tool or {}, target, retained, result, previous, existing_c,
				compile_options.get("retained", []), compile_options.get("retained_directory"))
			if run_expected is not None:
				run_program(root, root / target, label, fixtures, run_expected)
			# Existing publication regressions separately exercise the preserved old target.
			elif result.returncode and previous is not None and value != "-":
				run_program(root, root / target, label, fixtures, {"exit": int(value)}, "preserved executable")
			# Multiple-entry builds declare each additional executable and its run expectation.
			for extra in phases.get("runs", []):
				run_program(root, root / extra["program"], label, fixtures, extra, "run " + extra["program"])
			check_queries(compiler, fixtures, root, label, queries, query_before, env, values)
			return
		# Check and rejected invocations leave targets and prior C inputs unchanged.
		assert entry_snapshot(root / target) == target_before, (label, target)
		check_module_artifacts(root, retained, existing_c, compile_options.get("retained", []))
		assert {path.relative_to(root): path.read_bytes() for path in root.rglob("main.c.*") if path.is_file()} == stages, label
		assert run_expected is None, f"{label}: native execution requires build"
		check_queries(compiler, fixtures, root, label, queries, query_before, env, values)


# Read tab-separated manifest rows, skipping headers and comments.
def manifest_rows(manifest):
	# Each row is independent and may contain JSON fields.
	for line in manifest.read_text(encoding="utf-8").splitlines():
		if line and not line.startswith("#"):
			yield line.split("\t")


# Execute a prebuilt host probe once per manifest row with isolated working directories.
def check_host(program, manifest):
	# Use the same argv, stdin, exit status, and exact stream checks as emitted programs.
	for label, expected in manifest_rows(manifest):
		with TemporaryDirectory(prefix="native-host-") as workspace:
			run_program(Path(workspace), program, label, manifest.parent, json.loads(expected))


# Run the supplied cases against an installed copy of this compiler.
def check_manifest(compiler, fixtures, rows, values=None):
	clang = [os.environ.get("WOVE_TEST_CLANG", "clang"), "-std=c11",
		*shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))]
	runtime = Path(os.environ.get("WOVE_TEST_RUNTIME", "runtime/wove_runtime.c")).resolve()
	# Relocate the executable so its cases exercise an installed compiler outside the checkout.
	with TemporaryDirectory(prefix="native-wovec-") as install:
		installed = Path(install) / compiler.name
		shutil.copy2(compiler, installed)
		# The manifest supplies paths, argv, artifacts, and diagnostics.
		for row in rows:
			check_case(installed, clang, runtime, fixtures, row, values)


# Run either a host probe or compiler scenarios using the suite's compiler settings.
def main():
	# A host probe is already executable and needs no compiler relocation or build phase.
	if sys.argv[1:2] == ["--host"]:
		program, manifest = (Path(value).resolve() for value in sys.argv[2:])
		check_host(program, manifest)
		return
	parser = argparse.ArgumentParser()
	parser.add_argument("compiler", type=Path)
	parser.add_argument("manifest", type=Path)
	parser.add_argument("--value", nargs=2, action="append", default=[])
	options = parser.parse_args()
	compiler, manifest = options.compiler.resolve(), options.manifest.resolve()
	check_manifest(compiler, manifest.parent, manifest_rows(manifest), dict(options.value))


if __name__ == "__main__":
	main()
