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
from check_macro_modes import macro_names
from headers.shards import parse_shard


# Observe the existing runner with native members present or absent and no execution.
def inventory(compiler, fixtures, mode, platform, present, selection, batching=True):
	cases, probes = [], []
	optional = fixtures / "optional.tsv"
	macros = frozenset(name.encode() for row in manifest_rows(optional) for name in row[2].split()) if optional.is_file() else frozenset()

	# Model the real cache boundary while recording each underlying frontend query.
	@cache
	def macro_inventory(frontend, standard, header, flags=()):
		probes.append((frontend, standard, header, flags))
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

	def check_batch(installed, clang, runtime, fixture, group, definition):
		for case in group:
			check_case(installed, clang, runtime, fixture, case.project, case.header,
				case.standard, list(case.flags), **case.options())

	previous = (runner.check_case, runner.check_batch, runner.macro_inventory,
		runner.declaration_available, runner.sys, runner.batch.definitions)
	# The full and each shard represent independent driver processes and caches.
	try:
		runner.check_case = check_case
		runner.check_batch = check_batch
		runner.macro_inventory = macro_inventory
		runner.declaration_available = declaration_available
		if not batching:
			runner.batch.definitions = lambda fixture: {}
		runner.sys = SimpleNamespace(platform=platform, argv=["check_native_header.py", str(compiler),
			str(fixtures.parent), str(fixtures), mode, *map(str, selection)])
		# Only the equivalence summary belongs in this check's output.
		with redirect_stdout(io.StringIO()):
			runner.main()
	finally:
		(runner.check_case, runner.check_batch, runner.macro_inventory,
			runner.declaration_available, runner.sys, runner.batch.definitions) = previous
	return cases, probes


# Each shard retains the relative order of the original standalone invocation.
def is_subsequence(selected, complete):
	remaining = iter(complete)
	return all(any(item == candidate for candidate in remaining) for item in selected)


# Compare the union of all four workers with the full runner, including cached queries.
def check_fixture(compiler, fixtures, mode, platform, present):
	complete, probes = inventory(compiler, fixtures, mode, platform, present, ())
	unbatched, unbatched_probes = inventory(compiler, fixtures, mode, platform, present, (), batching=False)
	assert complete == unbatched and probes == unbatched_probes, (fixtures, platform, present, "batches")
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


# Exercise every registered header under both native platform branches and macro outcomes.
def main():
	fixtures = Path(sys.argv[1]).resolve()
	# Captured definition shapes preserve object, zero-argument and multi-argument markers.
	for label, definition, expected in manifest_rows(fixtures / "headers/macros.tsv"):
		assert macro_names(definition.encode()) == frozenset(name.encode() for name in json.loads(expected)), label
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
