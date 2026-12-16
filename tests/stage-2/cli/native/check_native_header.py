# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from itertools import product
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check import check_phase, diagnostic_expectation, manifest_rows, run_program
from check_macro_modes import declaration_available, macro_inventory
from headers.shards import STANDARDS, context_owners, parse_shard


# Stage the shared fixture and give cc and bin the same C mode and feature flags.
def stage_project(fixtures, project, header, source, standard, flags, macro=None, selection=None, library=False):
	project.mkdir()
	# Both bridge origins read the same native header through distinct import keys.
	for name in ("project.wove", "oracle.h", "user.h"):
		shutil.copy2(fixtures / name, project / name)
	assets = fixtures / "assets.tsv"
	# Explicit shared test assets keep representation helpers in one focused module.
	if assets.is_file():
		# Asset paths are fixture-relative declarations, without inspecting native source.
		for name, relative in manifest_rows(assets):
			shutil.copy2(fixtures / relative, project / name)
	template = (fixtures / source).read_text()
	# Selection cases substitute one explicit Wove import for the diagnostic.
	if selection is not None:
		template = template.replace("TEST_SELECTOR", selection)
	# A parameterized optional fixture uses the manifest's native name in Wove and C.
	if macro is not None:
		template = template.replace("TEST_MEMBER", macro)
		oracle = project / "oracle.h"
		oracle.write_text(oracle.read_text().replace("TEST_MEMBER", macro))
	(project / "main.wove").write_text(template.replace("TEST_HEADER", header))
	build = {"cflags": [*flags, "-std=" + standard]}
	libraries = fixtures / "ldlibs.tsv"
	# Header-local library dependencies apply only to linking, not native probes.
	if libraries.is_file():
		build["ldlibs"] = [row[0] for row in manifest_rows(libraries)
			if len(row) == 1 or sys.platform in row[1:]]
	links = fixtures / "links.tsv"
	# Header-local native sources use the ordinary public link-file profile setting.
	if links.is_file():
		build["links"] = [row[0] for row in manifest_rows(links)]
	# Header shards own parallelism; keep each staged native build to one compiler child.
	config = {"profiles": [{"name": "default", "jobs": 1, "build": {"default": build}}]}
	# Native consumers exercise Wove exports through the ordinary public library entry profile.
	if library:
		config["profiles"][0]["entry"] = {"lib": {"main.wove": None}}
	(project / "wovec.jsonc").write_text(json.dumps(config))


# Verify values through the fixture result or check the original diagnostic.
def check_case(compiler, clang, runtime, fixtures, project, header, standard, flags, *,
		source="probe.wove", unavailable=None, execute=False, macro=None, native_error=None, selection=None, runs=None,
		check_only=False, library=False):
	flags = [*flags, "-I.", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]
	stage_project(fixtures, project, header, source, standard, flags, macro, selection, library)
	env = {**os.environ, "CLANG": clang}
	# Check header admission independently of the runtime's deployment requirements.
	if unavailable == "[]" or unavailable == []:
		unavailable = None
		check_only = True
	if unavailable is not None or check_only:
		result = subprocess.run([compiler, "check", "main.wove"],
			cwd=project, env=env, capture_output=True, timeout=30)
		expected = {"exit": 1 if unavailable is not None else 0}
		diagnostic = unavailable if unavailable is not None else "-"
		# Native tool failures keep their explicit stream contract beside ordinary Wove diagnostics.
		if unavailable is not None:
			contract = json.loads(unavailable) if isinstance(unavailable, str) else unavailable
			# A phase expectation can require Clang text and the exact trailing Wove tool diagnostic.
			if isinstance(contract, dict) and "exit" in contract:
				expected, diagnostic = contract, "-"
		# Resolve focused primary byte anchors against this origin's staged Wove source.
		diagnostic = diagnostic_expectation(diagnostic, project, compiler, {})
		check_phase(project.name, "check", result, expected, fixtures, diagnostic)
		return
	artifact = "out-library.dylib" if sys.platform == "darwin" else "out-library.so"
	result = subprocess.run([compiler, "build", "main.wove", "-o", artifact if library else "out"],
		cwd=project, env=env, capture_output=True, timeout=30)
	# Native failures preserve Clang's stream contract and leave no executable.
	if native_error is not None:
		# Structured expectations use the same exit/stream checks as other native phases.
		if native_error.startswith("{"):
			check_phase(project.name, "compile", result, json.loads(native_error), fixtures)
		else:
			assert result.returncode == 1 and native_error.encode() in result.stderr, (project.name, result.stderr)
		assert not (project / "out").exists(), project
		return
	assert result.returncode == 0, (project.name, result.stderr)
	# Compile the independent C consumer in precisely the same native mode and feature/sanitizer context.
	if library:
		result = subprocess.run([clang, "-std=" + standard, *flags, "consumer.c",
			str(project / artifact), "-Wl,-rpath," + str(project), "-o", "out"],
			cwd=project, env=env, capture_output=True, timeout=30)
		check_phase(project.name, "native-consumer", result, {"exit": 0}, fixtures)
	# The selected profile can reuse one executable for several runtime outcomes.
	if execute or runs is not None:
		expected_runs = [{"exit": 42}] if runs is None else runs
		# Check each invocation against its original result and diagnostics.
		for expected in expected_runs:
			run_program(project, project / "out", project.name, fixtures, expected)
		return
	# Host fixtures compare through their real executable, without inspecting generated C or LLVM IR.
	run_program(project, project / "out", project.name, fixtures, {"exit": 42})


# Attach declared extra runs to the automatic probe while retaining its default execution.
def probe_runs(cases, profile_cases):
	origins = {row[0] for row in cases if len(row) == 2}
	result = {}
	# Base extensions must preserve the automatic probe's complete compilation inputs.
	for row in profile_cases:
		if len(row) < 10 or row[9] != "base":
			continue
		platform, profile, origin, label, source, extra, selection, diagnostic = row[:8]
		if origin not in origins or source != "probe.wove" or json.loads(extra) or selection != "-" or diagnostic != "-":
			raise ValueError(f"{label}: base runs require an unchanged automatic probe")
		runs = json.loads(row[8])
		if not isinstance(runs, list):
			raise ValueError(f"{label}: base runs must be a list")
		standards = json.loads(row[10]) if len(row) > 10 else STANDARDS
		# Each standard retains its independent public build and feature context.
		for standard in standards:
			key = platform, profile, origin, standard
			if standard not in STANDARDS or key in result:
				raise ValueError(f"{label}: invalid or duplicate base run context {key}")
			result[key] = [{"exit": 42}, *runs]
	return result


# Run both fixture origins under all selected standard and feature profiles.
def main():
	compiler, runtime, fixtures = (Path(value).resolve() for value in sys.argv[1:4])
	execute = sys.argv[4] == "run"
	shard, shard_count = parse_shard(sys.argv[5:])
	clang = os.environ.get("CLANG", "clang")
	cases = list(manifest_rows(fixtures / "cases.tsv"))
	optional = fixtures / "optional.tsv"
	optional_cases = list(manifest_rows(optional)) if optional.is_file() else []
	field_manifest = fixtures / "field-cases.tsv"
	field_cases = list(manifest_rows(field_manifest)) if field_manifest.is_file() else []
	profile_manifest = fixtures / "profile-cases.tsv"
	profile_cases = list(manifest_rows(profile_manifest)) if profile_manifest.is_file() else []
	base_runs = probe_runs(cases, profile_cases)
	profiles = [(label, json.loads(flags))
		for label, flags in manifest_rows(fixtures.parent / "header-profiles.tsv")]
	extra_profiles = fixtures / "extra-profiles.tsv"
	# Add profiles specific to one header without changing the shared baseline.
	if extra_profiles.is_file():
		profiles.extend((label, json.loads(flags)) for label, flags in manifest_rows(extra_profiles))
	# Validate optional contexts even on shards and platforms that omit this origin.
	contexts = {(label, standard) for label, _ in profiles for standard in STANDARDS}
	for case in cases:
		# Only profile-driven origins reach the optional rows with an explicit variant.
		if case[4:] and (case[2] != "-" or tuple(case[4:]) not in contexts):
			raise ValueError(f"{fixtures}/cases.tsv: invalid optional context for {case[0]}: {case[4:]}")
	owners = context_owners(profiles, shard_count)
	# Move the compiler and every project outside the source checkout.
	with TemporaryDirectory(prefix=f"wove-{fixtures.name}-") as directory:
		stage = Path(directory)
		installed = stage / compiler.name
		shutil.copy2(compiler, installed)
		# Hold each origin to the same C flags and shared native oracle.
		for case, standard, (profile, flags) in product(cases, STANDARDS, profiles):
			# Keep both origins and every related outcome with their macro-inventory context.
			if owners[standard, tuple(flags)] != shard:
				continue
			origin, header, *variant = case[:4]
			# A provider can have a different defining public header on each platform.
			if header.startswith("{"):
				header = json.loads(header).get(sys.platform)
				# Missing map entries exclude that origin on this platform.
				if header is None:
					continue
			project = stage / f"{origin}-{standard}-{profile}"
			# A separate fixture can provide C flags for an exact native control.
			if variant:
				source, extra_flags = variant
				# Explicit profile-only groups omit the base probe, retaining their outcomes below.
				if source != "-":
					check_case(installed, clang, runtime, fixtures, project, header, standard,
						[*flags, *json.loads(extra_flags)], source=source, execute=execute)
					continue
			else:
				check_case(installed, clang, runtime, fixtures, project, header, standard, flags, execute=execute,
					runs=base_runs.get((sys.platform, profile, origin, standard)))
			# Project and bundled views exercise the same explicit platform and feature profiles.
			for platform, selected_profile, source, diagnostic in field_cases:
				# A field case can require an SDK family and a specific feature profile.
				if (platform, selected_profile) != (sys.platform, profile):
					continue
				extension = project.with_name(f"{project.name}-{Path(source).stem}")
				check_case(installed, clang, runtime, fixtures, extension, header, standard, flags,
					source=source, execute=True, native_error=None if diagnostic == "-" else diagnostic)
			# Explicit profile cases exercise selected declarations and their diagnostic spans.
			for platform, selected_profile, selected_origin, label, source, extra, selection, diagnostic, *runs in profile_cases:
				# Use the same target profile for the reference and project bridge.
				if (platform, selected_profile, selected_origin) != (sys.platform, profile, origin):
					continue
				# An explicit standard selection preserves the original mode instead of overriding its flags.
				if runs[2:] and standard not in json.loads(runs[2]):
					continue
				# These vectors already ran against the unchanged automatic probe above.
				if runs[1:2] == ["base"]:
					continue
				extension = project.with_name(f"{project.name}-{label}")
				native_error = diagnostic if runs[1:2] == ["native-error"] else None
				check_case(installed, clang, runtime, fixtures, extension, header, standard,
					[*flags, *json.loads(extra)], source=source, execute=execute,
					unavailable=None if diagnostic == "-" or native_error is not None else diagnostic,
					native_error=native_error,
					selection=None if selection == "-" else selection,
					runs=json.loads(runs[0]) if runs else None, check_only=runs[1:2] == ["check"],
					library=runs[1:2] == ["library"])
			# Keep explicit profile cases independent of the optional probe selection.
			if case[4:] and case[4:] != [profile, standard]:
				continue
			# Test optional declarations according to the configured compiler's header.
			for optional_index, (case_origin, native, macro, source, diagnostic, *mode) in enumerate(optional_cases):
				if case_origin != origin:
					continue
				required_macros = macro.split()
				extra_flags = json.loads(mode[1]) if len(mode) > 1 else []
				effective_flags = (*flags, *extra_flags)
				# A leading & asks about that native declaration, independently of macro guards.
				if macro.startswith("&"):
					present = declaration_available(clang, standard, native, macro[1:], effective_flags)
				else:
					inventory = macro_inventory(clang, standard, native, effective_flags,
						names=tuple(sorted({name for row in optional_cases if row[1] == native
							for name in row[2].split() if not name.startswith("&")})))
					present = all(name.encode() in inventory for name in required_macros)
				# Positive execution and present-member rejection fixtures require the native member.
				if not present and (diagnostic == "-" or mode[:1] == ["check-present"]):
					continue
				run_fixture = mode[:1] == ["run"]
				selection = mode[2] if len(mode) > 2 else None
				# A bounded row identity also distinguishes cases with the same fixture or prerequisite.
				label = f"optional-{optional_index}-{Path(source).stem}"
				check_case(installed, clang, runtime, fixtures, project.with_name(f"{project.name}-{label}"),
					header, standard, [*flags, *extra_flags], source=source,
					unavailable=diagnostic if mode[:1] == ["check-present"] or not present else None,
					execute=run_fixture,
					macro=None if run_fixture else required_macros[0], selection=selection,
					library=mode[3:4] == ["library"], runs=json.loads(mode[4]) if len(mode) > 4 else None)

	# Preserve standalone output while making each scheduled shard's coverage explicit.
	if shard_count == 1:
		print(f"{fixtures.name}.h: bundled and project values checked in {len(STANDARDS) * len(profiles)} host profiles")
	else:
		selected = sum(owners[standard, tuple(flags)] == shard
			for standard, (_, flags) in product(STANDARDS, profiles))
		print(f"{fixtures.name}.h: bundled and project values checked in {selected} of "
			f"{len(STANDARDS) * len(profiles)} host profiles (shard {shard + 1}/{shard_count})")


if __name__ == "__main__":
	main()
