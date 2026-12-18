# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
import platform
import re
import shlex
import signal
import subprocess
import sys
from contextlib import nullcontext
from pathlib import Path
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from support.source_probe.providers import provider_files
from support.source_probe.expectations import expand_provider_expectations, native_trap_bounds


# Read one graph's file rows and expected probe output from the shared manifest.
def read_cases(manifest):
	arguments = []
	expected = []
	label = None
	prefix = False
	native = None
	assets = []
	environment = {}
	# A case header starts a new argv and stdout expectation.
	for line in manifest.read_text(encoding="utf-8").splitlines():
		if not line or line.startswith("#"):
			continue
		kind, _, payload = line.partition("\t")
		fields = payload.split("\t")
		if kind == "case":
			if label is not None:
				yield label, arguments, expected, prefix, native, assets, environment
			label, entry, capacity, *options = fields
			command = options[0] if options else "--graph"
			arguments = [command, entry, capacity, *options[1:]]
			expected = []
			prefix = False
			native = None
			assets = []
			environment = {}
		elif kind == "environment" and label is not None:
			environment.update(json.loads(payload))
		elif kind == "mode" and label is not None:
			arguments[:0] = ["--mode", payload]
		elif kind == "target" and label is not None:
			os_name, arch, deployment = fields
			arguments[:0] = ["--target", os_name, arch, deployment]
		elif kind == "file" and label is not None:
			identity, virtual_path, source = fields
			arguments.extend((identity, virtual_path, source))
		# Keep the fixture's original graph IDs while sharing complete provider lists.
		elif kind == "providers" and label is not None:
			first, paths = fields
			arguments.extend(str(value) for row in provider_files(int(first), paths) for value in row)
		# Asset payloads are fixture data kept separate from the probe’s source rows.
		elif kind == "asset" and label is not None:
			path, contents = fields
			assets.append((path, b"" if contents == "-" else bytes.fromhex(contents)))
		# Platform-specific C headers are compiled on the corresponding host.
		elif kind in {"native", "native-on"} and label is not None:
			host, status, *flags = ["", *fields] if kind == "native" else fields
			native = host, flags, [(int(status), [], None, b"", b"")], None, []
		# C-legal bridge declarations can be compiled without executing an intentionally mismatched native contract.
		elif kind == "native-compile" and label is not None:
			native = "", fields, [], None, []
		# A target-specific runtime typedef needs a matching native OS and architecture.
		elif kind == "native-compile-on" and label is not None:
			host, architecture, *flags = fields
			native = (host, architecture), flags, [], None, []
		# Runtime traps use the same native recipe with exact stderr.
		elif kind == "native-trap" and label is not None:
			diagnostic, *flags = fields
			native = "", flags, [(1, [], None, b"", json.loads(diagnostic).encode("utf-8"))], None, []
		# A production helper keeps exact trap identity within its public declaration.
		elif kind == "native-trap-in" and label is not None:
			file, declaration, message, *flags = fields
			diagnostic = {"file": int(file), "declaration": declaration, "message": json.loads(message)}
			native = "", flags, [(1, [], None, b"", diagnostic)], None, []
		# Native ABI rejections are checked by the host compiler before linking.
		elif kind == "native-reject" and label is not None:
			diagnostics, *flags = fields
			native = "", flags, [], json.loads(diagnostics), []
		# Compile extra source inputs before searching the runtime archive.
		elif kind == "native-source" and native is not None:
			native[4].append(payload)
		# Additional vectors may supply a display name independent of the executable.
		elif kind == "native-argv" and native is not None:
			status, argv, *display = fields
			argv0, = display or ["null"]
			argv = [value if isinstance(value, str) else bytes.fromhex(value["hex"]) for value in json.loads(argv)]
			native[2].append((int(status), argv, json.loads(argv0), b"", b""))
		# A signaled process has a portable signal name and may print host-specific diagnostics.
		elif kind == "native-signal" and native is not None:
			signum, argv = fields
			native[2].append((-signal.Signals[signum], json.loads(argv), None, b"", None))
		# A program that reports results can attach expected streams to any invocation.
		elif kind == "native-output" and native is not None:
			stdout, stderr = (json.loads(field).encode("utf-8") for field in fields)
			status, argv, argv0, _, _ = native[2][-1]
			native[2][-1] = (status, argv, argv0, stdout, stderr)
		# Keep authored source coordinates while deriving the opaque emitted byte extent.
		elif kind in {"expect-emitted", "expect-emitted-on"} and label is not None:
			if kind == "expect-emitted-on":
				platform, *fields = fields
				if platform != sys.platform:
					continue
			if len(fields) != 3:
				raise ValueError("expect-emitted requires file, start and end")
			prefix = True
			expected.append("emitted " + " ".join(fields))
		# A native behavior case may assert just the probe’s leading rows.
		elif kind in {"expect", "expect-prefix"} and label is not None:
			prefix = prefix or kind == "expect-prefix"
			expected.append(payload)
		# Provider identities keep exact graph rows with coordinates derived from supplied Wove declarations.
		elif kind == "expect-c-provider" and label is not None:
			expected.append(json.loads(payload))
		# Exact emitted widths can reflect a host-selected provider import without changing native assertions.
		elif kind == "expect-prefix-on" and label is not None:
			platform, expected_prefix = fields
			if platform == sys.platform:
				prefix = True
				expected.append(expected_prefix)
		# Source-edit probes report exact file bytes, including physical line endings.
		elif kind == "expect-file" and label is not None:
			index, path = fields
			expected.append(f"file {index} {Path(path).read_bytes().hex()}")
		else:
			raise ValueError(f"invalid graph manifest record {kind}")
	if label is not None:
		yield label, arguments, expected, prefix, native, assets, environment


# Validate the complete byte frame without inspecting its source-language payload.
def read_emission(output, label):
	header, separator, source = output.partition("\n")
	fields = header.split(" ")
	assert separator and len(fields) == 5 and fields[0] == "ok", (label, header)
	assert int(fields[1]) == len(source.encode()), (label, header)
	return fields[2:], source


# Keep native status and complete streams exact, allowing only an opted-in source span.
def check_native_result(label, result, expected, stdout, stderr):
	assert (result.returncode, result.stdout) == (expected, stdout), (label, result)
	if isinstance(stderr, dict):
		pattern = (f'file {stderr["file"]} bytes '.encode() + rb"\[([0-9]+),([0-9]+)\): runtime error: "
			+ re.escape(stderr["message"].encode()) + b"\n")
		match = re.fullmatch(pattern, result.stderr)
		assert match is not None, (label, result)
		start, end = map(int, match.groups())
		lower, upper = stderr["bounds"]
		assert lower <= start < end <= upper, (label, stderr, result)
	else:
		assert stderr is None or result.stderr == stderr, (label, result)


# Compile and run an emitted translation unit with the same compiler settings as the rest of the suite.
def check_native(probe, label, emitted, fixture_flags, executions, rejection, sources):
	_, source = read_emission(emitted, label)
	compiler = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))
	runtime = os.environ.get("WOVE_TEST_RUNTIME", "runtime/wove_runtime.c")
	# Keep generated C and executables scoped to this fixture run.
	with TemporaryDirectory(prefix="graph-", dir=Path(probe).parent) as path:
		directory = Path(path)
		generated = directory / "emitted.c"
		program = directory / "emitted"
		generated.write_text(source, encoding="utf-8")
		command = [*compiler, "-std=c11", *flags, "-I", "runtime"]
		# Match stable diagnostic text without depending on compiler-specific formatting.
		if rejection is not None:
			result = subprocess.run([*command, *fixture_flags, "-fsyntax-only", str(generated)], capture_output=True, text=True, timeout=30)
			assert result.returncode > 0 and all(text in result.stderr for text in rejection), (label, result)
			return
		# Resolve fixture definitions before searching archives, and keep library flags last.
		subprocess.run([*command, str(generated), *sources, runtime, *fixture_flags, "-o", str(program)], check=True, timeout=30)
		# Reuse the compiled fixture for every supplied argument vector.
		for expected, argv, argv0, stdout, stderr in executions:
			result = subprocess.run([program if argv0 is None else argv0, *argv],
				executable=program, capture_output=True, timeout=30)
			check_native_result(label, result, expected, stdout, stderr)


# Materialize supplied assets for emission and move them before native verification.
def run_graph(probe, arguments, assets, environment):
	context = TemporaryDirectory(prefix="assets-", dir=Path(probe).parent) if assets else nullcontext()
	with context as directory:
		paths = []
		command = [probe, *arguments]
		# Binary assets are independent of source file rows and may contain any bytes.
		for index, (virtual, contents) in enumerate(assets):
			path = Path(directory) / str(index)
			path.write_bytes(contents)
			paths.append(path)
			command.extend(("--asset", virtual, str(path)))
		env = dict(os.environ)
		# Manifest null requests an absent variable, preserving the empty-string distinction.
		for name, value in environment.items():
			# Apply the fixture selection independently of the runner's inherited environment.
			if value is None:
				env.pop(name, None)
			else:
				env[name] = value
		# Decode without universal-newline conversion so exact primary framing observes the original LF bytes.
		result = subprocess.run(command, capture_output=True, timeout=30, env=env)
		result.stdout = result.stdout.decode("utf-8")
		result.stderr = result.stderr.decode("utf-8")
		# Retained C must compile and execute with every original asset path absent.
		for path in paths:
			path.rename(path.with_suffix(".moved"))
		return result


# Locate the emission command after manifest-owned mode/target prefixes, keeping file operands as data.
def emission_capacity_position(arguments):
	command = 0
	while command < len(arguments) and arguments[command] in {"--mode", "--target"}:
		command += 2 if arguments[command] == "--mode" else 4
	if command < len(arguments) and arguments[command] == "--emit-graph" and command + 3 < len(arguments):
		return command + 3
	return None


# Key an emission by its explicit graph, source bytes, assets and environment.
def emission_key(arguments, assets, environment):
	position = emission_capacity_position(arguments)
	assert position is not None, arguments
	first = position + 1
	assert (len(arguments) - first) % 3 == 0, arguments
	# Alias rows retain their ordered identity and spelling but supply no separate source body.
	files = tuple((arguments[index + 2], None if arguments[index + 2] == "-" else Path(arguments[index + 2]).read_bytes())
		for index in range(first, len(arguments), 3))
	return tuple(arguments), tuple(assets), tuple(sorted(environment.items())), files


# Derive emission-only exact/short budgets from the same complete opaque frame.
def run_graph_with_capacity(probe, label, arguments, assets, environment, frames, native):
	position = emission_capacity_position(arguments)
	if position is None:
		return run_graph(probe, arguments, assets, environment)
	capacity = arguments[position].split()
	if len(capacity) == 1:
		assert capacity[0] not in {"exact", "short"}, (label, "missing reference budget")
		return run_graph(probe, arguments, assets, environment)
	assert len(capacity) == 2 and capacity[0] in {"exact", "short"}, (label, capacity)
	assert native is None and int(capacity[1]) > 1, (label, "capacity boundaries are emission-only")
	reference = list(arguments)
	reference[position] = str(int(capacity[1]))
	key = emission_key(reference, assets, environment)
	# A short case must follow a checked complete twin with the same inputs and budget.
	if capacity[0] == "short":
		assert key in frames, (label, "short capacity requires an earlier complete emission")
	# The original bounded budget remains a compactness check before deriving an exact fit.
	if key not in frames:
		complete = run_graph(probe, reference, assets, environment)
		assert complete.returncode == 0 and not complete.stderr, (label, complete)
		_, source = read_emission(complete.stdout, label)
		assert source and len(source.encode()) <= int(capacity[1]), label
		frames[key] = [complete.stdout, False]
	frame, checked_fit = frames[key]
	_, source = read_emission(frame, label)
	width = len(source.encode())
	assert width > 0, (label, "empty emitted payload")
	exact_arguments = list(reference)
	exact_arguments[position] = str(width)
	# An observed payload extent is an authority only when that exact buffer also succeeds.
	if not checked_fit or capacity[0] == "exact":
		exact = run_graph(probe, exact_arguments, assets, environment)
		assert exact.returncode == 0 and not exact.stderr and exact.stdout == frame, (label, exact)
		frames[key][1] = True
		if capacity[0] == "exact":
			return exact
	short_arguments = list(reference)
	short_arguments[position] = str(width - 1)
	return run_graph(probe, short_arguments, assets, environment)


# Select a single primary rejection only when its fixture explicitly disables optional context.
def primary_error_contract(expected, prefix, environment):
	if (environment.get("WOVE_TEST_DIAGNOSTIC_CONTEXT", "") is not None
		or not expected or not expected[0].startswith("error ")):
		return False
	# Focused feature errors retain one complete Source record and cannot accept trailing output.
	if (len(expected) != 1 or prefix
		or re.fullmatch(r"error [0-9]+ (?:-1|[0-9]+) [0-9]+ [0-9]+ [0-9]+ [0-9]+", expected[0]) is None):
		raise ValueError("context-disabled error requires one exact primary record without prefix matching")
	return True


# Run each supplied graph through the final-built ordinary Wove transport.
def check_manifest(probe, manifest):
	cases = list(read_cases(Path(manifest)))
	frames = {}
	boundaries = False
	# Ordinary consumers retain their original path and do not cache payloads or reread source files.
	for _, arguments, *_ in cases:
		position = emission_capacity_position(arguments)
		if position is not None:
			capacity = arguments[position].split()
			boundaries = boundaries or bool(capacity and capacity[0] in {"exact", "short"})
	# The fixture owns the graph, consumer mode, expected output, and optional native result.
	for label, arguments, expected, prefix, native, assets, environment in cases:
		expected = expand_provider_expectations(probe, arguments, expected)
		primary = primary_error_contract(expected, prefix, environment)
		# Resolve only opted-in declaration bounds before emission or native work.
		if native is not None:
			for index, (status, argv, argv0, stdout, stderr) in enumerate(native[2]):
				if isinstance(stderr, dict):
					native[2][index] = status, argv, argv0, stdout, native_trap_bounds(probe, arguments, stderr)
		run = run_graph_with_capacity(probe, label, arguments, assets, environment, frames, native) if boundaries else run_graph(probe, arguments, assets, environment)
		status = int(expected[0].startswith("error "))
		actual = run.stdout.splitlines()
		# Successful emission compares authored coordinates after validating every payload byte.
		if run.returncode == 0 and expected[0].startswith("emitted "):
			coordinates, source = read_emission(run.stdout, label)
			assert source, (label, "empty emitted payload")
			actual[0] = "emitted " + " ".join(coordinates)
		if prefix:
			actual = actual[:len(expected)]
		# Explicit primary-only fixtures require the complete LF frame, not splitlines or prefix tolerance.
		framed = not primary or run.stdout == expected[0] + "\n"
		if run.returncode != status or run.stderr or actual != expected or not framed:
			print(f"{label}: expected status {status}, got {run.returncode}", file=sys.stderr)
			print("expected:\n" + "\n".join(expected), file=sys.stderr)
			print(f"actual:\n{run.stdout}{run.stderr}", file=sys.stderr)
			return 1
		# Only checked complete frames can become an authority for a later emission-only boundary.
		position = emission_capacity_position(arguments)
		if boundaries and status == 0 and expected[0].startswith("emitted ") and position is not None:
			if arguments[position].isdecimal():
				assert len(source.encode()) <= int(arguments[position]), label
				frames[emission_key(arguments, assets, environment)] = [run.stdout, False]
		if native is not None and native[0] in ("", sys.platform, (sys.platform, platform.machine())):
			check_native(probe, label, run.stdout, *native[1:])
	return 0


# Check resolutions and scalar programs from the configured fixture manifests.
def main():
	probe, *manifests = sys.argv[1:]
	# Each manifest is independent of the runner and shares the graph probe.
	for manifest in manifests:
		status = check_manifest(probe, manifest)
		if status:
			return status
	return 0


if __name__ == "__main__":
	sys.exit(main())
