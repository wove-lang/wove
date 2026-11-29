# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Bounded test-only context certificate; never an installed compiler driver."""

from dataclasses import dataclass
import hashlib
from pathlib import Path
import re
import subprocess
import time


class Declined(Exception):
	pass


@dataclass(frozen=True)
class Token:
	text: str
	start: int
	end: int


# Keep token boundaries, quoted bytes and preprocessor directives; whitespace is not C identity.
TOKEN = re.compile(r'(?P<space>\s+)|(?P<comment>/\*.*?\*/|//[^\n]*)|'
	r'(?P<directive>\#[^\n]*)|(?P<quoted>(?:u8|u|U|L)?(?:"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'))|'
	r'(?P<word>[A-Za-z_][A-Za-z_0-9]*|(?:\d|\.\d)(?:[A-Za-z_0-9.]|[eEpP][+-])*)|'
	r'(?P<punct>>>=|<<=|\.\.\.|->|\+\+|--|&&|\|\||<=|>=|==|!=|<<|>>|\+=|-=|\*=|/=|%=|&=|\|=|\^=|##|[^\s])', re.S)


# Each successful capture must be complete, bounded, and produced by the selected frontend.
def capture(program, arguments, directory, limit=67108864):
	started = time.perf_counter()
	result = subprocess.run([program, *arguments], cwd=directory, capture_output=True, timeout=180)
	if result.returncode or len(result.stdout) >= limit or len(result.stderr) >= limit:
		raise Declined(f"frontend observation failed or exceeded its bound: {result.returncode}")
	return result.stdout.decode(), result.stderr.decode(), time.perf_counter() - started


# Native diagnostic scopes and packing must return to their baseline before generated declarations.
def pragma_step(line, state):
	words = line.split()
	if words[:2] != ['#pragma', 'clang'] and not line.startswith('#pragma pack'):
		raise Declined('unsupported source-context pragma: ' + line)
	if line.startswith('#pragma pack'):
		match = re.fullmatch(r'#pragma pack\s*\((.*?)\)', line)
		if not match:
			raise Declined('incomplete packing observation')
		parts = [part.strip() for part in match[1].split(',') if part.strip()]
		if parts and parts[0] == 'push':
			state['pack_stack'].append(state['pack'])
			if len(parts) > 1:
				state['pack'] = tuple(parts[1:])
		elif parts and parts[0] == 'pop':
			if not state['pack_stack']:
				raise Declined('unbalanced packing observation')
			state['pack'] = state['pack_stack'].pop()
		else:
			state['pack'] = tuple(parts)
	elif words[2:4] == ['assume_nonnull', 'begin']:
		state['nonnull'] += 1
	elif words[2:4] == ['assume_nonnull', 'end']:
		if not state['nonnull']:
			raise Declined('unbalanced nullability observation')
		state['nonnull'] -= 1
	elif words[2:4] == ['diagnostic', 'push']:
		state['diagnostics'].append(False)
	elif words[2:4] == ['diagnostic', 'pop']:
		if not state['diagnostics']:
			raise Declined('unbalanced diagnostic observation')
		state['diagnostics'].pop()
	elif len(words) > 3 and words[2] == 'diagnostic' and words[3] in ('ignored', 'warning', 'error', 'fatal'):
		if not state['diagnostics']:
			raise Declined('unscoped diagnostic state')
		state['diagnostics'][-1] = True
	else:
		raise Declined('unsupported source-context pragma: ' + line)


# A neutral point has no active declaration, packing or diagnostic effects inherited from headers.
def neutral(state):
	return not (state['pack'] or state['pack_stack'] or state['diagnostics'] or state['nonnull'])


# Split balanced preprocessed C declarations; only closed emitter-owned declarations enter the proof map.
def declarations(source, names):
	state = {'pack': (), 'pack_stack': [], 'diagnostics': [], 'nonnull': 0}
	chunk = []
	braces = parentheses = brackets = 0
	function = None
	assigned = False
	start_neutral = True
	inner_directive = False
	for match in TOKEN.finditer(source):
		if match.lastgroup in ('space', 'comment'):
			continue
		text = match[0]
		if match.lastgroup == 'directive':
			if chunk:
				inner_directive = True
			pragma_step(text, state)
			continue
		if not chunk:
			start_neutral = neutral(state)
		at_top = braces == parentheses == brackets == 0
		if text == '(' and at_top and chunk and not assigned and chunk[-1].text not in ('__attribute__', '__attribute', '__asm', '__asm__', '_Static_assert', '_Alignas', '__typeof__', 'typeof'):
			function = chunk[-1].text
		if text == '=' and at_top:
			assigned = True
		chunk.append(Token(text, match.start(), match.end()))
		if text == '{': braces += 1
		elif text == '}': braces -= 1
		elif text == '(': parentheses += 1
		elif text == ')': parentheses -= 1
		elif text == '[': brackets += 1
		elif text == ']': brackets -= 1
		if min(braces, parentheses, brackets) < 0:
			raise Declined('unbalanced native observation')
		finished = braces == parentheses == brackets == 0 and (text == ';' or (text == '}' and function and not assigned))
		if not finished:
			continue
		words = tuple(token.text for token in chunk)
		key = None
		if 'typedef' in words[:3]:
			if len(words) > 1 and names.fullmatch(words[-2]):
				key = ('type', words[-2])
			else:
				for index in range(2, len(words) - 1):
					if words[index - 2:index] == ('(', '*') and words[index + 1] == ')' and names.fullmatch(words[index]):
						key = ('type', words[index])
		elif function and names.fullmatch(function):
			key = ('function' if text == '}' else 'prototype', function)
		else:
			depth = 0
			for index, word in enumerate(words[:-1]):
				if not depth and names.fullmatch(word) and words[index + 1] in ('=', '[', ';'):
					key = ('object', word)
					break
				if word in ('(', '{', '['): depth += 1
				elif word in (')', '}', ']'): depth -= 1
		if key:
			location = {'__builtin_LINE', '__builtin_FILE', '__builtin_COLUMN', '__builtin_FUNCTION', '__builtin_source_location', '__func__', '__FUNCTION__', '__PRETTY_FUNCTION__'}
			knowledge = {'__builtin_constant_p', '__builtin_object_size', '__builtin_dynamic_object_size', '__builtin_frame_address', '__builtin_return_address'}
			unsupported = location.intersection(words)
			if key[1].startswith('wg'): unsupported |= knowledge.intersection(words)
			if unsupported:
				raise Declined('unproved context builtin: ' + sorted(unsupported)[0])
			if inner_directive:
				raise Declined('directive inside a generated-use observation: ' + key[1])
			if not start_neutral:
				raise Declined('generated declaration inherits native pragma state: ' + key[1])
			yield key, words
		chunk = []
		inner_directive = False
		function = None
		assigned = False
	if chunk or braces or parentheses or brackets or not neutral(state):
		raise Declined('incomplete declaration or source-context observation')


# Hosted stdint can parenthesize an integer literal where the resource header leaves the same token bare.
def literal_groups(words):
	result = []
	integer = re.compile(r'(?:0[xX][0-9A-Fa-f]+|0[bB][01]+|[0-9]+)[uUlL]*')
	for word in words:
		result.append(word)
		while len(result) >= 3 and result[-3] == '(' and result[-1] == ')' and integer.fullmatch(result[-2]):
			previous = result[-4] if len(result) > 3 else ''
			# Calls and declarator/control parentheses are syntax, not a removable expression grouping.
			if previous in (')', ']') or (re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', previous) and previous not in ('return', 'case')):
				break
			result[-3:] = [result[-2]]
	return tuple(result)


# Only the two emitter-owned linkage changes may differ from canonical serial C.
def normalized(key, words, callbacks):
	words = literal_groups(words)
	if key[0] == 'prototype' and words[0] == 'extern': words = words[1:]
	if key[0] == 'object':
		if words[0] == '__extension__': words = words[1:]
		if words[:2] == ('static', 'const'): words = words[1:]
	if key[1] in callbacks:
		prefix = ('static', 'inline', '__attribute__', '(', '(', 'unused', ')', ')')
		if words[:len(prefix)] == prefix: words = words[len(prefix):]
	return words


# Compare extern object declarations with their unique original-context definition without duplicating its initializer.
def object_signature(words):
	if words[0] == 'extern': words = words[1:]
	return words[:words.index('=')] if '=' in words else words[:-1]


# Native use contexts are compared by complete token sequences, not their hash or readable suffix.
def compare(serial, parts, pattern, callbacks):
	names = re.compile(pattern)
	original = {}
	for key, words in declarations(serial, names):
		value = normalized(key, words, callbacks)
		if key in original and original[key] != value:
			raise Declined('conflicting original declaration: ' + str(key))
		original[key] = value
	seen = set()
	definitions = set()
	for part in parts:
		for key, words in declarations(part, names):
			value = normalized(key, words, callbacks)
			expected = original.get(key)
			if expected is None and key[0] == 'prototype':
				definition = original.get(('function', key[1]))
				if definition and '{' in definition:
					expected = tuple(word for word in (*definition[:definition.index('{')], ';')
						if not re.fullmatch(r'wgp[A-Za-z0-9_]+|wvrt_item', word))
			if expected is None:
				raise Declined('unproved generated declaration: ' + str(key))
			if key[0] == 'object' and words[0] == 'extern':
				if object_signature(value) != object_signature(expected):
					raise Declined('changed shared-storage declaration: ' + key[1])
			else:
				if value != expected:
					raise Declined('changed generated-use/context tokens: ' + str(key))
				if key[0] in ('object', 'function'):
					if key in definitions and not (key[0] == 'function' and words[:2] == ('static', 'inline')):
						raise Declined('duplicated generated address identity: ' + str(key))
					definitions.add(key)
			seen.add(key)
	if set(original) - seen:
		raise Declined('missing generated-use observations: ' + str(sorted(set(original) - seen)[:4]))
	if not definitions:
		raise Declined('empty generated-use observation')
	return {'declarations': len(original), 'definitions': len(definitions)}


# An EOF declaration rejects a successful but truncated preprocessing capture; restore every observed compile input.
def preprocess(program, options, path, directory):
	raw = path.read_bytes()
	marker = b'\ntypedef int wvrt_context_observation_complete;\n'
	try:
		path.write_bytes(raw + marker)
		output, trace, elapsed = capture(program, [*options, '-Wno-everything', '-Wsystem-headers', '-Wdate-time', '-Werror=date-time', '-E', '-P', '-H', path], directory)
	finally:
		path.write_bytes(raw)
	if not output.rstrip().endswith('typedef int wvrt_context_observation_complete;'):
		raise Declined('missing complete preprocessing sentinel')
	return output, trace, elapsed


# Keep the complete ordered include walk, resolving ordinary relative spellings against Clang's working directory.
def include_paths(trace, directory):
	paths = []
	for line in trace.splitlines():
		match = re.fullmatch(r'\.+ (.+)', line)
		if match:
			path = Path(match[1])
			paths.append(path if path.is_absolute() else directory / path)
	return paths


# Snapshot the regular include files reported by the same selected Clang invocation.
def include_snapshot(trace, directory):
	try:
		return {str(path): hashlib.sha256(path.read_bytes()).hexdigest() for path in include_paths(trace, directory)}
	except OSError as error:
		raise Declined('missing include observation: ' + str(error)) from error


# Changed observed inputs invalidate evidence instead of authorizing a best-effort split.
def unchanged_includes(snapshot):
	try:
		return all(hashlib.sha256(Path(path).read_bytes()).hexdigest() == digest for path, digest in snapshot.items())
	except OSError:
		return False


# Observe canonical serial and split inputs at the same original main.c path, restoring it even when Clang fails.
def certify(program, options, directory, bodies, pattern, callbacks, abi_verified=False):
	if not abi_verified:
		raise Declined('missing complete graph-derived ABI observations')
	directory = Path(directory)
	main = directory / 'main.c'
	serial = directory / 'context-serial.c'
	body_paths = [directory / name for name in bodies]
	paths = [main, serial, directory / 'context-interface.h', directory / 'wove_runtime.h', directory / 'wove_runtime.c', *body_paths]
	before = {path: path.read_bytes() for path in paths}
	started = time.perf_counter()
	observations = []
	traces = []
	frontend_seconds = 0
	try:
		main.write_bytes(before[serial])
		output, trace, elapsed = preprocess(program, options, main, directory)
		observations.append(output)
		traces.append(trace)
		frontend_seconds += elapsed
	finally:
		main.write_bytes(before[main])
	dependencies = include_snapshot(traces[0], directory)
	for index, path in enumerate([main, *body_paths]):
		flags = ['-ffreestanding'] if index else []
		output, trace, elapsed = preprocess(program, [*options, *flags], path, directory)
		observations.append(output)
		traces.append(trace)
		frontend_seconds += elapsed
	if re.findall(r'^\.+ (.+)$', traces[0], re.M) != re.findall(r'^\.+ (.+)$', traces[1], re.M):
		raise Declined('changed native include order or guard evidence')
	if include_paths(traces[0], directory) != include_paths(traces[1], directory):
		raise Declined("changed original include/guard observation")
	if not unchanged_includes(dependencies):
		raise Declined('changed observed include inputs')
	# Resource includes are observed from the selected tool, not guessed from SDK file names.
	resource, _, _ = capture(program, [*options, '-print-resource-dir'], directory)
	resource = Path(resource.strip()).resolve()
	allowed = {str((directory / name).resolve()) for name in ('context-interface.h', 'wove_runtime.h')}
	for trace in traces[2:]:
		for line in trace.splitlines():
			match = re.fullmatch(r'\.+ (.+)', line)
			if not match: continue
			path = Path(match[1])
			path = (path if path.is_absolute() else directory / path).resolve()
			# Clang can read the SDK metadata file even when no SDK declaration header is included.
			if path.name == 'SDKSettings.json': continue
			if str(path) not in allowed and not path.is_relative_to(resource):
				raise Declined('body includes a non-resource declaration header: ' + str(path))
	for path, value in before.items():
		if path.read_bytes() != value:
			raise Declined('compile input changed during certification: ' + str(path))
	report = compare(observations[0], observations[1:], pattern, set(callbacks))
	report.update(preprocess_frontends=len(observations), driver_queries=1, frontend_seconds=frontend_seconds,
		seconds=time.perf_counter() - started, include_sha256=dependencies, source_sha256={path.name: hashlib.sha256(value).hexdigest() for path, value in before.items()})
	return report
