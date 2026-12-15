# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Pass standalone fixture inputs to the Wove source probe."""

from argparse import ArgumentParser
import os
import platform
import subprocess
import sys
from pathlib import Path

from inputs import bundled_provider_inputs, collect_inputs
from environment import CompileTimeEnvironment
from make_deps import write_make_deps
from syntax import SourceError


# Select the fixed POSIX record view and cfg branches for the compiler's build host.
def native_target():
	os_name = "macos" if sys.platform == "darwin" else sys.platform
	machine = platform.machine()
	arch = {"arm64": "aarch64", "amd64": "x86_64"}.get(machine, machine)
	return os_name, arch, "-"


# Supply the ordered fixture sources and assets to the native emitter.
def probe_graph(probe, paths, assets, command, environment):
	identities = {}
	files = []
	# Preserve each reached spelling while sharing one source row per physical file.
	for name, source in paths.items():
		info = Path(source).stat()
		identity = identities.setdefault((info.st_dev, info.st_ino), len(files))
		files.append((identity, "/" + name.lstrip("/"), source))
	rows = [str(field) for entry in files for field in entry]
	capacity = max(4194304, 4 * sum(Path(source).stat().st_size for _, _, source in files))
	invocation = [probe, "--mode", "native", "--target", *native_target(), command,
		"0", "auto:8192", str(capacity), *rows]
	# Give assets the virtual paths their Wove embeds resolve against.
	for virtual, asset in assets.items():
		invocation.extend(("--asset", virtual, asset))
	result = subprocess.run(invocation, capture_output=True, env=environment)
	header, separator, source = result.stdout.partition(b"\n")
	# Keep a graph failure at its repository-relative source path.
	if result.returncode or not separator or not header.startswith(b"ok "):
		fields = header.split()
		# Graph-wide failures use the entry when there is no defining file.
		if len(fields) >= 3 and fields[0] == b"error":
			file = int(fields[2])
			print(files[file if 0 <= file < len(files) else 0][2], header.decode(), file=sys.stderr)
		else:
			sys.stderr.buffer.write(result.stderr or result.stdout)
		return None
	return source


# Load only paths selected by the checked Wove plan, resolving their physical files beside the reached source.
def requested_inputs(data, paths, environment):
	files = list(paths.items())
	assets = {}
	records = iter(data.split(b"\0")[:-1])
	# The compiler frames exact bytes, so filenames may contain whitespace or non-UTF-8 bytes.
	for record in records:
		# Environment rows name dependency keys; file rows carry a reached owner and exact path bytes.
		if record.startswith(b"E"):
			environment.read(record[1:].decode("utf-8"))
		elif record.startswith(b"F"):
			name, owner = files[int(record[1:])]
			request = os.fsdecode(next(records))
			physical = os.path.normpath(Path(owner).parent / request)
			virtual_owner = "/" + name.lstrip("/")
			virtual = os.path.normpath(Path(virtual_owner).parent / request)
			# The native emitter diagnoses an unavailable active path at its original operand.
			if Path(physical).is_file():
				assets[virtual] = physical
		else:
			raise ValueError("invalid compile-time input record")
	return assets


# Supply the requested fixture and the same bundled bridge inventory used by the compiler.
def fixture_inputs(root, entry):
	aliases = {}
	sources, _, needs_bundle = collect_inputs(root, [entry], allow_missing_imports=True, aliases=aliases)
	bundle = {}
	# Pure Wove fixtures need no C bridge providers.
	if needs_bundle:
		bundle, providers = bundled_provider_inputs(root)
		bundled_sources, _, _ = collect_inputs(root, providers, allow_missing_imports=True, aliases=aliases)
		sources.update(bundled_sources)
	# Directory aliases are lookup rows only. Make tracks the actual selected entry files.
	paths = {source: source for source in sources}
	paths.update((name, source) for name, source in aliases.items() if source in sources)
	dependencies = dict.fromkeys(name for name in paths if not name.endswith("/"))
	return paths, {**dependencies, **bundle}


# Emit one native fixture from its entry and record the successful input set for Make.
def main():
	parser = ArgumentParser(description=__doc__)
	parser.add_argument("probe")
	parser.add_argument("--private-helpers", action="store_true")
	parser.add_argument("--make-deps", required=True)
	parser.add_argument("entry")
	args = parser.parse_args()
	# Propagate the native emitter's source diagnostics without publishing failed dependencies.
	try:
		snapshot = dict(os.environ)
		environment = CompileTimeEnvironment({name: os.fsencode(value) for name, value in snapshot.items()})
		sources, dependencies = fixture_inputs(Path("."), args.entry)
		requests = probe_graph(args.probe, sources, {}, "--graph-inputs", snapshot)
		# A rejected plan cannot authorize file reads or replace a previous dependency inventory.
		if requests is None:
			return 1
		assets = requested_inputs(requests, sources, environment)
		command = "--emit-private-graph" if args.private_helpers else "--emit-graph"
		output = probe_graph(args.probe, sources, assets, command, snapshot)
		# Make stages the C and dependencies until the complete invocation has succeeded.
		# Publish dependencies only alongside a complete native translation.
		if output is None:
			return 1
		write_make_deps(args.make_deps, {**dependencies, **dict.fromkeys(assets.values())}, environment.dependencies)
		sys.stdout.buffer.write(output)
		return 0
	except SourceError as error:
		print(f"{error.filename or args.entry}:{error.line}", file=sys.stderr)
	except (OSError, UnicodeError) as error:
		print(error, file=sys.stderr)
	return 1


# Emit a standalone fixture when invoked by its Make recipe.
if __name__ == "__main__":
	sys.exit(main())
