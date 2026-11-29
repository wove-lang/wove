# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Execute fixture-defined native, grouping and exact-function proof controls."""

from dataclasses import replace
import json
import os
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import check_native_header as runner
from check import manifest_rows
from constant_result import folded_i32_results
from headers import batch


# Preserve whether an original proof or native assertion rejected the selected input.
def outcome(action):
	try:
		return {"rejected": False, "result": action()}
	except AssertionError:
		return {"rejected": True, "result": None}


# Read the typed native member inputs without embedding cases in the runner.
def members(fixtures, root):
	return {label: batch.Case(root / label, header, standard, tuple(json.loads(flags)), source,
		json.loads(diagnostic), json.loads(execute), macro, json.loads(selection))
		for label, header, standard, flags, source, diagnostic, execute, macro, selection
		in manifest_rows(fixtures / "members.tsv")}


# Check declared compatible groups and all fixture-defined boundaries without native work.
def planning(fixtures, root, selected, original):
	for label, sequence, derived, expected in manifest_rows(fixtures / "planning.tsv"):
		values = dict(original)
		for name, changes in json.loads(derived).items():
			base = values[changes.pop("from")]
			if "flags" in changes:
				changes["flags"] = tuple(changes["flags"])
			values[name] = replace(base, project=root / name, **changes)
		groups = batch.groups([values[name] for name in json.loads(sequence)], selected)
		actual = [[case.project.name for case in group] for group in groups]
		assert actual == json.loads(expected), (label, actual, expected)


# Compare native admission, fallback identity and proof counts with the fixture contract.
def native(fixtures, root, selected, original, compiler, clang, runtime):
	for label, flags, expected, individual in manifest_rows(fixtures / "native.tsv"):
		cases = [replace(case, project=root / f"{label}-{name}", flags=(*case.flags, *json.loads(flags)))
			for name, case in original.items()]
		fallback, proofs = [], []
		previous, previous_proof = runner.check_case, runner.folded_i32_results

		def observed(*args, **options):
			fallback.append(args[4].name)
			return previous(*args, **options)

		def observed_proof(*args, **options):
			proofs.append(args[2].name)
			return previous_proof(*args, **options)

		try:
			runner.check_case, runner.folded_i32_results = observed, observed_proof
			actual = outcome(lambda: runner.check_batch(compiler, clang, runtime, fixtures,
				cases, selected[cases[0].source]))
			actual.update(fallback=fallback, proofs=len(proofs))
			assert actual == json.loads(expected), (label, actual, expected)
		finally:
			runner.check_case, runner.folded_i32_results = previous, previous_proof
		if json.loads(individual):
			for case in cases:
				previous(compiler, clang, runtime, fixtures, case.project, case.header,
					case.standard, list(case.flags), **case.options())


# Compile each external proof fixture under its declared original runtime context.
def proofs(fixtures, root, clang, runtime):
	project = root / "proof"
	retained = project / ".wovec-cache/default/out/bin/main.c"
	retained.parent.mkdir(parents=True)
	for label, source, standard, flags, functions, expected in manifest_rows(fixtures / "proofs.tsv"):
		retained.write_bytes((fixtures / source).read_bytes())
		arguments = [value.replace("{runtime}", str(runtime)) for value in json.loads(flags)]
		actual = outcome(lambda: folded_i32_results(clang, runtime, project, standard,
			arguments, json.loads(functions)))
		assert actual == json.loads(expected), (label, actual, expected)


# The manifests own all members, cases, flags, grouping scenarios and proof expectations.
def main():
	compiler, runtime = (Path(value).resolve() for value in sys.argv[1:])
	fixtures = Path(__file__).with_name("constant-controls")
	clang = os.environ.get("CLANG", "clang")
	selected = batch.definitions(fixtures)
	with TemporaryDirectory(prefix="wove-constant-controls-") as directory:
		root = Path(directory)
		installed = root / compiler.name
		shutil.copy2(compiler, installed)
		original = members(fixtures, root)
		planning(fixtures, root, selected, original)
		native(fixtures, root, selected, original, installed, clang, runtime)
		proofs(fixtures, root, clang, runtime)
	print("constant batch manifests: native admission/fallback, grouping and exact-function proof controls passed")


if __name__ == "__main__":
	main()
