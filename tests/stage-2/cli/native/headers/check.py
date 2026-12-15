# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare actual runner expansion, outcomes and macro-cache work across shards."""

from collections import Counter
from contextlib import redirect_stdout
from functools import cache
import io
import json
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import check_native_header as runner
from check import manifest_rows
from headers.shards import parse_shard


# Observe the existing runner with native members present or absent and no execution.
def inventory(compiler, fixtures, mode, platform, present, selection):
	cases, probes = [], []
	optional = fixtures / "optional.tsv"
	macros = frozenset(name.encode() for row in manifest_rows(optional) for name in row[2].split()) if optional.is_file() else frozenset()

	# Model the real cache boundary while recording each underlying frontend query.
	@cache
	def macro_inventory(frontend, standard, header, flags=(), names=()):
		probes.append((frontend, standard, header, flags, names))
		return macros if present else frozenset()

	# Function availability has its own cached native query and shard owner.
	@cache
	def declaration_available(frontend, standard, header, name, flags=()):
		probes.append((frontend, standard, header, name, flags))
		return present

	# Retain every input that controls compilation, diagnostics or grouped runtime outcomes.
	def check_case(installed, clang, runtime, fixture, project, header, standard, flags, **options):
		libraries = fixture / "ldlibs.tsv"
		cases.append(json.dumps({"project": project.name, "header": header,
			"standard": standard, "flags": flags, "outcomes": options,
			"libraries": libraries.read_text() if libraries.is_file() else None}, sort_keys=True))

	previous = (runner.check_case, runner.macro_inventory,
		runner.declaration_available, runner.sys)
	# The full and each shard represent independent driver processes and caches.
	try:
		runner.check_case = check_case
		runner.macro_inventory = macro_inventory
		runner.declaration_available = declaration_available
		runner.sys = SimpleNamespace(platform=platform, argv=["check_native_header.py", str(compiler),
			str(fixtures.parent), str(fixtures), mode, *map(str, selection)])
		# Only the equivalence summary belongs in this check's output.
		with redirect_stdout(io.StringIO()):
			runner.main()
	finally:
		(runner.check_case, runner.macro_inventory,
			runner.declaration_available, runner.sys) = previous
	return cases, probes


# Each shard retains the relative order of the original standalone invocation.
def is_subsequence(selected, complete):
	remaining = iter(complete)
	return all(any(item == candidate for candidate in remaining) for item in selected)


# Compare the union of all four workers with the full runner, including cached queries.
def check_fixture(compiler, fixtures, mode, platform, present):
	complete, probes = inventory(compiler, fixtures, mode, platform, present, ())
	serial, serial_probes = inventory(compiler, fixtures, mode, platform, present, (0, 1))
	assert complete == serial and probes == serial_probes, (fixtures, platform, present, "serial")
	sharded, shard_probes = [], []
	# Runtime outcome lists stay inside one check_case call and are compared in full.
	for index in range(4):
		selected, queries = inventory(compiler, fixtures, mode, platform, present, (index, 4))
		assert is_subsequence(selected, complete), (fixtures, index, "order")
		sharded.extend(selected)
		shard_probes.extend(queries)
	assert Counter(sharded) == Counter(complete), (fixtures, platform, present, "cases/outcomes")
	assert Counter(shard_probes) == Counter(probes), (fixtures, platform, present, "macro-cache")
	return len(complete), len(probes)


# Verify that a selected optional declaration uses just its requested native context.
def check_optional_context(compiler, root):
	fixture = root / "selected"
	fixture.mkdir()
	manifest = fixture / "cases.tsv"
	prefix = "bundled\t<sample.h>\t-\t[]\t"
	(fixture / "optional.tsv").write_text("bundled\tsample.h\t&sample\tprobe.wove\t-\trun\n")
	(fixture / "profile-cases.tsv").write_text("linux\tiso\tbundled\tcontrol\tcontrol.wove\t[]\t-\t-\t[]\tcheck\t[\"c17\"]\n")
	manifest.write_text(prefix + "extensions\tc23\n")
	flags = json.loads(dict(manifest_rows(root / "header-profiles.tsv"))["extensions"])
	# Availability affects only the optional call, leaving the independent ISO control intact.
	for present in (False, True):
		cases, probes = inventory(compiler, fixture, "run", "linux", present, ())
		assert [(probe[1], probe[-1]) for probe in probes] == [("c23", tuple(flags))], probes
		selected = [(c["standard"], c["outcomes"]["source"]) for c in map(json.loads, cases)]
		expected = [("c17", "control.wove")]
		if present:
			expected.append(("c23", "probe.wove"))
		assert selected == expected, selected
	# A typo must fail even when the member would be absent.
	for selection in ("extensons\tc23", "extensions\tc32"):
		manifest.write_text(prefix + selection + "\n")
		try:
			inventory(compiler, fixture, "run", "linux", False, ())
		except ValueError as error:
			assert "invalid optional context" in str(error), error
			continue
		raise AssertionError(selection)


# Exercise every registered header under both native platform branches and macro outcomes.
def main():
	fixtures = Path(sys.argv[1]).resolve()
	targets = list(manifest_rows(fixtures / "headers/targets.tsv"))
	assert len({name for name, _ in targets}) == len(targets)
	assert all(mode in ("ir", "run") for _, mode in targets)
	# Rejected shard coordinates cannot produce a successful partial inventory.
	for arguments in (("0",), ("-1", "4"), ("4", "4"), ("0", "0"), ("x", "4")):
		try:
			parse_shard(arguments)
		except ValueError:
			continue
		raise AssertionError(arguments)
	case_count, probe_count = 0, 0
	with TemporaryDirectory(prefix="wove-header-inventory-") as directory:
		stage = Path(directory)
		compiler = stage / "compiler"
		compiler.write_text("inventory only; check_case is observed, not executed\n")
		# Real fixture tables supply every source, option, diagnostic and runtime outcome.
		for platform in ("linux", "darwin"):
			for present in (False, True):
				for name, mode in targets:
					cases, probes = check_fixture(compiler, fixtures / name, mode, platform, present)
					case_count += cases
					probe_count += probes
		# A label alias with identical flags must not duplicate native macro discovery.
		alias_root = stage / "aliases"
		alias_root.mkdir()
		shutil.copyfile(fixtures / "header-profiles.tsv", alias_root / "header-profiles.tsv")
		check_optional_context(compiler, alias_root)
		shutil.copytree(fixtures / "stdlib", alias_root / "stdlib")
		_, flags = next(manifest_rows(fixtures / "header-profiles.tsv"))
		with (alias_root / "stdlib/extra-profiles.tsv").open("a") as stream:
			stream.write("cache-alias\t" + flags + "\n")
		# The actual runner must retain cache ownership even when labels differ.
		for platform in ("linux", "darwin"):
			for present in (False, True):
				check_fixture(compiler, alias_root / "stdlib", "run", platform, present)
	print(f"{len(targets)} header groups: {case_count} cases/outcomes and {probe_count} native queries "
		"preserved across four shards, both platforms and present/absent controls")


if __name__ == "__main__":
	main()
