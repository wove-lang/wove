# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare whole streams from the final-built ordinary Wove transport."""

from itertools import zip_longest
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "stage-1"))
from compiler import metadata_enabled, selected_declarations
from syntax import TOKEN as SEED_TOKEN, Atom, Form, IndexedReceiver, parse, type_prefix_form

SEED_ATOM = r'(?P<atom>[^\s();"`]+)'
# Split braces only outside literals so compound extents can retain their original spans.
ATOM_CHAR = r"""[^\s();"`'{}]"""
STAGE2_ATOM = (
	r"(?P<extent_open>(?:(?:\[\]|&)" + ATOM_CHAR + r"*)?\{)|"
	r"(?P<extent_close>\}" + ATOM_CHAR + r"*)|"
	r"(?P<atom>" + ATOM_CHAR + r"+)"
)
TOKEN = re.compile(
	r"(?P<character>'(?:\\[^\n]|[^'\\\n])*')|"
	+ SEED_TOKEN.pattern.replace(SEED_ATOM, STAGE2_ATOM)
)


# Normalize line endings for the test tokenizer while retaining original byte boundaries.
def expected_stream(view):
	text = []
	offsets = [0]
	for match in re.finditer(r"\r\n|.", view.decode("utf-8"), re.DOTALL):
		unit = match[0]
		text.append("\n" if unit in ("\r\n", "\r") else unit)
		offsets.append(offsets[-1] + len(unit.encode("utf-8")))

	depth = 0
	for match in TOKEN.finditer("".join(text)):
		kind = match.lastgroup
		# Retain the outer start while consuming nested extents and quoted literals.
		if depth == 0:
			start = offsets[match.start()]
		# Only the matching outer close and its adjacent suffix finish the atom.
		if kind == "extent_open":
			depth += 1
		elif kind == "extent_close":
			assert depth > 0, match.start()
			depth -= 1
			kind = "atom"
		if depth or kind == "space":
			continue
		end = offsets[match.end()]
		yield kind, start, end, view[start:end]
	assert depth == 0, "unterminated array extent"
	yield "end", len(view), len(view), b""


# Use the decoded prefix to compute file coordinates independently of the scanner.
def position(source, offset):
	prefix = source[:offset].decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
	return prefix.count("\n") + 1, len(prefix.rsplit("\n", 1)[-1]) + 1


# Run a probe mode on a file or a checked subrange and keep its output bytes.
def run_probe(executable, mode, path, bounds):
	command = [str(executable), mode, str(path), *map(str, bounds)]
	# Allow time for the complete coordinate-bearing streams from large compiler modules.
	timeout = 60 if mode == "--tokens" else 30
	result = subprocess.run(command, capture_output=True, check=False, timeout=timeout)
	assert not result.stderr, (path, result.stderr)
	return result.stdout, result.returncode


# Read typed category labels beside unchanged numeric data fields.
def probe_rows(executable, mode, path, bounds):
	output, status = run_probe(executable, mode, path, bounds)
	rows = []
	# Keep headers and data numeric; only the declared category column carries a label.
	for index, row in enumerate(output.splitlines()):
		category = (0 if mode == "--tokens" else
			1 if mode in {"--tree", "--semantic-tree", "--metadata"} and index else -1)
		rows.append(tuple(field.decode("utf-8") if column == category else int(field)
			for column, field in enumerate(row.split(b"\t"))))
	return rows, status


# Check that the executable terminates the stream and advances every nonterminal row.
def read_stream(executable, path, view_length, bounds=()):
	rows, status = probe_rows(executable, "--tokens", path, bounds)
	assert rows, path
	cursor = 0
	for index, row in enumerate(rows):
		kind, start, end, error, _, _ = row
		assert cursor <= start <= end <= view_length, (path, row)
		if kind == "end" or error:
			assert index == len(rows) - 1, (path, row)
			if error:
				assert kind == "lexical-error" and end > start and status == 1, (path, row)
			else:
				assert start == end == view_length and status == 0, (path, row)
		else:
			assert kind != "lexical-error" and end > start, (path, row)
		cursor = end
	assert rows[-1][0] == "end" or rows[-1][3], path
	return rows


# Match raw spans, original spellings, and coordinates against the test tokenizer.
def compare_stream(executable, path, bounds=()):
	source = path.read_bytes()
	base, end = bounds or (0, len(source))
	view = source[base:end]
	rows = read_stream(executable, path, len(view), bounds)
	spellings = []
	for index, (actual, expected) in enumerate(zip_longest(rows, expected_stream(view))):
		assert actual is not None and expected is not None, (path, index, actual, expected)
		kind, start, stop, spelling = expected
		expected_row = (kind, start, stop, 0, *position(source, base + start))
		assert actual == expected_row, (path, index, actual, expected_row)
		if kind != "end":
			spellings.append((kind, spelling))
	return spellings


# Read shared TSV fixture rows while preserving empty fields.
def fixture_rows(manifest):
	for line in manifest.read_text(encoding="utf-8").splitlines():
		if line and not line.startswith("#"):
			yield line.split("\t")


# Compare each configured rendering or embedded view to its original fixture.
def check_layouts(executable, directory, manifest):
	layout = directory / "layout.wove"
	for mode, label, source, *settings in fixture_rows(manifest):
		fixture = manifest.parent / source
		expected = compare_stream(executable, fixture)
		if mode == "render":
			prefix, separator, suffix = map(bytes.fromhex, settings)
			layout.write_bytes(prefix + separator.join(spelling for _, spelling in expected) + suffix)
			bounds = ()
		elif mode == "embed":
			prefix, suffix = map(bytes.fromhex, settings)
			view = fixture.read_bytes()
			layout.write_bytes(prefix + view + suffix)
			bounds = (len(prefix), len(prefix) + len(view))
		else:
			raise ValueError(f"{label}: unknown layout mode {mode!r}")
		assert compare_stream(executable, layout, bounds) == expected, label


# Exercise malformed bytes through the same executable and its checked file views.
def check_diagnostics(executable, directory, manifest):
	source = directory / "malformed.wove"
	for label, raw, base, end, *fields in fixture_rows(manifest):
		source.write_bytes(bytes.fromhex(raw))
		bounds = (int(base), int(end))
		expected = (fields[0], *map(int, fields[1:]))
		rows = read_stream(executable, source, bounds[1] - bounds[0], bounds)
		assert rows[-1] == expected, (label, rows[-1], expected)
		if expected[3] == 5:
			assert len(rows) == 1, label


# Read fixture bytes from an inline hex span or a checked-in source file.
def fixture_bytes(raw):
	return Path(raw[1:]).read_bytes() if raw.startswith("@") else bytes.fromhex(raw)


# Check result rows for the configured valid and malformed tagged forms.
def check_forms(executable, directory, manifest):
	source = directory / "form.wove"
	for label, raw, base, end, *fields in fixture_rows(manifest):
		source.write_bytes(bytes.fromhex(raw))
		expected = tuple(map(int, fields))
		rows, status = probe_rows(executable, "--form", source, (int(base), int(end)))
		assert rows == [expected], (label, rows, expected)
		assert status == int(expected[3] != 0), label


# Compare every tree row, including all three links and the parent's coordinates.
def check_trees(executable, directory, manifest, mode):
	source = directory / "tree.wove"
	for label, raw, base, end, capacity, *fields in fixture_rows(manifest):
		source.write_bytes(fixture_bytes(raw))
		expected = [tuple(map(int, fields[0].split()))]
		# Tree rows retain exact spans and links beside their readable structural category.
		for row in fields[1:]:
			values = row.split()
			expected.append((int(values[0]), values[1], *map(int, values[2:])))
		bounds = (int(base), int(end), int(capacity))
		rows, status = probe_rows(executable, mode, source, bounds)
		assert rows == expected, (label, rows, expected)
		assert status == int(expected[0][3] != 0), label


# Compare node kinds, links, and complete raw leaves independently of surrounding layout.
def tree_shape(executable, source, bounds=()):
	rows, status = probe_rows(executable, "--metadata", source, bounds)
	assert status == 0 and rows[0][0] == len(rows) - 1, (source, rows)
	raw = source.read_bytes()
	base = bounds[0] if bounds else 0
	return [
		(index, kind, parent, child, sibling, raw[base + start:base + end] if kind not in ("root", "form") else None)
		for index, kind, start, end, parent, child, sibling, _, _ in rows[1:]
	]


# Compare the ordinary frontend's linked semantic tree without depending on seed-only syntax.
def semantic_shape(executable, source, bounds=()):
	rows, status = probe_rows(executable, "--semantic-tree", source, bounds)
	assert status == 0 and rows[0][0] == len(rows) - 1, (source, rows)
	raw = source.read_bytes()
	base = bounds[0] if bounds else 0
	nodes = rows[1:]
	visited = set()

	# Synthetic prefix heads keep their canonical operator while physical row order and spans may differ.
	def visit(index, parent):
		assert 0 <= index < len(nodes) and index not in visited, (source, index)
		visited.add(index)
		_, kind, start, end, owner, child, sibling, _, _ = nodes[index]
		assert owner == parent, (source, index, owner, parent)
		# Forms retain every child in its linked source order, including opaque metadata.
		if kind in ("root", "form"):
			children = []
			# Link traversal preserves structure without requiring the same allocated row numbers.
			while child >= 0:
				children.append(visit(child, index))
				child = nodes[child][6]
			return kind, tuple(children)
		text = raw[base + start:base + end]
		# Shared and bare prefixes use distinct admission markers but retain the canonical ampersand head.
		if kind in ("shared-borrow", "shared-type-prefix"):
			return "atom", b"&"
		# Array type-operation heads retain the descriptor as their ordinary first operand.
		if kind == "array-type-operation":
			return "atom", b"[]" + text
		return kind, text

	shape = visit(0, -1)
	assert len(visited) == len(nodes), (source, len(visited), len(nodes))
	return shape


# Compare parsed values and type structure independently of literal spelling and source lines.
def rendered_shape(node):
	# Postfix condition spellings retain their receiver and every operation, not just the wrapper tag.
	if isinstance(node, IndexedReceiver):
		return ("receiver", rendered_shape(node.receiver), node.operations,
				tuple(rendered_shape(entry) for entry in node.metadata),
				tuple(rendered_shape(operand) for operand in node.operands))
	node = type_prefix_form(node)
	if isinstance(node, Atom):
		return (node.text, node.quoted)
	operands = list(node.operands)
	# Function header layout moves only the first params and returns sections ahead of the other fields.
	if node.tag == "fn" and node.names:
		header = []
		# A leading generic section is part of the required opening order.
		if operands and isinstance(operands[0], Form) and operands[0].tag == "generic":
			header.append(operands.pop(0))
		for tag in ("params", "returns"):
			for index, field in enumerate(operands):
				if isinstance(field, Form) and field.tag == tag:
					header.append(operands.pop(index))
					break
		operands = header + operands
	return (node.tag, tuple(rendered_shape(name) for name in node.names),
			tuple(rendered_shape(entry) for entry in node.metadata),
			tuple(rendered_shape(operand) for operand in operands))


# Check exact layout, reparsing, and a byte-identical second render.
def check_renderings(executable, directory, manifest, mode="--render", rewrites=False):
	source = directory / "render-input.wove"
	rendered = directory / "render-output.wove"
	# Both the original parent bytes and the expected output prefix come from the fixture.
	for label, raw, base, end, capacity, written, error, expected in fixture_rows(manifest):
		source.write_bytes(fixture_bytes(raw))
		bounds = (int(base), int(end))
		expected_count, expected_error = int(written), int(error)
		render_bounds = bounds if capacity == "-" else (*bounds, int(capacity))
		output, status = run_probe(executable, mode, source, render_bounds)
		header, delimiter, prefix = output.partition(b"\n")
		assert delimiter, (label, output)
		assert tuple(map(int, header.split(b"\t"))) == (expected_count, expected_error), (label, header)
		expected_prefix = b"" if expected == "-" else fixture_bytes(expected)
		assert len(prefix) == expected_count and prefix == expected_prefix, (label, prefix)
		assert status == int(expected_error != 0), label
		# Reparse the written bytes and compare both raw tokens and metadata-aware tree links.
		if status == 0:
			rendered.write_bytes(prefix)
			if rewrites:
				# Compact type output includes syntax deliberately outside the bootstrap parser's compiler-needed subset.
				if mode == "--render-compact-types":
					assert semantic_shape(executable, source, bounds) == semantic_shape(executable, rendered), label
				else:
					assert rendered_shape(parse(source.read_bytes()[bounds[0]:bounds[1]].decode())) == rendered_shape(parse(prefix.decode())), label
				tree_shape(executable, rendered)
			else:
				assert compare_stream(executable, source, bounds) == compare_stream(executable, rendered), label
				assert tree_shape(executable, source, bounds) == tree_shape(executable, rendered), label
			second, second_status = run_probe(executable, mode, rendered, (0, len(prefix), len(prefix)))
			assert second_status == 0 and second == output, (label, second)


# Compare exact decoded bytes and source spans, including prefixes on failure.
def check_decodings(executable, directory, manifest):
	source = directory / "decode-input.wove"
	for label, raw, base, end, capacity, result, expected in fixture_rows(manifest):
		parent = bytes.fromhex(raw)
		source.write_bytes(parent)
		start, stop = int(base), int(end)
		expected_row = tuple(map(int, result.split()))
		output, status = run_probe(executable, "--decode", source, (start, stop, int(capacity)))
		header, delimiter, prefix = output.partition(b"\n")
		assert delimiter and tuple(map(int, header.split(b"\t"))) == expected_row, (label, header)
		expected_prefix = b"" if expected == "-" else bytes.fromhex(expected)
		assert len(prefix) == expected_row[0] and prefix == expected_prefix, (label, prefix)
		assert status == int(expected_row[3] != 0), label
		# The seed is an independent reference for values representable in UTF-8.
		if status == 0:
			kind, _, _, spelling = next(expected_stream(parent[start:stop]))
			value, = parse("(value " + spelling.decode("utf-8") + ")").operands
			assert kind == "string" and value.quoted and prefix == value.text.encode("utf-8"), label


# Compare the sibling views with the seed's separated metadata and operand lists.
def compare_form_parts(view, nodes, parts, form):
	owner, head, metadata, operands, name = parts
	assert nodes[owner][5] == head
	_, _, start, end, *_ = nodes[head]
	assert view[start:end].decode("utf-8") == form.tag
	assert position(view, nodes[owner][2])[0] == form.line

	# Source rows retain interleaved metadata and operands in their original order.
	def metadata_tag(index):
		_, kind, _, _, _, head, *_ = nodes[index]
		if kind == "form":
			_, _, start, end, *_ = nodes[head]
			tag = view[start:end].decode("utf-8")
			if tag.startswith("@"):
				return tag
		return None

	tags = []
	while metadata >= 0:
		tag = metadata_tag(metadata)
		if tag is not None:
			tags.append(tag)
		metadata = nodes[metadata][6]
	assert tags == [entry.tag for entry in form.metadata]

	# The declared name is independent of the seed's ordinary operands.
	assert (name >= 0) == bool(form.names)
	if name >= 0:
		expected_name, = form.names
		_, kind, start, end, *_ = nodes[name]
		assert kind == "atom" and not expected_name.quoted
		assert view[start:end].decode("utf-8") == expected_name.text
		assert position(view, start)[0] == expected_name.line

	count = 0
	while operands >= 0:
		count += metadata_tag(operands) is None
		operands = nodes[operands][6]
	assert count == len(form.operands)


# Verify exact result rows and compare successful module selection with the seed.
def check_modules(executable, directory, manifest):
	source = directory / "module.wove"
	for label, raw, base, end, capacity, *fields in fixture_rows(manifest):
		parent = fixture_bytes(raw)
		source.write_bytes(parent)
		start, stop = int(base), int(end)
		expected = [tuple(map(int, row.split())) for row in fields]
		rows, status = probe_rows(executable, "--module", source, (start, stop, int(capacity)))
		assert rows == expected, (label, rows, expected)
		assert status == int(expected[0][3] != 0), label
		# Function bodies and import resolution are outside both selection walks.
		if status == 0:
			view = parent[start:stop]
			module = parse(view.decode("utf-8"))
			active = metadata_enabled(module, selectable=True)
			selected = list(selected_declarations(module.operands)) if active else []
			name, emitted_active = rows[1]
			assert emitted_active == active and len(rows) == len(selected) + 3, label

			tree, tree_status = probe_rows(executable, "--metadata", source, (start, stop))
			assert tree_status == 0
			nodes = tree[1:]
			assert view[nodes[name][2]:nodes[name][3]].decode("utf-8") == module.names[0].text
			for parts, form in zip(rows[2:], [module, *selected]):
				compare_form_parts(view, nodes, parts, form)


# Validate opaque emission packets and exercise their original native behavior.
def check_compilations(executable, directory, manifest, clang):
	source = directory / "compile-input.wove"
	generated = directory / "emitted.c"
	program = directory / "emitted"
	harness = manifest.with_name("emitted_main.probe.c")
	runtime = os.environ.get("WOVE_TEST_RUNTIME", "runtime/wove_runtime.c")
	tracked_runtime = os.environ.get("WOVE_TEST_TRACKED_RUNTIME")
	emitted_widths = {}
	for label, raw, base, end, capacity, fields, expected, mode, value in fixture_rows(manifest):
		# File references keep larger compilation examples readable.
		parent = fixture_bytes(raw)
		source.write_bytes(parent)
		key = (parent, int(base), int(end))
		limit = capacity.split()
		# Dedicated short-buffer cases derive their boundary from a successful opaque packet.
		if limit[0] == "short":
			assert len(limit) == 2 and int(limit[1]) > 1, (label, capacity)
			# An earlier native-positive twin already supplies the helper module's actual extent.
			if key not in emitted_widths:
				complete, complete_status = run_probe(executable, "--emit-c", source,
					(int(base), int(end), int(limit[1])))
				header, delimiter, payload = complete.partition(b"\n")
				measured = tuple(map(int, header.split(b"\t")))
				assert delimiter and len(measured) == 6 and complete_status == 0, (label, complete)
				assert measured[3] == 0 and payload and measured[0] == len(payload), (label, complete)
				emitted_widths[key] = len(payload)
			capacity = emitted_widths[key] - 1
		bounds = (int(base), int(end), int(capacity))
		output, status = run_probe(executable, "--emit-c", source, bounds)
		header, delimiter, emitted = output.partition(b"\n")
		row = tuple(map(int, header.split(b"\t")))
		written, *coordinates = fields.split()
		assert delimiter and len(row) == 6 and row[1:] == tuple(map(int, coordinates)), (label, header)
		assert status == int(row[3] != 0), label
		# Rejections can provide an optional related location instead of a C payload.
		if mode == "reject":
			related = b"" if value == "-" else ("related\t" + "\t".join(value.split()) + "\n").encode()
			assert row[0] == int(written) == 0 and status == 1 and expected == "-" and emitted == related, (label, emitted)
			continue
		assert written == "-" and expected == "emitted" and status == 0, (label, fields, expected)
		assert emitted and len(emitted) == row[0], (label, emitted)
		emitted_widths[key] = len(emitted)

		generated.write_bytes(emitted)
		command = [*clang, "-I", "runtime", str(generated), runtime, "-o", str(program)]
		arguments = ()
		# Rename the emitted entry when a native probe needs its own main.
		if mode == "probe":
			probe, value = value.split(maxsplit=1)
			command.extend(("-Dmain=wove_emitted_main", probe))
		elif mode == "probe-trap":
			probe, argument, value = value.split(maxsplit=2)
			arguments = (argument,)
			command.extend(("-Dmain=wove_emitted_main", probe))
		elif mode == "value":
			command.extend(("-Dmain=wove_emitted_main", str(harness)))
		# Use the same instrumented runtime and compatible host probes as the seed.
		elif mode == "tracked":
			probe, value = value.split(maxsplit=1)
			# Standalone runs build the same instrumented runtime once if Make did not supply it.
			if tracked_runtime is None:
				tracked_runtime = str(directory / "runtime.tracked.o")
				tracked = [*clang, "-Dmalloc=tracked_malloc", "-Dcalloc=tracked_calloc", "-Dfree=tracked_free",
					"-c", "runtime/wove_runtime.c", "-o", tracked_runtime]
				subprocess.run(tracked, check=True, timeout=30)
			obj = str(directory / "tracked.o")
			command = [*clang, "-I", "runtime", "-Dmain=wove_test_main", str(generated), "-c", "-o", obj]
			subprocess.run(command, check=True, timeout=30)
			command = [*clang, probe, obj, tracked_runtime, "-o", str(program)]
		else:
			assert mode in ("exit", "trap"), label
		subprocess.run(command, check=True, timeout=30)
		result = subprocess.run([program, *arguments], capture_output=True, check=False, timeout=30)
		# Trap fixtures provide an exact runtime diagnostic at the originating site.
		if mode in ("trap", "probe-trap"):
			assert result.returncode == 1 and not result.stdout, (label, result)
			assert result.stderr == (value + "\n").encode(), (label, result.stderr)
			continue
		assert not result.stderr, (label, result.stderr)
		# Probes expose values beyond the process exit status width.
		if mode in ("value", "probe"):
			assert result.returncode == 0 and result.stdout == (value + "\n").encode(), (label, result)
		else:
			assert result.returncode == int(value) and not result.stdout, (label, result)


# Compare structured callers and exact file positions from external fixtures.
def check_callers(executable, directory, manifest):
	source = directory / "callers-input.wove"
	# Use the fixture's compilation context, original module bytes, and requested callee.
	for label, mode, filename, query, prefix, capacity, fields, expected in fixture_rows(manifest):
		view = Path(filename).read_bytes()
		parent_prefix = b"" if prefix == "-" else bytes.fromhex(prefix)
		source.write_bytes(parent_prefix + view)
		arguments = (query, len(parent_prefix), len(parent_prefix) + len(view), int(capacity))
		output, status = run_probe(executable, mode, source, arguments)
		header, delimiter, payload = output.partition(b"\n")
		row = tuple(map(int, fields.split()))
		assert delimiter and tuple(map(int, header.split(b"\t"))) == row, (label, header)
		assert status == int(row[3] != 0), label
		actual = b" ".join(payload.split())
		assert actual == (b"" if expected == "-" else expected.encode()), (label, actual)


# Compare checked-in inputs and generated layout variants end to end.
def main():
	# Optional layout manifests reuse the exact-output, tree and idempotence checks.
	if len(sys.argv) == 5 and sys.argv[1] in ("--render-fixtures", "--render-rewrites"):
		mode, executable, manifest = sys.argv[2], Path(sys.argv[3]), Path(sys.argv[4])
		with TemporaryDirectory(prefix="render-", dir=executable.parent) as path:
			check_renderings(executable, Path(path), manifest, mode, sys.argv[1] == "--render-rewrites")
		return
	executable, layouts, diagnostics, forms, trees, metadata, renderings, decodings, modules, compilations, callers, *sources = map(
		Path, sys.argv[1:])
	compiler = os.environ.get("WOVE_TEST_CLANG", "clang")
	flags = os.environ.get("WOVE_TEST_CFLAGS", "")
	clang = [compiler, "-std=c11", *shlex.split(flags)]
	for source in sources:
		compare_stream(executable, source)

	with TemporaryDirectory(prefix="lexer-", dir=executable.parent) as path:
		directory = Path(path)
		check_layouts(executable, directory, layouts)
		check_diagnostics(executable, directory, diagnostics)
		check_forms(executable, directory, forms)
		check_trees(executable, directory, trees, "--tree")
		check_trees(executable, directory, metadata, "--metadata")
		check_renderings(executable, directory, renderings)
		check_decodings(executable, directory, decodings)
		check_modules(executable, directory, modules)
		check_compilations(executable, directory, compilations, clang)
		check_callers(executable, directory, callers)


if __name__ == "__main__":
	main()
