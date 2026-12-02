# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise actual naming admission using retained Wove facts, never C inspection."""

import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


PREFIX = '''(module live_name_collision
 (:copyright "Copyright (c) 2026 wove contributors")
 (:license "SPDX-License-Identifier: MIT OR Apache-2.0")
'''
DECLARATIONS = ''' (struct Store (fields (bytes ([] u8))))
 (fn helper (params) (returns i32) (body (return 42i32)))
 (fn consume (params (store Store)) (returns i32) (body (return (call helper))))
'''
ENTRY = ''' (fn main (params (argv (& ([] (& ([] u8)))))) (returns i32)
  (body {native}
   (let store (struct:new Store (bytes ([]:alloc u8 1u32))))
   (return (call consume (move store))))))
'''
NATIVE_CALL = '''(let native (call foreign))
   (if (native.not-eq 42i32) (then (return 1i32)))'''


# Retain a failing child's complete result in the assertion rather than normalizing it.
def run(directory, arguments, status=0):
	result = subprocess.run(list(map(str, arguments)), cwd=directory,
		capture_output=True, timeout=60)
	assert result.returncode == status, (arguments, result)
	assert not result.stdout, (arguments, result)
	return result


# Read declaration identities from the checked Wove tables exposed by the test driver.
def keys(directory, writer, source):
	result = subprocess.run([writer, source, "--names"], cwd=directory,
		capture_output=True, timeout=60)
	assert result.returncode == 0 and not result.stderr, result
	return {(role, name): stem for role, name, stem in
		(line.split(b"\t") for line in result.stdout.splitlines())}


# Require source diagnostics before publication, preserving the existing destination.
def reject(directory, compiler, source, symbol, human):
	# Both public emission paths must identify the original native declaration.
	for action in ("cc", "bin"):
		destination = directory / (action + ("-human" if human else "-json"))
		destination.write_bytes(b"previous output")
		arguments = [compiler, action, source, "-o", destination]
		# Jobs belongs to the native build command rather than the C-emission command.
		if action == "bin":
			arguments.extend(("--jobs", "1"))
		# Render both owned diagnostic forms from the same semantic failure.
		if human:
			arguments.append("--human")
		result = run(directory, arguments, 1)
		assert destination.read_bytes() == b"previous output"
		# Human and JSON packets retain the same registered reason.
		if human:
			assert b"102 emit.generated_name_collision" in result.stderr, result
		else:
			packet = json.loads(result.stderr)
			assert packet["code"] == 102, packet
			assert packet["reason"] == "emit.generated_name_collision", packet
			location = packet["location"]
			assert location["kind"] == "source", packet
			declaration = source.read_bytes().index(b"(fn " + symbol) + len(b"(fn ")
			assert (location["start"], location["end"]) == (declaration, declaration + len(symbol)), packet
			assert Path(location["file"]).resolve() == source.resolve(), packet


# Keep module/path identities constant while selecting an actual or absent generated role.
def write_native(source, symbol):
	name = symbol.decode("ascii")
	bridge = f''' (use c-header "./native.h" (only (as {name} foreign)))
 (bridge c-header "./native.h" (fn {name} (params) (returns i32)))
'''
	source.write_text(PREFIX + bridge + DECLARATIONS + ENTRY.format(native=NATIVE_CALL))
	source.with_name("native.h").write_text(
		"#include <stdint.h>\nstatic inline int32_t " + name + "(void) { return 42; }\n")


# Check exact collisions, absent helpers, and stable identities across source edits.
def main():
	compiler, writer = map(lambda value: str(Path(value).resolve()), sys.argv[1:])
	# A private directory gives the test a real defining path without assuming checkout placement.
	with TemporaryDirectory(prefix="naming-live-", dir=Path(writer).parent) as temporary:
		directory = Path(temporary)
		(directory / "wovec.jsonc").write_text('{"profiles":[{"name":"default"}]}\n')
		source = directory / "main.wove"
		baseline = PREFIX + DECLARATIONS + ENTRY.format(native="")
		source.write_text(baseline)
		original = keys(directory, writer, source)
		# Unrelated declarations and body-only edits do not enter existing declaration keys.
		for replacement in (
			baseline.replace(DECLARATIONS, " (struct Unrelated (fields (value u64)))\n" + DECLARATIONS),
			baseline.replace(DECLARATIONS, DECLARATIONS + " (fn unrelated (params) (returns i32) (body (return 0i32)))\n"),
			baseline.replace("(return 42i32)", "(return (i32:add 40i32 2i32))"),
		):
			source.write_text(replacement)
			changed = keys(directory, writer, source)
			assert all(changed[key] == value for key, value in original.items())
		function_symbol = b"wgf_" + original[b"f", b"helper"]
		write_native(source, function_symbol)
		assert keys(directory, writer, source)[b"f", b"helper"] == original[b"f", b"helper"]
		reject(directory, compiler, source, function_symbol, False)
		reject(directory, compiler, source, function_symbol, True)
		# A plain owning record emits take/drop without emitting heap occupancy helpers.
		unused_symbol = b"wgh_" + original[b"r", b"Store"]
		write_native(source, unused_symbol)
		program = directory / "unused-helper-prefix"
		result = run(directory, [compiler, "bin", source, "-o", program, "--jobs", "1",
			"--clear-cflags", "--cflag=-I" + str(directory), "--cflag=-O3",
			"--cflag=-fsanitize=address,undefined", "--cflag=-fno-omit-frame-pointer",
			"--cflag=-Wall", "--cflag=-Wextra", "--cflag=-Werror"])
		assert not result.stderr, result
		result = run(directory, [program], 42)
		assert not result.stderr, result
		owner_symbol = b"wgx_" + original[b"r", b"Store"]
		write_native(source, owner_symbol)
		reject(directory, compiler, source, owner_symbol, False)
	return 0


if __name__ == "__main__":
	sys.exit(main())
