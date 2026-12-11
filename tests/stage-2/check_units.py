# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from support.source_probe.names import checked_name_facts, selected_private_symbol


# Compile the emitted files with identical header lookup and C flags.
def native_command(case, root):
	compiler = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))
	search = ["-I", str(root)] if "headers" in case and case.get("search_stage", True) else []
	configured = [flag.replace("{root}", str(root)) for flag in case.get("cflags", [])]
	return [*compiler, "-std=c11", *flags, "-I", "runtime", *search, *configured]


# Materialize the project headers beside the emitted C with their original spellings.
def stage_headers(case, root):
	for name, fixture in case.get("headers", []):
		path = root / name
		path.parent.mkdir(parents=True, exist_ok=True)
		path.write_bytes(Path(fixture).read_bytes())


# Run the same supplied graph with the probe's private Wove-only partition option.
def emit(probe, case, requested=None, capacity=None):
	options = ["--emit-graph"]
	bounds = [str(case["entry"]), str(case["scratch"]), str(case["capacity"] if capacity is None else capacity)]
	# The two probe commands differ only in how the checked graph is rendered.
	if requested is not None:
		options[0] = "--emit-graph-units"
		bounds.append(str(requested))
	if "mode" in case:
		options[:0] = ["--mode", case["mode"]]
	if "target" in case:
		options[:0] = ["--target", *case["target"]]
	files = [str(value) for row in case["files"] for value in row]
	assets = []
	# Only emission can see the supplied assets. The later native build uses the emitted bytes.
	with TemporaryDirectory(prefix="unit-assets-") as temporary:
		for index, (virtual, payload) in enumerate(case.get("assets", [])):
			path = Path(temporary) / str(index)
			path.write_bytes(bytes.fromhex(payload))
			assets.extend(("--asset", virtual, str(path)))
		return subprocess.run([probe, *options, *bounds, *files, *assets], capture_output=True, timeout=30)


# Recover complete C parts without relying on line breaks in the generated bodies.
def read_parts(output):
	lines, data = output.split(b"\n\n", 1)
	header, *rows = lines.decode("ascii").splitlines()
	assert header.split()[0] == "ok" and int(header.split()[1]) == len(data), header
	parts = {}
	cursor = 0
	# Each packet names a part and covers one consecutive extent in the stream.
	for row in rows:
		kind, name, length = row.split()
		end = cursor + int(length)
		assert kind == "unit" and cursor < end <= len(data) and name not in parts, row
		parts[name] = data[cursor:end]
		cursor = end
	assert cursor == len(data), (cursor, len(data))
	return parts


# Inspect native object symbol records, optionally retaining local definitions as well as globals.
def symbols(path, include_local=False):
	result = subprocess.run(["nm", *([] if include_local else ["-g"]), str(path)],
		check=True, capture_output=True, text=True, timeout=30)
	symbols = {}
	# Mach-O decorates C symbols with one leading underscore.
	for line in result.stdout.splitlines():
		fields = line.split()
		if len(fields) >= 2:
			kind, name = fields[-2:]
			symbols[name.removeprefix("_")] = kind
	return symbols


# Recognize the fixed generated role while exact symbol sets verify the complete retained keys.
def generated_symbol(name, role):
	return re.fullmatch(rf"wg{role}_[0-9A-Za-z_]+", name) is not None


# Verify authored declaration ownership and references using checked Wove keys and native objects.
def check_declarations(case, layout, tables, facts):
	definitions = {selected_private_symbol(facts, selector) for selector in case["definitions"]}
	# A checked source declaration has one actual native definition, wherever it is placed.
	for name in definitions:
		providers = [unit for unit, table in tables.items() if table.get(name) in {"T", "t"}]
		assert len(providers) == 1, (case["name"], name, providers, tables)
	# Preserve the fixture's selected cross-object ABI boundaries without fixing either owner.
	for selector in layout.get("imports", []):
		name = selected_private_symbol(facts, selector)
		assert name in definitions, (case["name"], selector)
		providers = [unit for unit, table in tables.items() if table.get(name) in {"T", "t"}]
		consumers = [unit for unit, table in tables.items() if table.get(name) == "U"]
		assert len(providers) == 1 and consumers, (case["name"], selector, providers, consumers, tables)
	# The public native entry belongs to exactly one emitted object.
	if case.get("entry_point"):
		entries = [unit for unit, table in tables.items() if table.get("main") == "T"]
		assert len(entries) == 1, (case["name"], entries, tables)


# Independently compile each part, verify its symbols, then link and run all objects together.
def check_native(probe, case, layout, parts, facts=None):
	compiler = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))
	runtime = os.environ.get("WOVE_TEST_RUNTIME", "runtime/wove_runtime.c")
	# The ownership fixture uses the existing runtime allocation ledger.
	if case.get("tracked"):
		runtime = os.environ["WOVE_TEST_TRACKED_RUNTIME"]
	elif case.get("worker_ledger"):
		runtime = os.environ["WOVE_TEST_WORKER_RUNTIME"]
	with TemporaryDirectory(prefix="units-", dir=Path(probe).parent) as temporary:
		root = Path(temporary).resolve()
		stage_headers(case, root)
		# Materialize all emitted files before compiling the individual translation units.
		for name, data in parts.items():
			assert Path(name).name == name and Path(name).suffix in {".c", ".h"}, name
			(root / ("main.c" if len(parts) == 1 else name)).write_bytes(data)
		objects = []
		tables = {}
		units = [name for name in parts if name.endswith(".c")]
		# Every symbol expectation belongs to a framed C source, with headers staged separately.
		if facts is None:
			# Each legacy expectation still belongs to an actually emitted C part.
			for field in ("symbols", "data", "workers", "imports"):
				assert set(layout.get(field, {})) <= set(units), (field, layout.get(field), units)
		# Compile every C source, including units with no exported generated functions.
		for unit in units:
			names = layout.get("symbols", {}).get(unit, [])
			object_file = (root / unit).with_suffix(".o")
			source = root / ("main.c" if len(parts) == 1 else unit)
			subprocess.run([*native_command(case, root), "-c",
				str(source), "-o", str(object_file)], check=True, timeout=30)
			table = symbols(object_file, include_local=facts is not None)
			tables[unit] = table
			# Existing explicit unit contracts remain active until their separate ownership audit.
			if facts is None:
				# Unmigrated consumers retain their original explicit entry owner.
				if "entry_unit" in layout:
					assert (table.get("main") == "T") == (unit == layout["entry_unit"]), (unit, table)
				functions = {name for name, kind in table.items() if kind == "T" and generated_symbol(name, "f")}
				assert functions == set(names), (unit, table, names)
				# Shared descriptors and values are external. Their byte backing arrays remain private.
				data = {name for name, kind in table.items() if kind != "U" and name.startswith(("wgd", "wgs", "wgD", "wgS", "wgb", "wga"))}
				assert data == set(layout.get("data", {}).get(unit, [])), (unit, data)
				# Numbered adapters and erased drop callbacks each have one definition owner.
				if "workers" in layout:
					workers = {name for name, kind in table.items()
						if kind == "T" and (generated_symbol(name, "w") or generated_symbol(name, "z"))}
					assert workers == set(layout["workers"].get(unit, [])), (unit, workers)
				for dependency in layout.get("imports", {}).get(unit, []):
					assert table.get(dependency) == "U", (unit, dependency, table)
			objects.append(str(object_file))
		# Checked declaration contracts are verified across all actual objects before linking.
		if facts is not None:
			check_declarations(case, layout, tables, facts)
		program = root / "linked"
		# Fixture sources supply symbols before the runtime archive. Link options follow it.
		subprocess.run([*compiler, "-std=c11", *flags, *objects, *case.get("sources", []), runtime,
			*case.get("link", []), "-o", str(program)], check=True, timeout=30)
		executions = case["executions"] if "executions" in case else [([], *case["execution"])]
		for args, status, stdout, stderr in executions:
			result = subprocess.run([program, *args], capture_output=True, timeout=30)
			assert (result.returncode, result.stdout.decode(), result.stderr.decode()) == (status, stdout, stderr), (
				case["name"], result)


# Verify determinism, one-unit compatibility, real linkage, and atomic output on rejection.
def check_case(probe, case, naming=None):
	facts = None
	# Only migrated source-declaration contracts require the existing checked-name fixture.
	if "definitions" in case:
		assert naming is not None and not case.get("assets"), case["name"]
		facts = checked_name_facts(naming, case)
	baseline = None
	widths = {}
	# Rejected graphs exercise the private gate and canary checks without compiling units.
	if "layouts" in case:
		baseline = emit(probe, case)
		assert baseline.returncode == 0 and not baseline.stderr, (case["name"], baseline)
	for layout in case.get("layouts", []):
		first = emit(probe, case, layout["requested"], layout.get("capacity"))
		assert (first.returncode, first.stderr) == (0, b""), (case["name"], first)
		parts = read_parts(first.stdout)
		widths[layout["requested"]] = sum(map(len, parts.values()))
		# Exact-fit checks derive only the framed byte extent, leaving emitted C opaque.
		capacity = widths[layout["requested"]] if layout.get("boundary") else layout.get("capacity")
		second = emit(probe, case, layout["requested"], capacity)
		assert (second.returncode, second.stderr) == (0, b""), (case["name"], second)
		assert first.stdout == second.stdout, (case["name"], layout["requested"])
		# Preserve explicit serial/clamp and split boundaries while allowing actual part identities.
		if facts is not None:
			units = [name for name in parts if Path(name).suffix == ".c"]
			assert units, case["name"]
			# One requested unit and the empty-body clamp retain serial compatibility.
			if layout["requested"] == 1 or layout.get("serial"):
				assert len(parts) == 1, (case["name"], parts.keys())
			# A selected ABI boundary must still be exercised by separate native objects.
			if layout.get("split"):
				assert len(units) > 1, (case["name"], units)
		else:
			assert list(parts) == layout["files"], (case["name"], list(parts), layout["files"])
		# One effective unit must retain every byte of the default serial emission.
		if len(parts) == 1:
			assert next(iter(parts.values())) == baseline.stdout.split(b"\n", 1)[1], case["name"]
		check_native(probe, case, layout, parts, facts)
	for rejected in case.get("rejected", []):
		# A short-buffer row uses the successful packet for the same requested width.
		capacity = widths[rejected["requested"]] - 1 if rejected.get("short") else rejected.get("capacity")
		result = emit(probe, case, rejected["requested"], capacity)
		assert result.returncode == 1 and not result.stderr and result.stdout.decode() == rejected["stdout"], (case["name"], result)


# Run the partition and native-link recipes supplied by the manifest.
def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("probe")
	parser.add_argument("manifest")
	parser.add_argument("--names")
	options = parser.parse_args()
	probe, manifest = options.probe, options.manifest
	contents = Path(manifest).read_text(encoding="utf-8").splitlines()
	settings = json.loads("\n".join(line for line in contents if not line.startswith("//")))
	# Each graph supplies its own file rows, output partition and native expectations.
	for case in settings["cases"]:
		check_case(probe, case, options.names)


if __name__ == "__main__":
	main()
