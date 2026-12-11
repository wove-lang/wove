#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Record the native driver invocation and optionally fail after writing its stage."""

import json
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys


# Resolve data-declared filesystem operations against complete native argv words.
def selected_path(rule, arguments):
	# Parent substitution names only the exact fixture-owned debug namespace under a real cache directory.
	if 'owned' in rule:
		assert set(rule) <= {'owned', 'suffix'} and rule['owned'] == '.wovec-cache/debug', rule
		suffix = rule.get('suffix', '')
		assert suffix in ('', '.parked'), rule
		root = Path.cwd().resolve()
		cache = root / '.wovec-cache'
		assert not cache.is_symlink() and cache.is_dir() and cache.resolve() == cache, cache
		return cache / ('debug' + suffix)
	path = Path(arguments[arguments.index(rule['after']) + 1])
	for _ in range(rule.get('parents', 0)):
		path = path.parent
	if 'rebase' in rule:
		path = Path(rule['rebase']) / path.name
	if 'append' in rule:
		path = path / rule['append']
	if 'suffix' in rule:
		path = Path(str(path) + rule['suffix'])
	return path


# Apply external host operations only after a real successful native invocation.
def after_success(specification, arguments):
	for operation in specification.get('operations', []):
		path = selected_path(operation['path'], arguments)
		# The one owned-namespace mutation cannot replace existing parked data or follow a target outside this project.
		if 'owned' in operation['path']:
			assert path == Path.cwd().resolve() / '.wovec-cache/debug', path
			assert operation['action'] in ('move', 'symlink'), operation
			# Moving requires the original real directory and an absent sibling destination.
			if operation['action'] == 'move':
				assert operation['to'] == {'owned': '.wovec-cache/debug', 'suffix': '.parked'}, operation
				target = selected_path(operation['to'], arguments)
				assert not path.is_symlink() and path.is_dir(), path
				assert not target.exists() and not target.is_symlink(), target
			# Substitution requires the vacated debug name and the fixture's real outside-sentinel directory.
			else:
				assert operation['target'] == 'outside', operation
				target = Path.cwd().resolve() / 'outside'
				assert not path.exists() and not path.is_symlink(), path
				assert not target.is_symlink() and target.is_dir() and target.resolve() == target, target
		if operation['action'] == 'remove':
			path.unlink()
		elif operation['action'] == 'move':
			path.rename(selected_path(operation['to'], arguments))
		elif operation['action'] == 'mkdir':
			path.mkdir(parents=operation.get('parents', False))
		elif operation['action'] == 'symlink':
			path.symlink_to(str(Path.cwd() / operation['target']))
		else:
			raise ValueError(operation)


# Delegate to Clang after applying the fixture toolchain's spelling aliases.
def run_clang(arguments):
	clang = json.loads(os.environ["WOVE_REAL_CLANG"])
	mutation = json.loads(os.environ.get("WOVE_CLANG_ARGUMENT_SUFFIX", "{}"))
	# External host recipes may suppress a declared suffix at one complete-word command boundary.
	if mutation and all(word in arguments for word in mutation.get("when_all", [])):
		suffix = mutation["drop"]
		assert suffix and arguments[-len(suffix):] == suffix
		arguments = arguments[:-len(suffix)]
	aliases = json.loads(os.environ.get("WOVE_CLANG_TEST_ALIASES", "{}"))
	arguments = [aliases.get(argument, argument) for argument in arguments]
	post = os.environ.get("WOVE_CLANG_AFTER_SUCCESS", "{}")
	if post.startswith('@'):
		post = '\n'.join(line for line in Path(post[1:]).read_text().splitlines() if not line.startswith('//'))
	post = json.loads(post)
	selected = bool(post) and all(word in arguments for word in post.get('when_all', []))
	# A data-selected occurrence counts matching whole argv words in the existing journal.
	if selected and 'occurrence' in post:
		calls = [json.loads(line) for line in Path(os.environ['WOVE_CLANG_LOG']).read_text().splitlines()]
		selected = sum(all(word in call for word in post.get('when_all', [])) for call in calls) == post['occurrence']
	read_only = os.environ.get("WOVE_CLANG_LIBRARY_READ_ONLY") == "1" and "-o" in arguments and "-c" not in arguments and any(flag in arguments for flag in ("-shared", "-dynamiclib"))
	if selected or read_only:
		result = subprocess.run([*clang, *arguments])
		if result.returncode == 0:
			if read_only:
				output = Path(arguments[arguments.index("-o") + 1])
				output.chmod(output.stat().st_mode & ~0o111)
			if selected:
				after_success(post, arguments)
				result.returncode = post.get('status', result.returncode)
		raise SystemExit(result.returncode)
	os.execvp(clang[0], [*clang, *arguments])


# Record exactly what the launcher supplies before delegating to the test toolchain.
def main():
	arguments = sys.argv[1:]
	# An append records every launch, so retries or duplicate invocations fail the case.
	with Path(os.environ["WOVE_CLANG_LOG"]).open("a", encoding="utf-8") as log:
		log.write(json.dumps(arguments) + "\n")
	# Portable cross-target header fixtures record their normalized host frontend too.
	if arguments[:1] == ["-cc1"] and os.environ.get("WOVE_CLANG_HOST_AST") == "1":
		from frontend_probe import run_frontend
		run_frontend(arguments, Path(__file__).resolve().parent)
	# Target selection still uses the requested target; only the portable consumer probe uses the host SDK.
	if "-###" in arguments:
		# A target-observation fixture can return exact malformed, failed, or bounded-output evidence.
		if "WOVE_CLANG_TARGET_STATUS" in os.environ or "WOVE_CLANG_TARGET_OUTPUT" in os.environ:
			sys.stdout.write(os.environ.get("WOVE_CLANG_TARGET_OUTPUT", "") * int(os.environ.get("WOVE_CLANG_TARGET_REPEAT", "1")))
			return int(os.environ.get("WOVE_CLANG_TARGET_STATUS", "0"))
		if "c++" in arguments and os.environ.get("WOVE_CLANG_HOST_AST") == "1":
			from frontend_probe import record_frontend
			return record_frontend([arg for arg in arguments if not arg.startswith("--target=")],
				json.loads(os.environ["WOVE_REAL_CLANG"]), Path(__file__), Path(__file__).resolve().parent)
		run_clang(arguments)
	# Scalar classification remains independent of fixture-controlled declaration captures.
	if any(arg.startswith("-ast-dump-filter=wvpr_native_scalar_types_") for arg in arguments):
		run_clang(arguments)
	# A header query can synthesize a capture or fail before producing one.
	for flag, kind in (("-ast-dump=json", "AST"),):
		status = f"WOVE_CLANG_{kind}_STATUS"
		output = f"WOVE_CLANG_{kind}_OUTPUT"
		# Only replace the query that the fixture configured.
		if flag in arguments and (status in os.environ or output in os.environ):
			sys.stdout.write(os.environ.get(output, ""))
			return int(os.environ.get(status, "0"))
	# Cross-target link fixtures check portable public headers with the real host SDK.
	if "-ast-dump=json" in arguments and os.environ.get("WOVE_CLANG_HOST_AST") == "1":
		run_clang([argument for argument in arguments if not argument.startswith("--target=")])
	# Retain opaque per-child receipts for every manifest-owned prepared input before cleanup.
	if "WOVE_CLANG_CAPTURE_UNIT" in os.environ and "-I" in arguments:
		manifest = Path(arguments[arguments.index("-I") + 1]) / "modules.json"
		if manifest.is_file():
			document = json.loads(manifest.read_text())
			receipt = {row["name"]: hashlib.sha256((manifest.parent / row["name"]).read_bytes()).hexdigest()
				for row in document["files"]}
			Path(os.environ["WOVE_CLANG_CAPTURE_UNIT"] + "." + str(os.getpid()) + ".json").write_text(json.dumps(receipt))
	# A fixture can replace the tool with a staged-output and status probe.
	if "WOVE_CLANG_STATUS" in os.environ:
		if "-c" in arguments and "-o" not in arguments:
			manifest = Path(arguments[arguments.index("-I") + 1]) / "modules.json"
			for row in json.loads(manifest.read_text())["files"]:
				if row["input"] and str(manifest.parent / row["name"]) in arguments:
					(manifest.parent / row["object"]).write_bytes(b"partial native object")
			output = manifest.parent / next(row["object"] for row in json.loads(manifest.read_text())["files"] if row["input"])
		else:
			output = Path(arguments[arguments.index("-o") + 1])
		# The output entry may be a relative symlink to a real executable in the stage.
		if "WOVE_CLANG_OUTPUT_DIRECTORY" in os.environ:
			output.mkdir()
		elif "WOVE_CLANG_LINK_TARGET" in os.environ:
			executable = output.with_suffix(".real")
			shutil.copyfile(os.environ["WOVE_CLANG_LINK_TARGET"], executable)
			executable.chmod(0o700)
			output.symlink_to(executable.name)
		else:
			output.write_bytes(b"partial native output")
			# Only an explicit fixture option makes the simulated output usable.
			if os.environ.get("WOVE_CLANG_EXECUTABLE") == "1":
				output.chmod(0o700)
		# Only an explicitly requested frontend graph reports the fixture dependency; links keep ordinary stdout.
		if "WOVE_CLANG_DEPENDENCY" in os.environ and "-dependency-dot" in arguments:
			dependency = json.dumps(str(Path(arguments[arguments.index("-I") + 1]) / os.environ["WOVE_CLANG_DEPENDENCY"]))
			sys.stdout.write(f'digraph "dependencies" {{\n  header_0 [ shape="box", label={dependency}];\n}}\n')
		# Compile-side fixture output cannot impersonate a successful link's symbol bundle.
		if os.environ.get("WOVE_CLANG_PRECREATE_BUNDLE") == "1" and "-c" in arguments:
			native = Path(arguments[arguments.index("-I") + 1])
			bundle = (native.parent if (native / "modules.json").exists() else native) / "program.dSYM"
			(bundle / "Contents/Resources/DWARF").mkdir(parents=True, exist_ok=True)
			(bundle / "Contents/Resources/DWARF/program").write_bytes(b"not link output")
			(bundle / "Contents/Info.plist").write_bytes(b"not link output")
		status = int(os.environ["WOVE_CLANG_STATUS"])
		# Record completion only after this selected fault produced its partial native output.
		if status and "WOVE_CLANG_FAILURE_LOG" in os.environ:
			with Path(os.environ["WOVE_CLANG_FAILURE_LOG"]).open("a", encoding="utf-8") as log:
				log.write(json.dumps({"arguments": arguments, "status": status}) + "\n")
		return status
	# A case can expect forwarded tool stdout while verifying the program's streams separately.
	if "WOVE_CLANG_STDOUT" in os.environ:
		sys.stdout.write(os.environ["WOVE_CLANG_STDOUT"])
		sys.stdout.flush()
	run_clang(arguments)


if __name__ == "__main__":
	sys.exit(main())
