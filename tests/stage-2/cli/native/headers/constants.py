# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Native admission, per-member LLVM proof and conservative fallback controls."""

from dataclasses import replace
import os
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import check_native_header as runner
from constant_result import folded_i32_results
from headers import batch


# A rejected batch must run the original individual path, which must also reject this input.
def rejected(action):
	try:
		action()
	except AssertionError:
		return
	raise AssertionError("invalid constant proof accepted")


# Keep incompatibilities and negative cases out of a shared native compilation.
def planning(root, definition):
	first = batch.Case(root / "first", "./user.h", "c11", (), "positive.wove", None, False, "FIRST", None)
	second = replace(first, project=root / "second", macro="SECOND")
	selected = {first.source: definition}
	assert list(batch.groups([first, second], selected)) == [[first, second]]
	for changed in (replace(second, header="<other.h>"), replace(second, standard="c23"),
			replace(second, flags=("-DOTHER",)), replace(second, source="other.wove"),
			replace(second, unavailable="missing"), replace(second, execute=True),
			replace(second, selection="SECOND"), replace(second, macro="FIRST SECOND")):
		assert list(batch.groups([first, changed, second], selected)) == [[first], [changed], [second]]
	return first, second


# Retain native linking, exact optimizer context and each separately observable member.
def main():
	compiler, runtime = (Path(value).resolve() for value in sys.argv[1:])
	fixtures = Path(__file__).with_name("constant-controls")
	clang = os.environ.get("CLANG", "clang")
	definition = batch.Definition("batch.wove", "fixture_value", ("fixture_value",))
	with TemporaryDirectory(prefix="wove-constant-controls-") as directory:
		root = Path(directory)
		installed = root / compiler.name
		shutil.copy2(compiler, installed)
		first, second = planning(root, definition)
		assert runner.check_batch(installed, clang, runtime, fixtures, [first, second], definition)
		for case in (first, second):
			runner.check_case(installed, clang, runtime, fixtures, case.project, case.header,
				case.standard, list(case.flags), **case.options())
		for name in ("WRONG", "NONCONSTANT", "BUILD", "LINK"):
			cases = [replace(case, project=root / f"{name}-{index}", flags=(f"-DCONTROL_{name}",))
				for index, case in enumerate((first, second))]
			fallback = []
			proofs = []
			previous = runner.check_case
			previous_proof = runner.folded_i32_results

			def observed(*args, **options):
				fallback.append(args[4].name)
				return previous(*args, **options)

			def observed_proof(*args, **options):
				proofs.append(args[2].name)
				return previous_proof(*args, **options)

			try:
				runner.check_case = observed
				runner.folded_i32_results = observed_proof
				rejected(lambda: runner.check_batch(installed, clang, runtime, fixtures, cases, definition))
				assert fallback == [cases[0].project.name], (name, fallback)
				assert len(proofs) == (0 if name in ("BUILD", "LINK") else 1), (name, proofs)
			finally:
				runner.check_case = previous
				runner.folded_i32_results = previous_proof
		proof = root / "proof"
		retained = proof / ".wovec-cache/default/out/bin/main.c"
		retained.parent.mkdir(parents=True)
		flags = ["-include", str(runtime / "wove_runtime.c")]
		retained.write_bytes((fixtures / "proof.c").read_bytes())
		values = folded_i32_results(clang, runtime, proof, "c11", flags, ("main", "correct", "wrong"))
		assert values == {"main": 42, "correct": 42, "wrong": 41}, values
		rejected(lambda: folded_i32_results(clang, runtime, proof, "c11", flags, ("main", "nonconstant")))
		rejected(lambda: folded_i32_results(clang, runtime, proof, "c11", flags, ("main", "missing")))
		for source in ("context.c", "constant-p.c"):
			retained.write_bytes((fixtures / source).read_bytes())
			assert folded_i32_results(clang, runtime, proof, "c11", flags, ("main",)) == {"main": 41}, source
	print("constant batches: positive, wrong, nonconstant, native build/link, context and member-proof controls passed")


if __name__ == "__main__":
	main()
