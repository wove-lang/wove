# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Collect supplied Wove sources and embeds for the seed-built native emitter."""

import os
from pathlib import Path

from syntax import Atom, Form, SourceError, parse


COMPILER_ENTRY = "stage-2/wovec.wove"
BUNDLED_SOURCE = "stage-2/driver/bundled.wove"


# Resolve a directory once and retain the requested spelling for dependency tracking.
def module_entry(parent: Path, request: str, *, root: Path = Path(".")) -> Path:
	path = parent / request
	# A regular or missing file keeps its literal path and ordinary read diagnostics.
	if request and (root / path).is_dir():
		name = (root / path).resolve().name
		return path / (name + ".wove") if name else path
	return path


# Derive the compiler's native provider files from its existing embedded inventory.
def bundled_provider_inputs(root):
	sources, assets, _ = collect_inputs(root, [BUNDLED_SOURCE])
	return sources, [asset for asset in assets if Path(asset).suffix == ".wove"]


# Follow the repository's declared imports and embeds in first-encounter order.
def collect_inputs(root, entries, *, allow_missing_imports=False, aliases=None):
	sources = {}
	assets = {}
	needs_bundle = False

	# Visit each normalized source path once before descending through its uses.
	def visit(path, *, entry=False):
		reached = os.path.normpath(path)
		# Resolve before folding parent components so nested imports follow directory links.
		target = (root / path).resolve()
		path = str(target) if Path(path).is_absolute() else os.path.relpath(target, root)
		# Keep the requested file available for exact lookup and Make's symlink tracking.
		if aliases is not None and reached != path:
			aliases[reached] = path
		# A shared dependency contributes its source and assets once.
		if path in sources:
			return
		# The fixture's native resolver diagnoses missing imports at their original uses.
		try:
			source = (root / path).read_text(encoding="utf-8")
		except FileNotFoundError:
			# The fixed compiler graph and fixture entry are always required.
			if entry or not allow_missing_imports:
				raise
			return
		sources[path] = None
		# Annotate syntax errors from a supplied file with its defining path.
		try:
			node = parse(source)
		except SourceError as error:
			raise SourceError(error.line, path) from None
		walk(node, Path(path).parent)

	# Only Wove imports and embed forms contribute paths to the supplied graph.
	def walk(node, parent):
		nonlocal needs_bundle
		# Atoms and disabled forms cannot contribute candidate inputs.
		if not isinstance(node, Form) or node.tag == "disabled":
			return
		# Leave malformed operands to the native checker.
		if node.tag == "use" and len(node.operands) >= 2:
			provider, operand = node.operands[:2]
			# Import paths are quoted and relative to their defining source.
			if isinstance(provider, Atom) and not provider.quoted and isinstance(operand, Atom) and operand.quoted:
				# Wove modules and bundled C providers enter the supplied table by different paths.
				if provider.text == "wove-file":
					entry = module_entry(parent, operand.text, root=root)
					visit(entry)
					# A directory symlink can select a different basename than its virtual path suggests.
					if aliases is not None and entry != parent / operand.text:
						reached = os.path.normpath(entry)
						aliases[os.path.normpath(entry.parent) + "/"] = aliases.get(reached, reached)
				elif provider.text == "c-header":
					needs_bundle = True
		# Embeds contribute asset bytes under the same virtual source-relative path.
		elif node.tag == "embed" and len(node.operands) == 1:
			operand, = node.operands
			# Only a quoted operand names an asset.
			if isinstance(operand, Atom) and operand.quoted:
				assets[os.path.normpath(parent / operand.text)] = None
		# Imports and embeds can occur inside declaration groups and function bodies.
		else:
			# Walk ordinary operands without interpreting metadata or cfg selection.
			for child in node.operands:
				walk(child, parent)

	# Keep the designated root first in each supplied graph.
	for entry in entries:
		visit(entry, entry=True)
	return sources, assets, needs_bundle
