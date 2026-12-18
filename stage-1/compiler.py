# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Lower the first Wove ownership forms to C11."""

from __future__ import annotations

from collections.abc import Iterator
from contextlib import contextmanager
from copy import copy
from dataclasses import dataclass, field, replace
import json
import os
from enum import Enum
from pathlib import Path
import re

from bridge_types import (
	NativeType, StorageMode, c_bridges, declarations, native_pragmas, read_native_function, read_native_type,
)
from boolean_aliases import boolean_alias, requires_boolean_marker
from syntax import INDEX_BASE, INDEX_SUFFIX, IDENTIFIER, QUALIFIED_PART, OPERATION_PART, WORD, Atom, Form, IndexedReceiver, Node, SourceError, form, identifier, parse, type_prefix_form
from inputs import module_entry
from target import compiler_target
from environment import CompileTimeEnvironment, environment_name


RECEIVER_OPERATION = re.compile(OPERATION_PART)


@dataclass(frozen=True)
class ReceiverAtom(Atom):
	"""An implicit value operand introduced by a receiver call."""


I8 = "i8"
I32 = "i32"
I64 = "i64"
U8 = "u8"
U16 = "u16"
U32 = "u32"
U64 = "u64"
BOOL = "bool"
VOID = "void"
RUNTIME_INCLUDE = '"wove_runtime.h"'
HEADER_PATH = re.compile(r"[A-Za-z0-9_./-]+")
INTEGER_LITERAL = re.compile(r"-?(?:0[xX][0-9a-fA-F]+|[0-9]+)")
INTEGER_SUFFIX = re.compile(rf"({INTEGER_LITERAL.pattern})([iu][0-9]+)")
UNSIGNED_LITERAL_MACROS = {U32: "UINT32_C", U64: "UINT64_C"}
SCALAR_LIMITS = {
	I8: (-128, 127),
	I32: (-(2**31), 2**31 - 1),
	I64: (-(2**63), 2**63 - 1),
	U8: (0, 255),
	U16: (0, 2**16 - 1),
	U32: (0, 2**32 - 1),
	U64: (0, 2**64 - 1),
}
SCALAR_TYPES = (*SCALAR_LIMITS, BOOL)
# Keep bootstrap bounds limited to names used by the shared compiler source.
INTEGER_BOUNDS = {
	"i32:MIN": (I32, SCALAR_LIMITS[I32][0]),
	"i32:MAX": (I32, SCALAR_LIMITS[I32][1]),
	"u32:MAX": (U32, SCALAR_LIMITS[U32][1]),
	"u32:MAX-I32": (U32, SCALAR_LIMITS[I32][1]),
	"u64:MAX-I32": (U64, SCALAR_LIMITS[I32][1]),
	"u64:MAX-U32": (U64, SCALAR_LIMITS[U32][1]),
	"i64:MAX-I32": (I64, SCALAR_LIMITS[I32][1]),
	"u64:MAX": (U64, SCALAR_LIMITS[U64][1]),
}
OWNED = "array owner"
SHARED = "shared view"
MUT = "mutable view"
OWNER_NULL_OPERATION = "owner:is-null"
C_TYPE = {
	I8: "int8_t",
	I32: "int32_t",
	I64: "int64_t",
	U8: "uint8_t",
	U16: "uint16_t",
	U32: "uint32_t",
	U64: "uint64_t",
	BOOL: "bool",
	VOID: "void",
	OWNED: "wvrt_array *",
	SHARED: "wvrt_slice",
	MUT: "wvrt_mut_slice",
}
WRAPPING_OPS = {
	"i32:add": (I32, "wvrt_i32_add_wrapping"),
	"i32:sub": (I32, "wvrt_i32_sub_wrapping"),
	"u32:add": (U32, "wvrt_u32_add_wrapping"),
	"u32:sub": (U32, "wvrt_u32_sub_wrapping"),
}
STEP_OPS = {"inc": "add", "dec": "sub"}
BINARY_OPS = {
	"u8:add": (U8, U8, "+"),
	"u8:sub": (U8, U8, "-"),
	"u8:eq": (U8, BOOL, "=="),
	"u8:not-eq": (U8, BOOL, "!="),
	"u8:lt": (U8, BOOL, "<"),
	"u8:le": (U8, BOOL, "<="),
	"u8:not-lt": (U8, BOOL, ">="),
	"u8:not-gt": (U8, BOOL, "<="),
	"u8:gt": (U8, BOOL, ">"),
	"u16:eq": (U16, BOOL, "=="),
	"i32:eq": (I32, BOOL, "=="),
	"i32:not-eq": (I32, BOOL, "!="),
	"i32:lt": (I32, BOOL, "<"),
	"i32:not-lt": (I32, BOOL, ">="),
	"i32:not-gt": (I32, BOOL, "<="),
	"i32:le": (I32, BOOL, "<="),
	"i32:gt": (I32, BOOL, ">"),
	"i32:ge": (I32, BOOL, ">="),
	"i32:mul": (I32, I32, "*"),
	"i32:and": (I32, I32, "&"),
	"i32:div": (I32, I32, "/"),
	"i32:rem": (I32, I32, "%"),
	"i32:or": (I32, I32, "|"),
	"i64:eq": (I64, BOOL, "=="),
	"i64:lt": (I64, BOOL, "<"),
	"i64:not-lt": (I64, BOOL, ">="),
	"i64:gt": (I64, BOOL, ">"),
	"i64:div": (I64, I64, "/"),
	"i64:add": (I64, I64, "+"),
	"i64:sub": (I64, I64, "-"),
	"i64:mul": (I64, I64, "*"),
	"u32:eq": (U32, BOOL, "=="),
	"u32:not-eq": (U32, BOOL, "!="),
	"u32:lt": (U32, BOOL, "<"),
	"u32:not-lt": (U32, BOOL, ">="),
	"u32:not-gt": (U32, BOOL, "<="),
	"u32:le": (U32, BOOL, "<="),
	"u32:ge": (U32, BOOL, ">="),
	"u32:gt": (U32, BOOL, ">"),
	"u32:mul": (U32, U32, "*"),
	"u32:div": (U32, U32, "/"),
	"u32:rem": (U32, U32, "%"),
	"u32:and": (U32, U32, "&"),
	"u32:or": (U32, U32, "|"),
	"u32:xor": (U32, U32, "^"),
	"u64:eq": (U64, BOOL, "=="),
	"u64:not-eq": (U64, BOOL, "!="),
	"u64:lt": (U64, BOOL, "<"),
	"u64:not-lt": (U64, BOOL, ">="),
	"u64:gt": (U64, BOOL, ">"),
	"u64:add": (U64, U64, "+"),
	"u64:sub": (U64, U64, "-"),
	"u64:mul": (U64, U64, "*"),
	"u64:div": (U64, U64, "/"),
	"u64:rem": (U64, U64, "%"),
	"u64:and": (U64, U64, "&"),
	"u64:or": (U64, U64, "|"),
	"u64:xor": (U64, U64, "^"),
}
ZERO_PREDICATES = {
	"eqz": ("eq", False),
	"not-eqz": ("not-eq", False),
	"ltz": ("lt", False),
	"not-ltz": ("not-lt", False),
	"gtz": ("lt", True),
	"not-gtz": ("not-lt", True),
	"lez": ("le", False),
}
SHIFT_OPS = {"shl": "<<", "shr": ">>"}
BYTE_DECODER_WIDTHS = {
	"u16:from-le-bytes": 2,
	"u16:from-be-bytes": 2,
	"u32:from-le-bytes": 4,
	"u32:from-be-bytes": 4,
	"u64:from-le-bytes": 8,
}


@dataclass(frozen=True)
class RecordField:
	kind: str | NativeType | Record | BufferType | FixedArrayType | Form
	c_name: str
	line: int = 0


@dataclass
class DropHook:
	name: str
	line: int
	target: Function | None = None
	retained: tuple[str, str] | None = None


# Scoped handles retain one reader or an exclusive claim on a record or range.
class ScopeKind(Enum):
	READER = "scoped-loan"
	ITEM = "scoped-item"
	RANGE = "scoped-items"


# Record equality follows the defining declaration, including across file scopes.
@dataclass(eq=False, frozen=True)
class Record:
	c_name: str
	fields: dict[str, RecordField]
	native: bool = False
	payload_variants: tuple[tuple[str, str | None], ...] | None = None
	tag_variants: tuple[str, ...] | None = None
	shared: bool = False
	deferred: bool = False
	scope: ScopeKind | None = None
	drop_hook: DropHook | None = None
	synchronized: tuple[str, str] | None = None


NamedType = Record | NativeType


@dataclass(frozen=True)
class RecordRef:
	record: Record
	writable: bool = False


@dataclass(frozen=True)
class NativeCallback:
	params: tuple[str | RecordRef | NativeType, ...]
	result: str | NativeType


@dataclass(frozen=True)
class NativeRef:
	owner: NativeType
	writable: bool = False


@dataclass(frozen=True)
class NativePointerOwner:
	owner: NativeType


@dataclass(frozen=True)
class NativeStorage:
	owner: NativeType


@dataclass(frozen=True)
class NativePlaceRef:
	kind: str | NamedType | NativeStorage
	writable: bool


@dataclass(frozen=True)
class BufferType:
	access: str
	element: str | NamedType | BufferType


@dataclass(frozen=True)
class OptionalOwner:
	payload: BufferType


@dataclass(frozen=True)
class OptionalView:
	payload: BufferType


@dataclass(frozen=True)
class OptionalRecord:
	payload: Record


@dataclass(frozen=True)
class OptionalScalar:
	"""Retain the compiler-used 32-bit payload independently of optional presence."""
	payload: str


@dataclass(frozen=True)
class FixedArrayType:
	element: str | Record
	count: int


Type = (str | NamedType | RecordRef | NativeCallback | NativeRef | NativePointerOwner | NativeStorage | NativePlaceRef |
	BufferType | OptionalOwner | OptionalView | OptionalRecord | OptionalScalar | FixedArrayType)


_BYTE_VIEW = BufferType(SHARED, U8)
_MUT_BYTE_VIEW = BufferType(MUT, U8)
_OWNED_BYTE_ROW = BufferType(OWNED, U8)
_C_STRING_ROWS = BufferType(SHARED, _OWNED_BYTE_ROW)
_OWNED_STRING_ROWS = BufferType(OWNED, _OWNED_BYTE_ROW)
_HOST_ARGV = BufferType(SHARED, _BYTE_VIEW)


@dataclass(frozen=True)
class Value:
	kind: Type
	c: str
	constant_bytes: bytes | None = None


@dataclass(eq=False)
class Binding:
	value: Value
	writable: bool = False
	native: bool = False
	snapshot_vector: bool = False
	sealed_field: bool = False
	native_constant: tuple[str, str] | None = None


@dataclass
class LoopScope:
	depth: int
	incoming: set[Binding]
	break_moved: set[Binding] = field(default_factory=set)
	found_break: bool = False


@dataclass(frozen=True)
class ModuleValue:
	binding: Binding
	initializer: str | bytes


@dataclass(frozen=True)
class Function:
	c_name: str
	params: tuple[tuple[str, Type], ...]
	result: Type
	body: Form
	is_entry: bool = False


@dataclass(frozen=True)
class NativeStringResult:
	release: str | None = None
	field: str | None = None
	extent: str | None = None


class NativeEffect(Enum):
	ACQUIRE = "c-ext-acquire"
	RELEASE = "c-ext-release"
	WAIT = "c-ext-condition-wait"
	NOTIFY = "c-ext-condition-notify"
	EXIT = "c-ext-process-exit"


@dataclass(frozen=True)
class NativeFunction:
	c_name: str
	params: tuple[tuple[str, Type], ...]
	result: Type
	byte_extents: tuple[tuple[int, int | None, int], ...]
	nonnull_bytes: tuple[int, ...]
	c_strings: tuple[int, ...]
	c_string_views: tuple[int, ...]
	null_only: frozenset[int]
	nullable: frozenset[int]
	initializers: frozenset[int]
	snapshot: NativeStringResult | None
	text_field: NativeStringResult | None
	macro: bool
	variadic_start: int | None
	selected_tail: tuple[int, dict[tuple[str, str], tuple[Node, ...]]] | None
	constants: dict[int, str]
	array_extents: tuple[tuple[int, int | str], ...]
	vectors: tuple[int, ...]
	static_strings: frozenset[int]
	effect: NativeEffect | None = None


@dataclass(frozen=True)
class TraitOperation:
	target: Atom
	receiver: Type | None


@dataclass(frozen=True)
class Module:
	filename: str
	function_index: int
	records: dict[str, Record] = field(default_factory=dict)
	function_declarations: dict[str, Form] = field(default_factory=dict)
	uses: list[Form] = field(default_factory=list)
	type_bindings: dict[str, NamedType] = field(default_factory=dict)
	functions: dict[str, Function] = field(default_factory=dict)
	bindings: dict[str, Function | NativeFunction] = field(default_factory=dict)
	values: dict[str, ModuleValue] = field(default_factory=dict)
	value_bindings: dict[str, Binding] = field(default_factory=dict)
	syntax: Form | None = None
	environment: CompileTimeEnvironment = field(default_factory=CompileTimeEnvironment.capture, repr=False)
	traits: dict[str, Form] = field(default_factory=dict)
	trait_bindings: dict[str, Form] = field(default_factory=dict)
	implementations: list[Form] = field(default_factory=list)
	operations: dict[tuple[Record, str], TraitOperation] = field(default_factory=dict)
	templates: dict[tuple[str, str], Form] = field(default_factory=dict)


# Identify values whose storage must transfer or be released.
def owns(kind: Type) -> bool:
	# A present optional record owns exactly the active payload.
	if isinstance(kind, OptionalRecord):
		return owns(kind.payload)
	# By-value records release their owned fields recursively.
	if isinstance(kind, Record):
		return any(owns(field.kind) for field in kind.fields.values())
	return isinstance(kind, (OptionalOwner, NativePointerOwner, NativeStorage)) or (isinstance(kind, BufferType) and kind.access == OWNED)


# Scalars and records without owners can be read by value.
def copyable(kind: Type) -> bool:
	# A present optional value copies only its already copyable canonical payload.
	if isinstance(kind, (OptionalRecord, OptionalScalar)):
		return copyable(kind.payload)
	return (isinstance(kind, (Record, FixedArrayType, NativeType)) or kind in SCALAR_TYPES) and not owns(kind)


# Arrays and slices share descriptor layouts while values retain their native types.
def c_type(kind: Type) -> str:
	# The descriptor depends on the access mode and carries a typed element count.
	if isinstance(kind, BufferType):
		return C_TYPE[kind.access]
	# A record reference carries the qualified address of the original value.
	if isinstance(kind, RecordRef):
		qualifier = "" if kind.writable else "const "
		return f"{qualifier}{c_type(kind.record)} *"
	# Owned and borrowed handles share the exact pointer representation from their definition.
	if isinstance(kind, (NativePointerOwner, NativeRef)):
		return kind.owner.c_name
	# A C storage owner keeps the C object and its activation state together.
	if isinstance(kind, NativeStorage):
		return "wvrt_c_storage *"
	# A native object loan points at the exact caller-owned type.
	if isinstance(kind, NativePlaceRef):
		# Qualify the whole underlying object, including when its native type is a pointer typedef.
		if isinstance(kind.kind, NativeStorage):
			native = kind.kind.owner.c_name
			return f"{native} *" if kind.writable else f"const __typeof__({native}) *"
		qualifier = "" if kind.writable else "const "
		return f"{qualifier}{c_type(kind.kind)} *"
	# A borrowed optional keeps presence separate from its non-owning mutable descriptor.
	if isinstance(kind, OptionalView):
		return "wvrt_optional_mut_slice"
	# An optional record uses one wrapper per canonical payload declaration.
	if isinstance(kind, OptionalRecord):
		return f"{kind.payload.c_name}_optional"
	# Each compiler-used 32-bit scalar optional gets a private presence/value wrapper.
	if isinstance(kind, OptionalScalar):
		return f"wv_seed_optional_{kind.payload}"
	# A nullable owner uses the same pointer ABI as its payload.
	if isinstance(kind, OptionalOwner):
		return c_type(kind.payload)
	# Inline arrays are passed by value through their generated C type.
	if isinstance(kind, FixedArrayType):
		element = kind.element.c_name if isinstance(kind.element, Record) else kind.element
		return f"wv_seed_fixed_{element}_{kind.count}"
	return kind.c_name if isinstance(kind, (Record, NativeType)) else C_TYPE[kind]


# Normalize one shared prefix around its complete existing place or receiver word.
def shared_borrow_form(node: Node) -> Node:
	# Type readers and opaque metadata never call this value-only normalizer.
	if isinstance(node, Atom) and not node.quoted and node.text.startswith("&"):
		operand = node.text[1:]
		root, separator, operations = operand.partition(".")
		# Reuse the established path and operation alphabets without accepting partial words.
		if INDEX_BASE.fullmatch(root) and (not separator or INDEX_SUFFIX.fullmatch("." + operations)):
			return Form("&", (Atom(operand, node.line),), node.line, tag_line=node.line)
	return node


# Boolean literal keywords cannot introduce a value binding.
def value_identifier(node: Node) -> str:
	name = identifier(node)
	if name in ("true", "false"):
		raise SourceError(node.line)
	return name


# Normalize Boolean keywords, compiler-used bounds and suffixed integers to existing typed forms.
def value_form(node: Node) -> Form:
	# Quoted strings and other atoms retain the ordinary form check.
	if isinstance(node, Atom) and not node.quoted:
		if node.text in ("true", "false"):
			return Form(BOOL, (node,), node.line)
		bound = INTEGER_BOUNDS.get(node.text)
		# Bound values retain the exact primitive type and the written source line.
		if bound is not None:
			kind, number = bound
			return Form(kind, (Atom(str(number), node.line),), node.line)
		literal = INTEGER_SUFFIX.fullmatch(node.text)
		# Reuse the typed form's range check and C emission.
		if literal is not None and literal[2] in SCALAR_LIMITS:
			return Form(literal[2], (Atom(literal[1], node.line),), node.line)
	return checked_form(node)


# Validate a typed integer literal before emitting its C spelling.
def read_integer_literal(node: Form) -> Value:
	literal, = form(node, arity=1).operands
	# The grammar limits the radix, digits, and sign before Python parses the value.
	if not isinstance(literal, Atom) or literal.quoted or not INTEGER_LITERAL.fullmatch(literal.text):
		raise SourceError(node.line)
	low, high = SCALAR_LIMITS[node.tag]
	hexadecimal = literal.text.removeprefix("-").startswith(("0x", "0X"))
	# An unsigned hexadecimal literal cannot carry a minus, even for zero.
	if hexadecimal and low == 0 and literal.text.startswith("-"):
		raise SourceError(node.line)
	# Convert both radices to the same decimal C spelling.
	try:
		number = int(literal.text, 16 if hexadecimal else 10)
	except ValueError:
		raise SourceError(node.line) from None
	# Check the declared type before handing the literal to C.
	if not low <= number <= high:
		raise SourceError(node.line)
	# C parses a leading minus separately, so spell the lowest signed word as a macro.
	if node.tag == I64:
		return Value(I64, "INT64_MIN" if number == low else f"INT64_C({number})")
	macro = UNSIGNED_LITERAL_MACROS.get(node.tag)
	spelling = str(number) if macro is None else f"{macro}({number})"
	return Value(node.tag, spelling)


# Read an inline scalar or copyable Wove record array with an exact nonnegative extent.
def read_fixed_array_type(node: Node, records: dict[str, NamedType] | None = None) -> FixedArrayType:
	element_node, count_node = checked_form(node, "[]", 2).operands
	name = identifier(element_node)
	element = (records or {}).get(name, name)
	# Native layouts and ownership-bearing elements stay outside this bootstrap slice.
	if element not in SCALAR_TYPES and not (
		isinstance(element, Record) and not element.native and copyable(element)
	):
		raise SourceError(element_node.line)
	# Bare decimal extents use the array's contextual u32 type.
	if isinstance(count_node, Atom) and not count_node.quoted and re.fullmatch(r"[0-9]+", count_node.text):
		digits = count_node.text.lstrip("0") or "0"
		# Bound the spelling before Python parses an arbitrarily long integer.
		if len(digits) > 10 or (count := int(digits)) > SCALAR_LIMITS[U32][1]:
			raise SourceError(count_node.line)
	# Explicit constants retain their exact declared unsigned type.
	else:
		literal = value_form(count_node)
		# Signed and wider integer extents do not convert implicitly.
		if literal.tag != U32:
			raise SourceError(count_node.line)
		read_integer_literal(literal)
		magnitude, = form(literal, arity=1).operands
		count = int(magnitude.text, 16 if magnitude.text.startswith(("0x", "0X")) else 10)
	return FixedArrayType(element, count)


# Accept the scalar literals available in static array initializers.
def read_scalar_literal(node: Form) -> Value:
	# Validate boolean literals independently of integer ranges.
	if node.tag == BOOL:
		literal, = form(node, arity=1).operands
		spelling = identifier(literal)
		# The boolean domain has two named values.
		if spelling not in ("true", "false"):
			raise SourceError(literal.line)
		return Value(BOOL, spelling)
	# Static data cannot evaluate arbitrary expressions.
	if node.tag not in SCALAR_LIMITS:
		raise SourceError(node.line)
	return read_integer_literal(node)


# Resolve a fixed initializer's shape and element operands before lowering it.
def fixed_array_initializer(
	node: Form, records: dict[str, NamedType] | None = None
) -> tuple[FixedArrayType, tuple[Node, ...]]:
	# The first operand supplies the element type and extent.
	if not node.operands:
		raise SourceError(node.line)
	kind = read_fixed_array_type(node.operands[0], records)
	elements = node.operands[1:]
	expected = kind.count if node.tag == "[]:new" else 1
	# A repetition takes one value, whereas an explicit initializer lists every element.
	if len(elements) != expected:
		raise SourceError(node.line)
	return kind, elements


# Emit a portable C initializer for an inline array's backing field.
def fixed_array_braces(elements: Iterator[str]) -> str:
	return "{{" + (", ".join(elements) or "0") + "}}"


# Keep a static repeat's C text bounded independently of its full u32 element count.
def fixed_array_repeat_braces(value: str, count: int) -> str:
	# Empty inline arrays still initialize their representation's placeholder byte.
	if count == 0:
		return "{{0}}"
	# Clang's range designator matches the native emitter's constant repeat representation.
	return "{{[0 ... " + str(count - 1) + "]=" + value + "}}"


# Track both the spelling used by the source and the resolved file used for reading.
def track_file(imports: dict[str, None], candidate: Path, target: Path, absolute: bool) -> None:
	# Use the same checkout-relative spelling as the generated C by default.
	for dependency in (candidate, target):
		name = os.path.normpath(dependency) if absolute else os.path.relpath(dependency)
		imports[name] = None


# Load static bytes relative to the declaring Wove file.
def read_embed(
	node: Form, filename: str, imports: dict[str, None] | None, constant_bytes: bytes | None = None
) -> bytes:
	operand, = form(node, "embed", 1).operands
	# A binding supplies immutable known bytes; its spelling never changes the embed site's base directory.
	if not isinstance(operand, Atom) or (not operand.quoted and constant_bytes is None):
		raise SourceError(operand.line)
	path = operand.text if operand.quoted else os.fsdecode(constant_bytes)
	# A path must have a file component and cannot carry a native string terminator.
	if "\0" in path or path.rsplit("/", 1)[-1] in ("", ".", ".."):
		raise SourceError(operand.line)
	candidate = Path(filename).resolve().parent / path
	# Resolve aliases for dependency tracking and read binary data without decoding it.
	try:
		target = candidate.resolve(strict=True)
		data = target.read_bytes()
	except (OSError, RuntimeError, ValueError):
		raise SourceError(operand.line) from None
	# Shared views use exact u32 lengths.
	if len(data) > SCALAR_LIMITS[U32][1]:
		raise SourceError(operand.line)
	# Track the asset through the same dependency channel as source imports.
	if imports is not None:
		track_file(imports, candidate, target, Path(filename).is_absolute())
	return data


# Read an immutable scalar or array without evaluating runtime expressions.
def read_module_value(
	node: Form, index: int, filename: str, imports: dict[str, None] | None,
	values: dict[str, ModuleValue], environment: CompileTimeEnvironment
) -> tuple[str, ModuleValue]:
	initializer, = form(node, "let", 1).operands
	name_node, = node.names
	name = value_identifier(name_node)
	c_name = f"wv_seed_binding_{index}"
	env_name = environment_name(node)
	# The seed supports the compiler's constant-string module fallback subset.
	if env_name is not None and (not isinstance(initializer, Atom) or not initializer.quoted):
		raise SourceError(initializer.line)
	# A quoted string supplies the exact bytes of a shared u8 slice.
	if isinstance(initializer, Atom) and initializer.quoted:
		# Reject string contents that cannot be represented as UTF-8.
		try:
			data = initializer.text.encode("utf-8")
		except UnicodeEncodeError:
			raise SourceError(initializer.line) from None
		# An environment selection cannot conceal an unrepresentable fallback view.
		if len(data) > SCALAR_LIMITS[U32][1]:
			raise SourceError(initializer.line)
		# Check the fallback before selecting another value of the same immutable byte-view type.
		if env_name is not None:
			selected = environment.read(env_name)
			# None denotes absence; zero bytes denote an explicitly empty selection.
			if selected is not None:
				data = selected
		# Slice lengths fit the unsigned u32 domain.
		if len(data) > SCALAR_LIMITS[U32][1]:
			raise SourceError(initializer.line)
		return name, ModuleValue(Binding(Value(_BYTE_VIEW, c_name, data)), data)
	literal = value_form(initializer)
	# An embedded asset supplies the same representation as a static byte string.
	if literal.tag == "embed":
		operand, = form(literal, arity=1).operands
		binding = values.get(operand.text) if isinstance(operand, Atom) and not operand.quoted else None
		constant = binding.binding.value.constant_bytes if binding is not None else None
		data = read_embed(literal, filename, imports, constant)
		return name, ModuleValue(Binding(Value(_BYTE_VIEW, c_name, data)), data)
	# Static inline arrays carry their own element storage.
	if literal.tag in ("[]:new", "[]:repeat"):
		kind, elements = fixed_array_initializer(literal)
		values = []
		# Check each literal against the element type before constructing the C initializer.
		for element in elements:
			value = read_scalar_literal(value_form(element))
			# Array initialization does not convert element values.
			if value.kind != kind.element:
				raise SourceError(element.line)
			values.append(value.c)
		items = fixed_array_braces(iter(values)) if literal.tag == "[]:new" else fixed_array_repeat_braces(values[0], kind.count)
		return name, ModuleValue(Binding(Value(kind, c_name)), items)
	value = read_scalar_literal(literal)
	return name, ModuleValue(Binding(Value(value.kind, c_name)), value.c)


# Give static bytes a read-only backing array and a shared view.
def static_byte_view(name: str, data: bytes) -> list[str]:
	lines = []
	items = "NULL"
	# An empty view needs no backing storage.
	if data:
		items = f"{name}_bytes"
		bytes_c = ", ".join(str(byte) for byte in data)
		lines.append(f"static const uint8_t {items}[{len(data)}] = {{{bytes_c}}};")
	lines.append(f"static const wvrt_slice {name} = {{{items}, {len(data)}, sizeof(uint8_t)}};")
	return lines


# Declare each module binding using its immutable storage representation.
def module_value_definition(declaration: ModuleValue) -> list[str]:
	value = declaration.binding.value
	initializer = declaration.initializer
	# A scalar or fixed array is stored directly in its declared C type.
	if isinstance(initializer, str):
		return [f"static const {c_type(value.kind)} {value.c} = {initializer};"]
	return static_byte_view(value.c, initializer)


# Record the field type names until the defining module has bound its imports.
def read_record(node: Form, index: int) -> tuple[str, Record]:
	fields_node, = form(node, "struct", 1).operands
	name_node, = node.names
	name = identifier(name_node)
	# Keep named records distinct from builtin value and loan types.
	if name in C_TYPE:
		raise SourceError(name_node.line)
	fields = {}
	# Retain the declaration order and source line of each field.
	for field_index, field_node in enumerate(checked_form(fields_node, "fields").operands):
		field = checked_form(field_node, arity=1)
		kind_node, = field.operands
		kind_node = type_prefix_form(kind_node)
		# An owned array field retains its element type form until imports bind.
		kind = kind_node if isinstance(kind_node, Form) and kind_node.tag in ("[]", "optional", "specialize", "&") else identifier(kind_node)
		# A field name is an ordinary identifier and selects exactly one member.
		if not IDENTIFIER.fullmatch(field.tag) or field.tag in fields:
			raise SourceError(field.line)
		fields[field.tag] = RecordField(kind, f"wv_field_{field_index}", kind_node.line)
	pragmas = list(native_pragmas(node))
	shared = any(item.tag == "shared" for item in pragmas)
	scopes = [ScopeKind(item.tag) for item in pragmas if item.tag in {kind.value for kind in ScopeKind}]
	if scopes and (len(scopes) != 1 or not shared):
		raise SourceError(node.line)
	deferred = any(item.tag == "deferred" for item in pragmas)
	synchronized = None
	hook = None
	# A constructor can arm only one cleanup operation.
	for item in pragmas:
		if item.tag == "synchronized":
			lock, data = map(identifier, checked_form(item, arity=2).operands)
			# Both projections must belong to this layout.
			if synchronized or lock == data or lock not in fields or data not in fields:
				raise SourceError(item.line)
			synchronized = lock, data
		elif item.tag == "drop":
			if hook is not None:
				raise SourceError(item.line)
			hook = DropHook(identifier(checked_form(item, "drop", 1).operands[0]), item.line)
	# Retained storage is released only after the join hook has consumed its native right.
	for item in pragmas:
		if item.tag == "retain":
			right, storage = map(identifier, checked_form(item, arity=2).operands)
			if not hook or hook.retained or right == storage or set(fields) != {right, storage}:
				raise SourceError(item.line)
			hook.retained = right, storage
	# Shared records have exactly one retained array descriptor.
	if deferred and (len(fields) != 1 or shared or hook or synchronized):
		raise SourceError(node.line)
	if shared and len(fields) != 1:
		raise SourceError(node.line)
	return name, Record(f"wv_seed_record_{index}", fields, shared=shared, deferred=deferred, scope=scopes[0] if scopes else None, drop_hook=hook, synchronized=synchronized)


# Give each named record a distinct C type with its fields in declaration order.
def record_definition(record: Record) -> list[str]:
	# A fieldless enum retains nominal identity without adding record or payload storage.
	if record.tag_variants is not None:
		return [f"typedef int32_t {record.c_name};", ""]
	# Several copyable alternatives share one native union derived from their authored payload schema.
	if record.payload_variants is not None:
		payloads = [record.fields[key] for _, key in record.payload_variants if key is not None]
		# Keep the existing single-payload outcome layout; multiple alternatives occupy one active union member.
		if len(payloads) > 1:
			members = [f"        {c_type(member.kind)} {member.c_name.rsplit('.', 1)[-1]};" for member in payloads]
			return ["typedef struct {", "    uint32_t wv_tag;", "    union {", *members,
				"    } wv_payload;", f"}} {record.c_name};", ""]
	fields = [
		f"    {c_type(field.kind)} {field.c_name};"
		for field in record.fields.values()
	]
	# Match the callback slot of native deferred records.
	if record.deferred:
		template = Path(__file__).resolve().parent.parent / "runtime/templates/emit/record_drop.tmpl.c"
		fields.append(template.read_text(encoding="utf-8").split("@operation@", 1)[1].split("@operation-end@", 1)[0])
	# Clearing the whole moved value disarms its hook without inspecting the remaining fields.
	if record.drop_hook:
		fields.append("    bool wvrt_drop_live;")
	# C11 needs at least one member even when the Wove record has no fields.
	return ["typedef struct {", *(fields or ["    uint8_t wv_empty;"]), f"}} {record.c_name};", ""]


# Release record fields in reverse layout order and skip values without owners.
def drop_statements(kind: Type, expression: str) -> Iterator[str]:
	# Absent options own no native slots.
	if isinstance(kind, OptionalRecord) and owns(kind):
		yield f"if ({expression}.wvrt_present) {{"
		for statement in drop_statements(kind.payload, f"{expression}.wvrt_value"):
			yield f"    {statement}"
		yield "}"
	# Inline record members keep their original descriptors.
	elif isinstance(kind, Record):
		# Only the selected payload owns storage; empty variants never inspect their inactive field.
		if kind.payload_variants is not None:
			# Actual declaration ordinals select their own payload; inactive union members never acquire cleanup.
			for ordinal, (_, key) in enumerate(kind.payload_variants):
				# A unit alternative has no owned payload to release.
				if key is None:
					continue
				payload = kind.fields[key]
				statements = list(drop_statements(payload.kind, f"{expression}.{payload.c_name}"))
				# Copyable alternatives require no destructor or tag-specific cleanup code.
				if statements:
					yield f"if ({expression}.wv_tag == {ordinal}) {{"
					yield from (f"    {statement}" for statement in statements)
					yield "}"
			return

		# Fully initialized records run their checked hook before ordinary field cleanup.
		if kind.drop_hook:
			yield f"{kind.c_name}_cleanup(&({expression}));"
		# Each live handle releases one reference. Only the last release drops the array.
		if kind.shared:
			member, = kind.fields.values()
			yield f"wvrt_array_release({expression}.{member.c_name});"
			return
		# Each member recursively drops any owned values still in its slot.
		for member in reversed(kind.fields.values()):
			yield from drop_statements(member.kind, f"{expression}.{member.c_name}")
	# An absent or already moved pointer has no native destructor to call.
	elif isinstance(kind, NativePointerOwner):
		yield f"if ({expression} != NULL) {{"
		yield f"    (void)({kind.owner.pointer_drop})({expression});"
		yield "}"
	# Destroy only an initialized native object, then release its backing storage.
	elif isinstance(kind, NativeStorage):
		native = kind.owner.c_name
		drop = kind.owner.storage_drop
		yield f"if (wvrt_c_storage_active({expression})) {{"
		argument = f"({native} *)wvrt_c_storage_data({expression})"
		# Value storage releases the initialized identifier, including a zero identifier.
		if kind.owner.storage_mode is StorageMode.VALUE:
			argument = f"*({argument})"
		yield f"    (void)({drop})({argument});"
		yield "}"
		yield f"wvrt_c_storage_free({expression});"
	# Moved or absent array owners carry a null descriptor.
	elif owns(kind):
		yield f"wvrt_array_drop({expression});"


# Recognize only the scalar/byte-owner fields whose aggregate zero has the existing null-safe drop behavior.
def clearable_byte_record(kind: Type) -> bool:
	# Recurse through ordinary Wove records, never native objects, handles, optional slots or views.
	if isinstance(kind, Record):
		return not kind.native and all(clearable_byte_record(member.kind) for member in kind.fields.values())
	return kind == _OWNED_BYTE_ROW or kind in SCALAR_TYPES


# Limit projected transfers to the owning ordinary record used by the source/result compatibility wrapper.
def terminal_record_field(kind: Type) -> bool:
	return isinstance(kind, Record) and not kind.native and owns(kind) and clearable_byte_record(kind)


# Detached read fields reuse null-safe arrays and ordinary recursive record cleanup.
def detached_owner_field(kind: Type) -> bool:
	# Native resources and borrowed descriptors are outside this bootstrap transfer slice.
	if isinstance(kind, Record):
		return not kind.native and all(detached_owner_field(member.kind) or copyable(member.kind)
			for member in kind.fields.values())
	return isinstance(kind, BufferType) and kind.access == OWNED and (
		kind.element in (U8, I32, U32, BOOL) or isinstance(kind.element, Record) and not kind.element.native)


# Give an owning-record array one slot type and a destructor matching that type.
def record_slot_definition(record: Record) -> list[str]:
	name = record.c_name
	slot = f"{name}_slot"
	lines = [f"static inline void {name}_drop({name} *value) {{"]
	lines.extend(f"    {statement}" for statement in drop_statements(record, "(*value)"))
	lines.extend(["}", f"WVRT_DEFINE_OWNED_SLOT({name}, {slot}, {slot}_drop, {name}_drop)", ""])
	return lines


# Build a view from the named descriptor fields for calls and runtime macros.
def array_view(fields: str, access: str) -> str:
	return f"(({C_TYPE[access]}){{{fields}wvrt_items, {fields}wvrt_length, {fields}wvrt_element_size}})"


# Resolve the owned element layouts needed by the compiler's seed source.
def read_owned_element(node: Node, records: dict[str, NamedType]) -> str | Record | BufferType:
	# A receiver introduces a value even when its spelling matches a type.
	if isinstance(node, ReceiverAtom):
		raise SourceError(node.line)
	# The runtime has a recursive owner for one layer of byte rows.
	if isinstance(node, Form) and node.tag == "[]":
		child, = checked_form(node, "[]", 1).operands
		# The row runtime stores pointers to byte array owners.
		if identifier(child) == U8:
			return _OWNED_BYTE_ROW
		raise SourceError(child.line)
	name = identifier(node)
	element = records.get(name, name)
	# Scalars and declared records have native storage layouts.
	if element in (U8, I32, U32, U64, BOOL) or isinstance(element, Record):
		return element
	raise SourceError(node.line)


# Derive each option declaration from its retained payload type.
def optional_value_definition(kind: OptionalRecord | OptionalScalar) -> list[str]:
	return ["typedef struct {", "    bool wvrt_present;", f"    {c_type(kind.payload)} wvrt_value;",
		f"}} {c_type(kind)};", ""]


# Keep optional native resources inside ordinary, single-handle Wove wrappers.
def handle_record(kind: Type) -> bool:
	return (isinstance(kind, Record) and not kind.native and kind.payload_variants is None
		and len(kind.fields) == 1 and isinstance(next(iter(kind.fields.values())).kind, NativePointerOwner))


# Resolve record identity before specialization has necessarily completed every field layout.
def optional_record(kind: Type) -> bool:
	return isinstance(kind, Record) and not kind.native and (
		kind.payload_variants is None or copyable(kind))


# A present optional retains its canonical Wove payload and transfers any owned fields.
def read_optional_value(payload: Node, records: dict[str, NamedType]) -> OptionalRecord | OptionalScalar | None:
	kind = records.get(payload.text) if isinstance(payload, Atom) and not payload.quoted else None
	# Ordinary records and copyable enums share the existing presence wrapper.
	if optional_record(kind):
		return OptionalRecord(kind)
	# Other scalar, native and aggregate option payloads retain the seed's existing refusal.
	if isinstance(payload, Atom) and not payload.quoted and payload.text in (U32, I32) and payload.text not in records:
		return OptionalScalar(payload.text)
	return None


# Preserve the declared element type when an owned array may be absent.
def read_optional_owner(payload: Node, records: dict[str, NamedType]) -> OptionalOwner:
	element, = checked_form(payload, "[]", 1).operands
	return OptionalOwner(BufferType(OWNED, read_owned_element(element, records)))


# Read one array target under a permission without interning its owner shape.
def array_view_operand(node: Node) -> tuple[str, Node] | None:
	node = type_prefix_form(node)
	# Permission wrappers have one array target; named references use their own path.
	if not isinstance(node, Form) or node.tag not in ("&", "mut"):
		return None
	target, = checked_form(node, arity=1).operands
	target = type_prefix_form(target)
	# This seed slice retains its existing unbounded array descriptor subset.
	if not isinstance(target, Form) or target.tag != "[]":
		return None
	element, = checked_form(target, "[]", 1).operands
	return (SHARED if node.tag != "mut" else MUT), element


# Read only the optional mutable array-view form needed by the shared compiler source.
def read_optional_view(payload: Node, records: dict[str, NamedType]) -> OptionalView:
	view = array_view_operand(payload)
	# Other permissions and non-array references remain outside this seed slice.
	if view is None or view[0] != MUT:
		raise SourceError(payload.line)
	return OptionalView(BufferType(MUT, read_owned_element(view[1], records)))


# Read a value input or a shared or mutable view of a supported element.
def parameter_type(node: Node, records: dict[str, NamedType]) -> Type:
	node = type_prefix_form(node)
	# Optional values transfer their active payload. Borrowed options retain their view.
	if isinstance(node, Form) and node.tag == "optional":
		payload, = checked_form(node, "optional", 1).operands
		kind = read_optional_value(payload, records)
		return kind if kind is not None else read_optional_view(payload, records)
	# Copyable types are written as bare symbols.
	if isinstance(node, Atom) and not node.quoted:
		kind = records.get(node.text, node.text)
		# Records keep their identity and transfer if they carry ownership.
		if isinstance(kind, Record) or copyable(kind):
			return kind
	# Compiler-used byte and detached-job owners transfer their descriptor into the callee.
	if isinstance(node, Form) and node.tag == "[]":
		# Detached loader jobs use the existing nominal owning-record array layout.
		if len(node.operands) == 1:
			element, = node.operands
			kind = read_owned_element(element, records)
			# Other scalar and nested-array parameters remain outside this seed slice.
			if kind != U8 and not isinstance(kind, Record):
				raise SourceError(element.line)
			return BufferType(OWNED, kind)
		# Fixed-array value parameters keep the existing exact two-operand subset.
		return read_fixed_array_type(node, records)
	# Exact inline loans use the existing typed slice ABI and retain the caller's actual extent.
	if isinstance(node, Form) and node.tag in ("&", "mut"):
		target, = checked_form(node, arity=1).operands
		target = type_prefix_form(target)
		# Only the fixed-array form needs this path; ordinary views and record loans keep theirs.
		if isinstance(target, Form) and target.tag == "[]" and len(target.operands) == 2:
			fixed = read_fixed_array_type(target, records)
			return BufferType(SHARED if node.tag != "mut" else MUT, fixed.element)
	view = array_view_operand(node)
	# Ordinary record permissions preserve the original Wove storage through a pointer.
	if view is None:
		reference = checked_form(node, arity=1)
		# Named permission forms retain the address of their backing place.
		if reference.tag not in ("&", "mut"):
			raise SourceError(node.line)
		element_node, = reference.operands
		element = identifier(element_node)
		# The graph lookup cursor needs an exclusive reference to an ordinary i32 slot.
		if reference.tag == "mut" and element == I32:
			return NativePlaceRef(I32, True)
		record = records.get(element)
		# Other ordinary scalar references remain outside this seed slice.
		if not isinstance(record, Record) or record.native:
			raise SourceError(element_node.line)
		return RecordRef(record, reference.tag == "mut")
	access, element_node = view
	# Permit exactly one layer of shared byte descriptors through the host entry.
	row = array_view_operand(element_node)
	if access == SHARED and row is not None and row[0] == SHARED:
		if identifier(row[1]) == U8:
			return _HOST_ARGV
		raise SourceError(element_node.line)
	# The row owner uses the same pointer slots as its backing array.
	if isinstance(element_node, Form) and element_node.tag == "[]":
		return BufferType(access, read_owned_element(element_node, records))
	element = identifier(element_node)
	# Keep the declared element type as part of the slice type.
	if element not in SCALAR_TYPES and element not in records:
		raise SourceError(node.line)
	return BufferType(access, records.get(element, element))


# Resolve both ordinary and specialized trait signatures through the same ABI rules.
def read_signature(params_node: Form, returns_node: Form, records: dict[str, NamedType]) -> tuple[dict[str, Type], Type]:
	params = {}
	# Preserve parameter order for the generated C signature.
	for param in checked_form(params_node, "params").operands:
		field = checked_form(param, arity=1)
		# Each ordinary parameter name introduces a distinct binding.
		if not IDENTIFIER.fullmatch(field.tag) or field.tag in ("true", "false") or field.tag in params:
			raise SourceError(param.line)
		params[field.tag] = parameter_type(field.operands[0], records)
	return params, result_type(returns_node, records)


# Operation contracts and concrete functions use identical return rules, including void.
def result_type(returns_node: Form, records: dict[str, NamedType]) -> Type:
	result_node, = checked_form(returns_node, "returns", 1).operands
	# Array results retain their exact inline value or transferred owner representation.
	if isinstance(result_node, Form) and result_node.tag == "[]":
		# An exact extent keeps the result inline with the existing fixed value ABI.
		if len(result_node.operands) == 2:
			result = read_fixed_array_type(result_node, records)
		else:
			element_node, = checked_form(result_node, "[]", 1).operands
			result = BufferType(OWNED, read_owned_element(element_node, records))
	# Optional records retain their presence wrapper; optional array owners retain their nullable pointer.
	elif isinstance(result_node, Form) and result_node.tag == "optional":
		payload, = checked_form(result_node, "optional", 1).operands
		result = read_optional_value(payload, records) or read_optional_owner(payload, records)
	# Scalar results copy by value. Void has no return operand.
	else:
		result_name = identifier(result_node)
		result = records.get(result_name, result_name)
		# Borrowed results have no seed return representation.
		if result != VOID and not isinstance(result, Record) and not copyable(result):
			raise SourceError(result_node.line)
	return result


# Read the signature before lowering calls, including forward calls.
def read_function(
	name: str, node: Form, index: int, records: dict[str, NamedType], *, entry_module: bool
) -> Function:
	fields = {}
	# Keep each tagged field at its original line for validation and lowering.
	for child in node.operands:
		field = form(child)
		# An unknown or repeated field is invalid at that occurrence.
		if field.tag not in ("params", "returns", "body") or field.tag in fields:
			raise SourceError(field.line)
		fields[field.tag] = field
	# An absent slot has no field location, so use the declaration line.
	if len(fields) != 3:
		raise SourceError(node.line)
	params_node, returns_node, body_node = (fields[tag] for tag in ("params", "returns", "body"))

	params, result = read_signature(params_node, returns_node, records)
	entry = entry_module and name == "main"
	# The application entry implements the shared host argument ABI.
	if entry and (result != I32 or tuple(params.values()) != (_HOST_ARGV,)):
		raise SourceError(node.line)

	c_name = f"wv_seed_fn_{index}"
	return Function(c_name, tuple(params.items()), result, checked_form(body_node, "body"), entry)


# Encode a source filename as a C literal, including arbitrary path bytes.
def c_string(text: str) -> str:
	parts = ['"']
	# Keep the literal safe for C even when the filename contains special bytes.
	for byte in os.fsencode(text):
		# Print ordinary characters directly so source locations stay readable.
		if 32 <= byte <= 126 and byte not in b'"\\?':
			parts.append(chr(byte))
		# Use fixed-width escapes for quotes, trigraph characters, and nonprintable bytes.
		else:
			parts.append(f"\\{byte:03o}")
	parts.append('"')
	return "".join(parts)


# Give each parameter a C name independently of its source spelling.
def signature(function: Function) -> str:
	params = ", ".join(
		f"{c_type(kind)} wv_value_{index}"
		for index, (_, kind) in enumerate(function.params)
	)
	result = f"static {c_type(function.result)}"
	return f"{result} {function.c_name}({params or 'void'})"


class FunctionEmitter:
	# Initialize the function scope, C names, and ownership state.
	def __init__(
		self, function: Function, module: Module, fixed_arrays: set[FixedArrayType],
		owned_slots: set[Record], imports: dict[str, None] | None,
		optional_values: set[OptionalRecord | OptionalScalar] | None = None
	):
		self.function = function
		self.functions = module.bindings
		self.records = module.type_bindings
		self.operations = module.operations
		self.values = module.value_bindings
		self.filename = module.filename
		self.source = c_string(module.filename)
		self.fixed_arrays = fixed_arrays
		self.owned_slots = owned_slots
		self.indexed_callbacks = {}
		self.thread_callbacks = set()
		self.optional_values = optional_values if optional_values is not None else set()
		self.imports = imports
		self.lines = []
		self.scopes = [{}]
		# Scalar helper loans expose their caller's place to ordinary reads, writes and reborrows.
		for index, (name, kind) in enumerate(function.params):
			value = Value(kind, f"wv_value_{index}")
			writable = isinstance(kind, RecordRef) and kind.writable
			# Keep the pointer in the signature while binding the exact scalar lvalue inside the body.
			if isinstance(kind, NativePlaceRef) and kind.kind == I32:
				value = Value(I32, f"(*{value.c})")
				writable = kind.writable
			self.scopes[0][name] = Binding(value, writable=writable)
		self.next_value = len(function.params)
		self.protected: set[int] = set()
		self.moved: set[Binding] = set()
		self.loops: list[LoopScope] = []
		self.receiver_values: dict[int, Value] | None = None

	# Indent generated statements at the current lexical scope.
	def emit_line(self, line: str) -> None:
		self.lines.append("    " * len(self.scopes) + line)

	# Reserve a unique slot for the next emitted value.
	def value_slot(self, kind: Type) -> Value:
		# Body-only None/Some temporaries need the same canonical wrapper as declared fields and signatures.
		if isinstance(kind, (OptionalRecord, OptionalScalar)):
			self.optional_values.add(kind)
		name = f"wv_value_{self.next_value}"
		self.next_value += 1
		return Value(kind, name)

	# Evaluate each operation in source order before emitting its consumer.
	def temporary(self, kind: Type, expression: str) -> Value:
		value = self.value_slot(kind)
		self.emit_line(f"{c_type(kind)} {value.c} = {expression};")
		return value

	# Find the first visible declaration without checking its use.
	def find_binding(self, symbol: str) -> Binding | None:
		# The nearest declaration shadows any outer binding with the same name.
		for scope in reversed(self.scopes):
			binding = scope.get(symbol)
			# A moved binding still shadows an outer declaration.
			if binding is not None:
				return binding
		return self.values.get(symbol)

	# Resolve the nearest live binding at the written operand.
	def binding(self, node: Node, *, read: bool = False) -> Binding:
		binding = self.find_binding(identifier(node))
		# A vector snapshot is a fresh owner on each read and cannot be used as a named place.
		if binding is None or binding in self.moved or (binding.snapshot_vector and not read):
			raise SourceError(node.line)
		return binding

	# Normalize only compiler-used binding and field assignment spellings before receiver value lookup.
	def assignment_form(self, node: Node) -> Node:
		# Indexed and computed receivers retain their existing canonical place restrictions.
		if not isinstance(node, Form) or isinstance(node, IndexedReceiver):
			return node
		# A second explicit operand belongs to the existing array-element operation.
		if len(node.operands) != 1 or not node.tag.endswith(".set"):
			return node
		place = node.tag[:-4]
		# Preserve arbitrary words and other operation chains rather than reserving a suffix globally.
		if not all(IDENTIFIER.fullmatch(part) for part in place.split("/")):
			return node
		return replace(node, tag="set", operands=(Atom(place, node.tag_line), *node.operands))

	# Normalize field paths and type-directed receivers to their canonical forms.
	def access_form(self, node: Node) -> Node:
		node = shared_borrow_form(node)
		# Inferred heads select the same canonical operation as a typed receiver.
		if isinstance(node, Form) and node.tag.startswith(":"):
			return self.inferred_form(node)
		# Index reads reuse canonical typed evaluation; the isolated probe publishes no runtime work.
		if isinstance(node, IndexedReceiver):
			receiver = node.receiver
			assert receiver is not None
			probe = self.receiver_probe()
			kind = probe.expression(receiver).kind
			# Chained unary prefixes retain the existing receiver probe and once-only lowering.
			for operation in node.operations[:-1]:
				receiver = self.receiver_form(kind, operation, receiver,
					Form(operation, (), node.line, tag_line=node.tag_line))
				value = probe.expression(receiver)
				probe.receiver_values[id(receiver)] = value
				kind = value.kind
			return self.receiver_form(kind, node.operations[-1], receiver, node)
		is_atom = isinstance(node, Atom)
		# Quoted text keeps its spelling even when it looks like a path or operation.
		if is_atom and node.quoted:
			return node
		spelling = node.text if is_atom else node.tag
		line = node.line if is_atom else node.tag_line
		qualifier, separator, operation = spelling.partition(":")
		# Associated trait functions resolve to the checked local implementation.
		if separator and not is_atom and isinstance(record := self.records.get(qualifier), Record):
			method = self.operations.get((record, operation))
			# Receiver methods require an instance.
			if method is not None and method.receiver is None:
				return replace(node, tag="call", operands=(method.target, *node.operands))
		# Typed aliases retain the same legacy handler and cannot relabel a bitwise result as Boolean.
		alias = boolean_alias(operation) if separator else None
		# A typed alias selects its original handler before ordinary operand checking.
		if alias is not None and not is_atom:
			# The marker cannot turn an integer bitwise result into a Boolean operation.
			if alias in {"and", "or", "not"} and qualifier != BOOL:
				raise SourceError(line)
			return replace(node, tag=f"{qualifier}:{alias}")
		# Nominal operations retain the canonical constructor's existing type lookup and eligibility.
		if separator and operation in {"new", "alloc"} and IDENTIFIER.fullmatch(qualifier) and qualifier not in {"struct", "enum"} and (qualifier, operation) != ("native", "alloc"):
			# Bare allocation and parenthesized construction share the canonical operand shape.
			if is_atom:
				node = Form(spelling, (), line, tag_line=line)
			return replace(node, tag=f"struct:{operation}", operands=(Atom(qualifier, line), *node.operands))
		name, *operations = spelling.split(".")
		# Canonical forms and ordinary atoms need no projection.
		if not operations and (not is_atom or "/" not in name):
			return node
		root, *fields = name.split("/")
		bound = root in INTEGER_BOUNDS and not fields
		boolean = root in ("true", "false") and not fields
		# The seed needs only the typed spellings used by compiler source adoption.
		literal = INTEGER_SUFFIX.fullmatch(root) if not fields else None
		typed_literal = literal is not None and literal[2] in {I32, U32, I64, U64, U8}
		# Bindings and compiler-used bounds project only complete receiver identifiers.
		if not (bound or boolean or typed_literal or IDENTIFIER.fullmatch(root)) or not all(IDENTIFIER.fullmatch(field) for field in fields):
			return node
		# Each dot introduces exactly one complete operation name.
		if not all(RECEIVER_OPERATION.fullmatch(operation) for operation in operations):
			return node

		line = node.line if is_atom else node.tag_line
		receiver: Node = ReceiverAtom(root, line) if operations and not (bound or boolean or typed_literal) else Atom(root, line)
		# Each segment projects a field of the preceding value or place.
		for field in fields:
			receiver = Form("struct:get", (receiver, Atom(field, line)), line, tag_line=line)
		# A plain field path has no operation suffix.
		if not operations:
			return receiver

		# A bare receiver atom has no written operands after its receiver.
		if is_atom:
			node = Form(spelling, (), line, tag_line=line)
		# A path starts from a named place. Looking up its declared member type has no effects.
		if fields:
			_, value = self.project(receiver, named=True)
			kind = value.kind
		# A compiler-used bound is a typed literal, including at the root of a chain.
		elif bound:
			kind = INTEGER_BOUNDS[root][0]
		elif boolean:
			kind = BOOL
		elif typed_literal:
			kind = read_integer_literal(value_form(receiver)).kind
		else:
			kind = self.binding(receiver, read=True).value.kind
		# Each prefix is checked as an ordinary unary expression in an isolated emitter.
		if len(operations) > 1:
			probe = self.receiver_probe()
			# Actual lowering still sees the original nested forms and evaluates them once.
			for operation in operations[:-1]:
				receiver = self.receiver_form(kind, operation, receiver, Form(operation, (), line, tag_line=line))
				value = probe.expression(receiver)
				probe.receiver_values[id(receiver)] = value
				kind = value.kind
		return self.receiver_form(kind, operations[-1], receiver, node)

	# Resolve the first operand's type without publishing evaluation or reading an owner as a value.
	def inferred_form(self, node: Form) -> Form:
		# Whole-place replacement must also restore a moved owner without reading its old value.
		if node.tag == ":set" and len(node.operands) == 2:
			return replace(node, tag="set")
		# An operation requires a receiver before its canonical handler checks the remaining operands.
		if not node.operands:
			raise SourceError(node.line)
		receiver, *operands = node.operands
		operation = node.tag[1:]
		# Ready operations borrow the original named pool slot without reading its owner as a value.
		if operation in ("has-ready", "pop-ready"):
			kind = self.binding(receiver, read=True).value.kind
		# Array observations and mutation retain the existing named-place and ownership checks.
		elif operation in ("len", "set", "push", "remove", "truncate"):
			_, value = self.project(receiver, named=True)
			kind = value.kind
		# Optional binding receivers reuse their declared type without reading or consuming the owner.
		elif operation in ("is-null", "none?", "some?", "unwrap"):
			# An immediate native pointer result is observed without creating an owner.
			if operation == "is-null" and isinstance(receiver, Form):
				kind = self.receiver_probe().expression(receiver).kind
			elif isinstance(receiver, Form) and receiver.tag == "struct:get":
				_, value = self.receiver_probe().project(receiver)
				kind = value.kind
			else:
				kind = self.binding(receiver, read=True).value.kind
		# Projection can inspect an array owner or compute a copyable record without publishing effects.
		elif operation == "get":
			_, value = self.receiver_probe().project(receiver)
			kind = value.kind
		else:
			kind = self.receiver_probe().expression(receiver).kind
		return self.receiver_form(kind, operation, receiver, replace(node, operands=tuple(operands)))

	# Reuse checked conversion for the native-source receivers adopted by compiler source.
	def receiver_form(self, kind: Type, operation: str, receiver: Node, node: Form) -> Form:
		# Authored inferred and receiver operations require the Boolean marker; integer bits keep their names.
		if requires_boolean_marker(operation, logical=kind == BOOL):
			raise SourceError(node.tag_line)
		alias = boolean_alias(operation)
		# Logical aliases require bool; comparison aliases still use the existing typed handlers.
		if alias is not None:
			# The resolved receiver must already be Boolean for a logical alias.
			if alias in {"and", "or", "not"} and kind != BOOL:
				raise SourceError(node.tag_line)
			operation = alias
		# Pass the implicit receiver through ordinary borrow and call checking.
		record = kind.record if isinstance(kind, RecordRef) else kind
		if isinstance(record, Record) and (method := self.operations.get((record, operation))) and method.receiver is not None:
			# A borrowed self parameter takes the address of the original place.
			if isinstance(method.receiver, RecordRef):
				receiver = Form("&mut" if method.receiver.writable else "&", (receiver,), node.line, tag_line=node.tag_line)
			return replace(node, tag="call", operands=(method.target, receiver, *node.operands))
		# Native conversions retain their existing explicit destination handling.
		if isinstance(kind, NativeType) and operation in {"to-i32", "to-u32", "to-i64", "to-u64"}:
			tag = "int:convert"
			operands = (Atom(operation[3:], node.tag_line), receiver, *node.operands)
		else:
			tag = self.receiver_tag(kind, operation, node.tag_line)
			operands = (receiver, *node.operands)
		return Form(tag, operands, node.line, node.metadata, node.names, node.tag_line)

	# Select the qualified namespace owned by the receiver type.
	def receiver_tag(self, kind: Type, operation: str, line: int) -> str:
		# Once the family is known, the canonical handler checks the operation and its operands.
		if isinstance(kind, (BufferType, FixedArrayType)):
			family = "[]"
		elif isinstance(kind, Record) and kind.tag_variants is not None and operation in {"eq", "not-eq"}:
			family = "enum"
		elif isinstance(kind, (Record, RecordRef)):
			family = "struct"
		elif (isinstance(kind, (OptionalOwner, NativePointerOwner, NativeStorage))
			or isinstance(kind, NativeType) and kind.scoped_pointer) and f"owner:{operation}" == OWNER_NULL_OPERATION:
			family = "owner"
		elif isinstance(kind, (OptionalOwner, OptionalView, OptionalRecord, OptionalScalar)):
			family = "optional"
		elif kind in SCALAR_TYPES and not operation.startswith("from-"):
			family = kind
		else:
			raise SourceError(line)
		return f"{family}:{operation}"

	# Check prefix types without publishing C, taking owners, or editing the live emitter.
	def receiver_probe(self) -> FunctionEmitter:
		probe = copy(self)
		probe.lines = []
		probe.scopes = [scope.copy() for scope in self.scopes]
		probe.moved = self.moved.copy()
		probe.loops = self.loops.copy()
		probe.fixed_arrays = set()
		probe.owned_slots = set()
		probe.imports = self.imports.copy() if self.imports is not None else None
		probe.receiver_values = {}
		return probe

	# Contextualize only a direct integer at the seed's existing array u32 operand sites.
	def array_u32(self, node: Node) -> Value:
		# Reuse the seed's exact literal grammar and range checker without typing names or nested expressions.
		if isinstance(node, Atom) and not node.quoted and INTEGER_LITERAL.fullmatch(node.text):
			node = Form(U32, (node,), node.line, tag_line=node.line)
		return self.typed(node, U32)

	# Require the exact result type at the operation that consumes it.
	def typed(self, node: Node, kind: Type) -> Value:
		value = self.expression(node)
		# Scalar arithmetic and calls need an explicit conversion between types.
		if value.kind != kind:
			raise SourceError(node.line)
		return value
	# Resolve the binding and descriptor for a permitted array access.
	def array_access(self, node: Node, line: int, writable: bool = False) -> tuple[Binding, BufferType, str]:
		node = self.access_form(node)
		# A selected byte row can serve directly as a read-only array receiver.
		if isinstance(node, Form) and node.tag == "[]:get" and not writable:
			value = self.typed(node, _BYTE_VIEW)
			return Binding(value), _BYTE_VIEW, value.c + "."
		binding, value = self.project(node, named=True)
		kind = value.kind
		# Inline arrays can be accessed through a temporary view of their storage.
		if isinstance(kind, FixedArrayType):
			view = self.fixed_view(binding, value, writable, line)
			return binding, view.kind, view.c + "."
		# Only array owners and views carry an element descriptor.
		if not isinstance(kind, BufferType):
			raise SourceError(line)
		owned = kind.access == OWNED
		# Writes require the owner's mutable binding or an exclusive parameter.
		if writable and not (binding.writable if owned else kind.access == MUT):
			raise SourceError(line)
		return binding, kind, value.c + ("->" if owned else ".")

	# Form a view of the projected inline storage while retaining its root mutability.
	def fixed_view(self, binding: Binding, value: Value, exclusive: bool, line: int) -> Value:
		kind = value.kind
		# Only a mutable local permits exclusive access to its inline storage.
		if exclusive and not binding.writable:
			raise SourceError(line)
		access = MUT if exclusive else SHARED
		view = BufferType(access, kind.element)
		return self.temporary(view,
			f"({C_TYPE[access]}){{{value.c}.items, {kind.count}, sizeof({c_type(kind.element)})}}")

	# Index a typed C element only after the runtime verifies the signed index.
	def typed_element(
		self, fields: str, element: Type, index: Value, line: int, *, writable: bool = False
	) -> str:
		native = c_type(element)
		pointer = native if writable else f"const {native}"
		offset = f"wvrt_slice_offset({fields}wvrt_length, {index.c}, {self.site(line)})"
		return f"(({pointer} *){fields}wvrt_items)[{offset}]"

	# Supply the source line to runtime checks emitted for this operation.
	def site(self, line: int) -> str:
		return f"(wvrt_location){{{self.source}, {line}, 1}}"

	# Register a call loan or infer a local array view without taking ownership.
	def borrow(self, node: Node, kind: BufferType | None) -> Value:
		node = shared_borrow_form(node)
		exclusive = kind.access == MUT if kind is not None else isinstance(node, Form) and node.tag == "&mut"
		tag = "&mut" if exclusive else "&"
		target, = checked_form(node, tag, 1).operands
		target = self.access_form(target)
		# A byte row can be borrowed directly from either kind of outer view.
		if not exclusive and kind in (None, _BYTE_VIEW) and isinstance(target, Form) and target.tag == "[]:get":
			receiver, subscript = checked_form(target, "[]:get", 2).operands
			binding, rows, fields = self.array_access(receiver, target.line)
			# Only the supported row descriptors have a lowered borrowed representation.
			if rows.element not in (_BYTE_VIEW, _OWNED_BYTE_ROW):
				raise SourceError(target.line)
			index = self.array_u32(subscript)
			# The host already provides a descriptor per argument.
			if rows.element == _BYTE_VIEW:
				return self.temporary(_BYTE_VIEW, self.typed_element(fields, _BYTE_VIEW, index, target.line))
			view = array_view(fields, SHARED)
			return self.temporary(_BYTE_VIEW,
				f"wvrt_array_borrow_row_at_span({view}, {index.c}, -1, {target.line}, {target.line})")
		source = target
		range_bounds = None
		# A range projects a half-open part of the named source.
		if isinstance(target, Form) and target.tag == "[]:range":
			# Plain-record call ranges reuse the existing strided descriptor path.
			if kind is not None and kind.element != U8:
				element = kind.element
				plain_record = isinstance(element, Record) and not element.native and copyable(element)
				# Other nonbyte call ranges retain their existing bootstrap boundary.
				if not plain_record:
					raise SourceError(node.line)
			source, start, end = form(target, arity=3).operands
			range_bounds = (start, end)
		binding, origin = self.project(source, named=True, indexed_shared=not exclusive and range_bounds is None)
		origin_kind = origin.kind
		# Trusted compiler locals retain ordinary record addresses without acquiring owned fields.
		if kind is None and not exclusive and range_bounds is None:
			# An ordinary record lends its existing storage rather than a copied aggregate.
			if isinstance(origin_kind, Record) and not origin_kind.native:
				return self.temporary(RecordRef(origin_kind, False), f"&({origin.c})")
			# Reborrowing a record reference keeps its pointer and removes write permission.
			if isinstance(origin_kind, RecordRef) and not origin_kind.record.native:
				return self.temporary(RecordRef(origin_kind.record, False), origin.c)
		# A local borrow retains the element type of its backing descriptor.
		if kind is None:
			# Infer the local view only from a typed array descriptor.
			if not isinstance(origin_kind, BufferType):
				raise SourceError(node.line)
			kind = BufferType(MUT if exclusive else SHARED, origin_kind.element)
			# Mutable ranges retain the existing byte-only helper contract.
			if exclusive and range_bounds is not None and kind.element != U8:
				raise SourceError(node.line)
		# The loan and its source must agree on the exact element type.
		if not isinstance(origin_kind, (BufferType, FixedArrayType)) or origin_kind.element != kind.element:
			raise SourceError(node.line)
		# Inline storage requires a descriptor before it can be projected.
		if isinstance(origin_kind, FixedArrayType):
			view = self.fixed_view(binding, origin, exclusive, node.line)
			# Whole-place borrows can use the descriptor directly.
			if range_bounds is None:
				return view
			fields = view.c + "."
		# Owners and received views already carry a descriptor.
		else:
			owned = origin_kind.access == OWNED
			writable = binding.writable if owned else origin_kind.access == MUT
			# Exclusive access comes from a writable owner or a mutable slice type.
			if exclusive and not writable:
				raise SourceError(node.line)
			fields = origin.c + ("->" if owned else ".")

		# Evaluate both endpoints in source order before selecting the checked runtime helper.
		if range_bounds is not None:
			start = self.array_u32(range_bounds[0])
			end = self.array_u32(range_bounds[1])
			# The byte helper keeps the seed's path-and-line runtime diagnostic.
			if kind.element == U8:
				helper = "wvrt_mut_slice_range_u8" if exclusive else "wvrt_slice_range_u8"
				expression = (
					f"{helper}({fields}wvrt_items, {fields}wvrt_length, "
					f"{start.c}, {end.c}, {self.site(target.line)})"
				)
			# The typed helper advances by each element's descriptor stride.
			else:
				view = array_view(fields, MUT if exclusive else SHARED)
				helper = "wvrt_mut_slice_range_at_span" if exclusive else "wvrt_slice_range_at_span"
				expression = f"{helper}({view}, {start.c}, {end.c}, -1, {target.line}, {target.line})"
		# A whole-place borrow keeps the original pointer and extent.
		else:
			expression = (
				f"({C_TYPE[kind.access]}){{{fields}wvrt_items, "
				f"{fields}wvrt_length, {fields}wvrt_element_size}}"
			)
		value = self.temporary(kind, expression)
		# A whole shared loan of an immutable constant preserves its static payload facts.
		constant = origin.constant_bytes if range_bounds is None and not exclusive and not binding.writable else None
		return Value(value.kind, value.c, constant)

	# Capture a checked element address while retaining its original array binding.
	def indexed_record_place(self, target: Form, kind: RecordRef | None = None) -> tuple[Binding, Value]:
		receiver, subscript = checked_form(target, "[]:get", 2).operands
		writable = kind.writable if kind is not None else False
		binding, rows, fields = self.array_access(receiver, target.line, writable=writable)
		# Inferred field roots use only the seed's shared Wove record representation.
		if kind is None:
			# Foreign records do not acquire a new Wove reference capability here.
			if not isinstance(rows.element, Record) or rows.element.native:
				raise SourceError(target.line)
			kind = RecordRef(rows.element)
		# The exact record identity determines the element layout.
		if rows.element is not kind.record:
			raise SourceError(target.line)
		index = self.array_u32(subscript)
		# An owning record occupies a slot that may still be uninitialized.
		if owns(kind.record):
			self.owned_slots.add(kind.record)
			slot = f"{kind.record.c_name}_slot"
			access = MUT if writable else SHARED
			view = array_view(fields, access)
			helper = "wvrt_owned_array_borrow_mut" if writable else "wvrt_owned_array_borrow"
			value = self.temporary(kind,
				f"{helper}({slot}, {view}, {index.c}, -1, {target.line}, {target.line})")
		# Copyable elements lend their actual slot rather than a copied aggregate.
		else:
			element = self.typed_element(fields, kind.record, index, target.line, writable=writable)
			value = self.temporary(kind, f"&({element})")
		return binding, value

	# Lower the same lexical wait and atomic claim templates as the native compiler.
	def scoped_operation(self, expr: Form) -> Value:
		name, callback, first, second = checked_form(expr, arity=4).operands
		record = self.records.get(identifier(name))
		target = self.functions.get(identifier(checked_form(callback, "fn-ref", 1).operands[0]))
		# Both operations and dispatchers take two concrete record loans.
		if (not isinstance(record, Record) or not record.scope or not isinstance(target, Function)
			or target.is_entry or len(target.params) != 2):
			raise SourceError(expr.line)
		left, right = (kind for _, kind in target.params)
		member, = record.fields.values()
		element = member.kind.element
		if not isinstance(element, Record) or not isinstance(left, RecordRef) or left.writable:
			raise SourceError(expr.line)
		template = Path(__file__).resolve().parent.parent / "runtime/templates/emit/record_drop.tmpl.c"
		source = template.read_text(encoding="utf-8")
		# Dispatch waits for the last clone on every path out of the callback.
		if expr.tag == "struct:scope":
			if right != RecordRef(record) or target.result != U32:
				raise SourceError(callback.line)
			env = self.borrow_record(first, left)
			prefix = source.split("@scope@", 1)[1].split("@single-end@", 1)[0]
			# Mutable scopes use an atomic cursor even for a single item.
			if record.scope is not ScopeKind.READER:
				mode = "range" if record.scope is ScopeKind.RANGE else "item"
				prefix = prefix.partition("@source@")[0] + "@source@" + source.split(f"@{mode}-start@", 1)[1].split(f"@{mode}-end@", 1)[0]
			# The range carries the original stride, including occupied-slot metadata.
			if record.scope is ScopeKind.RANGE:
				data = self.borrow(second, BufferType(MUT, element))
			else:
				data = self.borrow_record(second, RecordRef(element, record.scope is ScopeKind.ITEM))
			body = prefix + source.split("@dispatch-start@", 1)[1].split("@scope-end@", 1)[0]
			return self.temporary(U32, body.replace("@source@", data.c).replace("@dispatch@", target.c_name)
				.replace("@environment@", env.c).replace("@handle@", record.c_name).replace("@storage@", member.c_name))
		handle = self.borrow_record(first, RecordRef(record))
		descriptor = f"{handle.c}->{member.c_name}"
		# A reader grants access only for the duration of its synchronous visit.
		if expr.tag == "struct:visit":
			if (record.scope is not ScopeKind.READER or left.record is not element or target.result != U32
				or not isinstance(right, RecordRef) or not right.writable):
				raise SourceError(callback.line)
			state = self.borrow_record(second, right)
			return self.temporary(U32, f"{target.c_name}({descriptor}->wvrt_items, {state.c})")
		# A successful exclusive claim lends exactly one occupied item to the operation.
		if record.scope is ScopeKind.READER or right != RecordRef(element, True) or target.result != VOID:
			raise SourceError(callback.line)
		context = self.borrow_record(second, left)
		body = source.split("@claim@", 1)[1].split("@claim-end@", 1)[0]
		place = source.split("@plain@", 1)[1].split("@plain-end@", 1)[0]
		# A single item is already initialized, whereas an owning array uses occupied slots.
		if record.scope is ScopeKind.RANGE and owns(element):
			self.owned_slots.add(element)
			place = f"wvrt_owned_array_borrow_mut({element.c_name}_slot, wvrt_view, wvrt_index, -1, {expr.line}, {expr.line})"
		return self.temporary(BOOL, body.replace("@descriptor@", descriptor).replace("@visitor@", target.c_name)
			.replace("@context@", context.c).replace("@element@", place))

	# Borrow a stable record place for the remaining arguments and the call.
	def borrow_record(self, node: Node, kind: RecordRef) -> Value:
		node = shared_borrow_form(node)
		tag = "&mut" if kind.writable else "&"
		target, = checked_form(node, tag, 1).operands
		target = self.access_form(target)
		# An array element loan leaves the containing array as the owner.
		if isinstance(target, Form) and target.tag == "[]:get":
			_, value = self.indexed_record_place(target, kind)
			return value

		binding, value = self.project(target, named=True, indexed_shared=not kind.writable)
		# The checked visit grants write permission to this exact operation argument only.
		if kind.writable and id(node) in self.protected and value.kind is kind.record:
			return self.temporary(kind, f"({c_type(kind)})&({value.c})")
		# Mutable references retain the original place's write permission.
		if kind.writable and not binding.writable:
			raise SourceError(target.line)
		# Taking the address of a record and reborrowing its existing address use the same loan.
		if value.kind is kind.record:
			expression = f"&({value.c})"
		elif (isinstance(value.kind, RecordRef) and value.kind.record is kind.record
			and (not kind.writable or value.kind.writable)):
			expression = value.c
		else:
			raise SourceError(target.line)
		return self.temporary(kind, expression)

	# Lend a checked non-null pointer without transferring its native destructor.
	def borrow_native_handle(self, node: Node, kind: NativeRef) -> Value:
		node = shared_borrow_form(node)
		tag = "&mut" if kind.writable else "&"
		target, = checked_form(node, tag, 1).operands
		binding, value = self.project(target, named=True)
		# Only an owner of this exact handle type can supply its borrowed representation.
		if value.kind != NativePointerOwner(kind.owner) or (kind.writable and not binding.writable):
			raise SourceError(target.line)
		return self.require_native_handle(kind, value.c, target.line)

	# Reject absence before passing a live handle to a C consumer.
	def require_native_handle(self, kind: NativeRef | NativePointerOwner, value: str, line: int) -> Value:
		return self.temporary(kind, f"({c_type(kind)})wvrt_require_borrow_at_span({value}, -1, {line}, {line})")

	# Lend the original scalar or record place using the declared native pointer type.
	def borrow_native_place(self, node: Node, kind: NativePlaceRef, *, initializing: bool = False) -> Value:
		node = shared_borrow_form(node)
		tag = "&mut" if kind.writable else "&"
		target, = checked_form(node, tag, 1).operands
		binding, value = self.project(target, named=True)
		# Only a live place of the exact type can satisfy this pointer argument.
		if value.kind != kind.kind or (kind.writable and not binding.writable and id(node) not in self.protected):
			raise SourceError(target.line)
		# A storage loan keeps the owner available for its checked address and possible activation.
		if isinstance(kind.kind, NativeStorage):
			mode = "true" if initializing else "false"
			self.emit_line(f"wvrt_c_storage_access({value.c}, {mode}, -1, {target.line}, {target.line});")
			return Value(kind, value.c)
		return self.temporary(kind, f"&({value.c})")

	# Evaluate trusted native-checked arguments left to right before adapting the call.
	def call(self, node: Form, copy_request: NativeStringResult | None = None) -> Value:
		# A call needs a named callee before its arguments.
		if not node.operands:
			raise SourceError(node.line)
		name, *args = node.operands
		symbol = identifier(name)
		# A value shadows a function. The seed only supports named calls.
		if self.find_binding(symbol) is not None:
			raise SourceError(name.line)
		callee = self.functions.get(symbol)
		# Neither an unavailable selection nor the host entry can be called.
		if callee is None or (isinstance(callee, Function) and callee.is_entry):
			raise SourceError(node.line)
		# The seed needs only an immediate explicit copy of a trusted borrowed result.
		if isinstance(callee, NativeFunction) and callee.text_field is not None:
			if copy_request is None or copy_request.field != callee.text_field.field:
				raise SourceError(node.line)
			callee = replace(callee, result=OptionalOwner(_OWNED_BYTE_ROW), snapshot=callee.text_field)
		elif copy_request is not None:
			raise SourceError(node.line)
		parameters = tuple(kind for _, kind in callee.params)
		native = callee if isinstance(callee, NativeFunction) else None
		constants = native.constants if native is not None else {}
		open_tail = native is not None and native.variadic_start == len(parameters)
		# Hidden header constants occupy a C formal without consuming a Wove operand.
		required = len(parameters) - len(constants)
		if len(args) < required or (not open_tail and len(args) != required):
			raise SourceError(node.line)
		selected = None
		# Bootstrap calls use a direct imported constant and a single built-in integer.
		if native is not None and native.selected_tail is not None:
			position, choices = native.selected_tail
			if not open_tail or constants:
				raise SourceError(node.line)
			command = self.binding(args[position]).native_constant
			arm = choices.get(command)
			# Other arities and native record operands are outside the seed subset.
			if arm is None or len(arm) != 1 or len(args) != required + 1:
				raise SourceError(node.line)
			selected = identifier(arm[0])
			if selected not in SCALAR_LIMITS:
				raise SourceError(node.line)
		values = []
		sites = []
		frame = None
		arguments = iter(args)
		# Preserve the original source argument evaluation order.
		for index, kind in enumerate(parameters):
			# Let Clang type-check header constants using the original declaration.
			if index in constants:
				value = Value(kind, constants[index])
				values.append(value.c)
				sites.append(node.line)
				continue
			argument = shared_borrow_form(next(arguments))
			sites.append(argument.line)
			# A typed root borrows exactly the record selected by its entry signature.
			if frame is not None:
				values.append(self.borrow_record(argument, frame).c)
				frame = None
				continue
			# Literal null is admitted only where the bridge declares that representation.
			literal_null = isinstance(argument, Atom) and not argument.quoted and argument.text == "null"
			if native is not None and (index in native.null_only or literal_null and index in native.nullable):
				# A null-only formal cannot borrow caller storage.
				if not literal_null:
					raise SourceError(argument.line)
				values.append("NULL")
				continue
			# Only a direct literal provides immutable, program-lifetime terminated storage.
			if native is not None and index in native.static_strings:
				if not isinstance(argument, Atom) or not argument.quoted or "\0" in argument.text:
					raise SourceError(argument.line)
				values.append(c_string(argument.text))
				continue
			# Resolve the concrete declaration selected by specialization without a runtime function slot.
			if isinstance(kind, NativeCallback):
				target = identifier(checked_form(argument, "fn-ref", 1).operands[0])
				function = self.functions.get(target)
				# A typed entry receives the original frame and returns through the native adapter.
				if isinstance(kind.result, NativeType):
					if (self.find_binding(target) or not isinstance(function, Function) or function.is_entry
						or function.result != VOID or len(function.params) != 1):
						raise SourceError(argument.line)
					frame = function.params[0][1]
					if not isinstance(frame, RecordRef) or not frame.writable or frame.record.native:
						raise SourceError(argument.line)
					self.thread_callbacks.add(function.c_name)
					values.append(f"{function.c_name}_entry")
					continue
				if (self.find_binding(target) or not isinstance(function, Function) or function.is_entry
					or tuple(t for _, t in function.params) != kind.params or function.result != kind.result):
					raise SourceError(argument.line)
				# Indexed callbacks receive an opaque descriptor and a checked position.
				if isinstance(kind.params[0], RecordRef):
					lane = kind.params[1].record
					# The shared map owns its lane arrays and requires occupied-slot storage.
					if not owns(lane):
						raise SourceError(argument.line)
					self.owned_slots.add(lane)
					self.indexed_callbacks[function.c_name] = lane, argument.line
					values.append(f"{function.c_name}_indexed")
				else:
					values.append(function.c_name)
				continue
			# Ordinary owned byte parameters consume the same move or fresh result as other owners.
			if native is None and isinstance(kind, BufferType) and kind.access == OWNED:
				value = self.typed(argument, kind)
			# A borrow preserves the original array or record storage.
			elif isinstance(kind, BufferType):
				value = self.borrow(argument, kind)
			elif isinstance(kind, RecordRef):
				value = self.borrow_record(argument, kind)
			elif isinstance(kind, NativePlaceRef):
				value = self.borrow_native_place(argument, kind, initializing=native is not None and index in native.initializers)
			elif isinstance(kind, NativeRef) and isinstance(argument, Form):
				value = self.borrow_native_handle(argument, kind)
			else:
				value = self.typed(argument, kind)
				# A consumed owner must be present before the native call can take responsibility for it.
				if isinstance(kind, NativePointerOwner):
					value = self.require_native_handle(kind, value.c, argument.line)
			values.append(value.c)
		# Capture each open-tail expression in source order; Clang applies the native default promotions.
		for argument in arguments:
			value = self.expression(argument)
			# Match the selected Wove type before any native promotion.
			if selected is not None and value.kind != selected:
				raise SourceError(argument.line)
			values.append(value.c)
			sites.append(argument.line)
		# Apply C adaptations only after evaluating the original source arguments.
		if native is not None:
			result = self.native_call(native, parameters, sites, values, node.line)
		else:
			result = self.call_result(callee.result, f"{callee.c_name}({', '.join(values)})")
		return result

	# Materialize a call result before emitting its cleanup or following statement.
	def call_result(self, kind: Type, expression: str) -> Value:
		# A void call is a statement and supplies no C value to a consumer.
		if kind == VOID:
			self.emit_line(f"{expression};")
			return Value(VOID, "")
		return self.temporary(kind, expression)

	# Check bridge extents, prepare temporary strings, invoke, and release the scratch.
	def native_call(self, callee: NativeFunction, parameters: tuple[Type, ...], sites: list[int],
		values: list[str], line: int) -> Value:
		# A function-like macro consumes captured scalar arguments without a function address.
		if callee.macro:
			for value in values:
				self.emit_line(f"(void)({value});")
			return self.call_result(callee.result, f"{callee.c_name}({', '.join(values)})")
		site = f"-1, {line}, {line}"
		actuals = values.copy()
		# Convert checked storage loans to their original C object addresses.
		for index, kind in enumerate(parameters):
			if isinstance(kind, NativePlaceRef) and isinstance(kind.kind, NativeStorage) and values[index] != "NULL":
				actuals[index] = f"({c_type(kind)})wvrt_c_storage_data({values[index]})"
				# Read loans pass the identifier itself; initialization still needs its address.
				if not kind.writable and kind.kind.owner.storage_mode is StorageMode.VALUE:
					actuals[index] = f"*({actuals[index]})"
		# Verify every byte view against its captured operands before entering C.
		for buffer, size, count in callee.byte_extents:
			mutable = parameters[buffer] == _MUT_BYTE_VIEW
			view = f"wvrt_share_mut_slice({values[buffer]})" if mutable else values[buffer]
			width = "1" if size is None else values[size]
			self.emit_line(f"wvrt_check_c_bytes_native({view}, {width}, {values[count]}, {site});")
			actuals[buffer] = f"{values[buffer]}.wvrt_items"
		# A native array uses the element type declared by its checked view.
		for buffer, count in callee.array_extents:
			kind = parameters[buffer]
			mutable = kind.access == MUT
			view = f"wvrt_share_mut_slice({values[buffer]})" if mutable else values[buffer]
			length = values[count] if isinstance(count, int) else count
			# The indexed callback receives the bounded descriptor, not a raw element pointer.
			if isinstance(kind.element, Record):
				slot = f"{kind.element.c_name}_slot"
				self.emit_line(f"wvrt_check_c_array_native({view}, sizeof({slot}), {length}, {site});")
				bounded = self.temporary(kind, f"wvrt_mut_slice_range_at_span({values[buffer]}, 0, {length}, {site})")
				actuals[buffer] = f"&{bounded.c}"
				continue
			element = c_type(kind.element)
			self.emit_line(f"wvrt_check_c_array_native({view}, sizeof({element}), {length}, {site});")
			actuals[buffer] = f"{values[buffer]}.wvrt_items"
		# Keep authored original backing checks after every existing extent check.
		for index in callee.nonnull_bytes:
			arg_line = sites[index]
			self.emit_line(f"wvrt_check_c_nonnull_byte_pointer({values[index]}.wvrt_items, -1, {arg_line}, {arg_line});")
		# Original terminated inputs keep their captured backing and allocate no scratch.
		for index in callee.c_string_views:
			mutable = parameters[index] == _MUT_BYTE_VIEW
			view = f"wvrt_share_mut_slice({values[index]})" if mutable else values[index]
			arg_line = sites[index]
			self.emit_line(f"wvrt_check_c_cstr_view({view}, -1, {arg_line}, {arg_line});")
			cast = "char *" if mutable else "const char *"
			actuals[index] = f"({cast}){values[index]}.wvrt_items"
		converted = []
		# Every converted string uses a byte view and its own source location.
		for index in callee.c_strings:
			mutable = parameters[index] == _MUT_BYTE_VIEW
			# A null-only string formal needs no descriptor or temporary backing storage.
			if index not in callee.null_only:
				view = f"wvrt_share_mut_slice({values[index]})" if mutable else values[index]
				converted.append((index, mutable, view, sites[index]))
		# A single allocation keeps every checked input live until the C result is captured.
		if converted:
			scratch = self.value_slot(_BYTE_VIEW).c
			descriptors = f"{scratch}_arguments"
			self.emit_line(f"wvrt_cstr_argument {descriptors}[] = {{")
			# The runtime checks each original view for embedded NUL before calling C.
			for index, mutable, view, arg_line in converted:
				self.emit_line(f"    {{{view}, true, -1, {arg_line}, {arg_line}, NULL}},")
			self.emit_line("};")
			self.emit_line(f"char *{scratch} = wvrt_cstr_prepare({descriptors}, {len(converted)});")
			# Materialize the exact const or writable C argument type from the captured descriptor.
			for position, (index, mutable, _, _) in enumerate(converted):
				cast = "(char *)" if mutable else ""
				actuals[index] = f"{cast}{descriptors}[{position}].wvrt_value"
		# Each vector keeps its own detached table and terminated copies until the call completes.
		for index in callee.vectors:
			name = self.value_slot(_C_STRING_ROWS).c
			arg_line = sites[index]
			self.emit_line(f"char *const *{name} = wvrt_cstrs_prepare({values[index]}, -1, {arg_line}, {arg_line});")
			actuals[index] = name
		expression = f"{callee.c_name}({', '.join(actuals)})"
		snapshot = callee.snapshot
		# Snapshot before dropping scratch because borrowed results can alias an argument.
		if snapshot is not None:
			expression = self.native_snapshot(snapshot, expression, site)
		result = self.call_result(callee.result, expression)
		# Only a successful C initializer activates its native object's destructor.
		for index in sorted(callee.initializers):
			self.emit_line(f"wvrt_c_storage_finish_init({values[index]}, {result.c});")
		# Copy back only supplied mutable strings, then release scratch while preserving errno.
		if converted:
			for position, (index, mutable, _, _) in enumerate(converted):
				# Immutable byte views never receive scratch writes.
				if mutable:
					self.emit_line(f"wvrt_cstr_copy_back({values[index]}, {descriptors}[{position}].wvrt_value);")
			self.emit_line(f"wvrt_cstr_drop({scratch});")
		# Drop each detached vector without changing the native call's error state.
		for index in callee.vectors:
			self.emit_line(f"wvrt_cstrs_drop({actuals[index]});")
		return result

	# Copy native text using the runtime's checked field, borrowing, and release operations.
	def native_snapshot(self, snapshot: NativeStringResult, expression: str, site: str) -> str:
		# An extended record reports the live byte extent separately from the nominal array size.
		if snapshot.extent is not None:
			return (f"WVRT_SNAPSHOT_EXTENDED_CSTR_FIELD_AT_SPAN({expression}, "
				f"{snapshot.field}, {snapshot.extent}, {site})")
		# A fixed record field is checked against its original inline storage.
		if snapshot.field is not None:
			return f"WVRT_SNAPSHOT_CSTR_FIELD_AT_SPAN({expression}, {snapshot.field}, {site})"
		release = snapshot.release
		# Invoke the authored release through its erased callback, without native signature classification.
		if release is None:
			return f"wvrt_snapshot_borrowed_cstr_at_span({expression}, {site})"
		return f"wvrt_snapshot_cstr_at_span({expression}, wv_seed_snapshot_release_{release}, {site})"

	# Keep right-hand evaluation inside its branch while checking it unconditionally.
	def short_circuit(self, node: Form) -> Value:
		left, right = form(node, arity=2).operands
		first = self.typed(left, BOOL)
		result = self.temporary(BOOL, first.c)
		test = result.c if node.tag == "bool:and" else f"!{result.c}"
		# The left result survives when the right operand is skipped.
		self.emit_line(f"if ({test}) {{")
		# Boolean operands cannot move enclosing owners, so only C temporaries need a scope.
		self.scopes.append({})
		second = self.typed(right, BOOL)
		self.emit_line(f"{result.c} = {second.c};")
		self.scopes.pop()
		self.emit_line("}")
		return result

	# Join copyable enum-query results before their arm-local payload bindings are released.
	def copyable_match_value(self, node: Form) -> Value:
		result = None
		declaration = len(self.lines)
		indent = "    " * len(self.scopes)

		# Infer the first arm's existing copyable type, then require that exact type in every other arm.
		def compile_arm(body: Form) -> bool:
			nonlocal result
			operand, = form(body, "body", 1).operands
			# A value match adds no owning-result or branch-lifetime transport.
			if result is None:
				value = self.expression(operand)
				# Reuse the seed's existing copyable value boundary without admitting void or owners.
				if value.kind == VOID or not copyable(value.kind):
					raise SourceError(operand.line)
				result = self.value_slot(value.kind)
			else:
				value = self.typed(operand, result.kind)
			self.emit_line(f"{result.c} = {value.c};")
			self.cleanup(self.scopes[-1:])
			scope = self.scopes.pop()
			self.moved.difference_update(scope.values())
			return True

		self.integer_match(node, compile_arm)
		# Existing exhaustive dispatch normally supplies a first arm; malformed empty matches stay rejected.
		if result is None:
			raise SourceError(node.line)
		self.lines.insert(declaration, f"{indent}{c_type(result.kind)} {result.c};")
		return result

	# Evaluate one selected arm and keep its result after the branch.
	def conditional_value(self, node: Form) -> Value:
		test, on_true, on_false = form(node, arity=3).operands
		then_operand, = checked_form(on_true, "then", 1).operands
		else_operand, = checked_form(on_false, "else", 1).operands
		condition = self.typed(test, BOOL)
		incoming = self.moved.copy()
		declaration = len(self.lines)
		indent = "    " * len(self.scopes)
		self.emit_line(f"if ({condition.c}) {{")
		self.scopes.append({})
		first = self.expression(then_operand)
		# Fresh owning Wove record calls transfer through the same join slot as a direct call result.
		owning_calls = (
			isinstance(first.kind, Record) and not first.kind.native and owns(first.kind)
			and isinstance(then_operand, Form) and then_operand.tag == "call"
			and isinstance(else_operand, Form) and else_operand.tag == "call"
		)
		# Keep scalar/copyable and optional-owner branches unchanged outside this call-return slice.
		if not (copyable(first.kind) or isinstance(first.kind, OptionalOwner) or owning_calls):
			raise SourceError(then_operand.line)
		result = self.value_slot(first.kind)
		self.emit_line(f"{result.c} = {first.c};")
		self.scopes.pop()
		then_moved = self.moved
		self.moved = incoming
		self.emit_line("} else {")
		self.scopes.append({})
		second = self.typed(else_operand, result.kind)
		self.emit_line(f"{result.c} = {second.c};")
		self.scopes.pop()
		self.emit_line("}")
		# Either arm can consume an outer owner while producing its result.
		self.moved |= then_moved
		# The result type is known only after lowering the first arm.
		self.lines.insert(declaration, f"{indent}{c_type(result.kind)} {result.c};")
		return result

	# Evaluate field expressions in source order and assemble the named value.
	def make_record(self, node: Form) -> Value:
		# The constructor needs a type name before its field initializers.
		if not node.operands:
			raise SourceError(node.line)
		name, *fields = node.operands
		# The constructor cannot use an implicit value operand as a type.
		if isinstance(name, ReceiverAtom):
			raise SourceError(name.line)
		record = self.records.get(identifier(name))
		# Only a declared record has a usable member layout.
		if not isinstance(record, Record) or record.deferred or record.scope:
			raise SourceError(name.line)
		initializers = {}
		# Resolve each initializer to its C member before evaluating its value.
		for field_node in fields:
			initializer = checked_form(field_node, arity=1)
			field = record.fields.get(initializer.tag)
			# A constructor supplies each declared member exactly once.
			if field is None or initializer.tag in initializers:
				raise SourceError(field_node.line)
			# A borrowed context keeps the caller's address instead of copying its contents.
			if isinstance(field.kind, RecordRef):
				value = self.borrow_record(initializer.operands[0], field.kind)
			else:
				value = self.typed(initializer.operands[0], field.kind)
			initializers[initializer.tag] = f".{field.c_name} = {value.c}"
		# A Wove record supplies every field. C records use C aggregate initialization.
		if not record.native and len(initializers) != len(record.fields):
			raise SourceError(node.line)
		values = ", ".join(initializers.values()) or "0"
		# Complete construction establishes one cleanup obligation.
		if record.drop_hook:
			values += ", .wvrt_drop_live = true"
		return self.temporary(record, f"({record.c_name}){{{values}}}")

	# Project a field without copying its owner and retain the backing place for lowering.
	def project(
		self, node: Node, *, named: bool = False, indexed_shared: bool = False
	) -> tuple[Binding | None, Value]:
		node = self.access_form(node)
		# Field paths keep the same root even through nested records.
		if isinstance(node, Form) and node.tag == "struct:get":
			target, name = checked_form(node, "struct:get", 2).operands
			binding, value = self.project(target, named=named, indexed_shared=indexed_shared)
			record = value.kind
			selection = "."
			# A record reference projects fields from the original record.
			if isinstance(record, RecordRef):
				record = record.record
				selection = "->"
			# A computed owning temporary must be placed in a binding before projection.
			if not isinstance(record, Record) or record.deferred or record.scope or (binding is None and owns(record)):
				raise SourceError(target.line)
			member = record.fields.get(identifier(name))
			# A projection keeps the member's exact declared type.
			if member is None:
				raise SourceError(name.line)
			# Even a mutable handle can only lend the retained array for reading.
			if record.shared and binding is not None:
				binding = replace(binding, writable=False, sealed_field=True)
			# A hook requires the entire record, including fields reached through nested projections.
			elif record.drop_hook and binding is not None:
				binding = replace(binding, sealed_field=True)
			return binding, Value(member.kind, f"{value.c}{selection}{member.c_name}")
		# Only explicit shared loans compose a field path with a checked indexed address.
		if named and indexed_shared and isinstance(node, Form) and node.tag == "[]:get":
			return self.indexed_record_place(node)
		# A borrow or store needs a stable place with a live binding.
		if named or (isinstance(node, Atom) and not node.quoted and IDENTIFIER.fullmatch(node.text)):
			binding = self.binding(node)
			return binding, binding.value
		return None, self.expression(node)

	# Read a non-owning member by value without transferring any containing record.
	def record_field(self, node: Form) -> Value:
		_, value = self.project(node)
		# An owning field stays in its record unless the record itself is transferred.
		if owns(value.kind):
			raise SourceError(node.line)
		return self.temporary(value.kind, value.c)

	# Lower copyable fixed arrays with inline storage and ordered element evaluation.
	def initialize_fixed_array(self, node: Form) -> Value:
		kind, elements = fixed_array_initializer(node, self.records)
		self.fixed_arrays.add(kind)
		# A repeat evaluates its operand once, even when the result is empty.
		if node.tag == "[]:repeat":
			element = self.typed(elements[0], kind.element)
			value = self.temporary(kind, "{0}")
			index = self.value_slot(U32)
			self.emit_line(f"for (uint32_t {index.c} = 0; {index.c} < {kind.count}; ++{index.c}) {{")
			self.emit_line(f"    {value.c}.items[{index.c}] = {element.c};")
			self.emit_line("}")
			return value
		items = fixed_array_braces(self.typed(element, kind.element).c for element in elements)
		return self.temporary(kind, items)

	# Use the signed runtime check only with values representable in int64_t.
	def convert_integer(self, value: Value, kind: str | NativeType, line: int) -> Value:
		# Clang knows the exact native type width and signedness from the included header.
		if isinstance(kind, NativeType) or isinstance(value.kind, NativeType) or kind == I64:
			result = self.temporary(kind, "0")
			self.emit_line(f"if (__builtin_add_overflow({value.c}, 0, &{result.c})) {{")
			self.emit_line(f"    wvrt_int_conversion_trap(-1, {line}, {line});")
			self.emit_line("}")
			return result
		low, high = SCALAR_LIMITS[kind]
		site = self.site(line)
		# Every supported nonnegative seed integer fits the wider unsigned type.
		if kind == U64:
			# A negative signed value fails the existing checked conversion.
			if SCALAR_LIMITS[value.kind][0] < 0:
				self.emit_line(f"(void)wvrt_int_convert({value.c}, 0, INT64_MAX, {site});")
			return self.temporary(U64, f"(uint64_t){value.c}")
		operand = value.c
		# Substitute a representable out-of-range value before passing an oversized u64 to C's signed check.
		if value.kind == U64:
			operand = f"({value.c} > UINT64_C({high}) ? INT64_C({high + 1}) : (int64_t){value.c})"
		return self.temporary(kind, f"({C_TYPE[kind]})wvrt_int_convert({operand}, {low}, {high}, {site})")

	# Translate one operation, preserving ownership of every array value.
	def expression(self, node: Node) -> Value:
		# A type-only probe reuses a checked unary prefix without lowering it again.
		if self.receiver_values is not None:
			value = self.receiver_values.get(id(node))
			# Only the original prefix form has a cached probe result.
			if value is not None:
				return value
		from tag_enums import construct
		variant = construct(self, node)
		# Nullary nominal values use their own type rather than entering scalar or record dispatch.
		if variant is not None:
			return variant
		colon_form = (isinstance(node, Form) and not isinstance(node, IndexedReceiver)
			and ":" in node.tag and "." not in node.tag)
		node = self.access_form(node)
		if isinstance(node, Atom) and not node.quoted and node.text in ("true", "false"):
			node = value_form(node)
		# A bare name reads a scalar or record before the enclosing operation uses it.
		if isinstance(node, Atom) and not node.quoted and IDENTIFIER.fullmatch(node.text):
			binding = self.binding(node, read=True)
			kind = binding.value.kind
			# Snapshot the current C-owned rows without taking ownership of the original table.
			if binding.snapshot_vector:
				symbol = binding.value.c
				self.emit_line(f"extern char **{symbol};")
				return self.temporary(kind, f"wvrt_snapshot_cstrs_at_span({symbol}, -1, {node.line}, {node.line})")
			# Capture header values before another argument or call can change their native storage.
			if binding.native or isinstance(kind, NativeRef):
				return self.temporary(kind, binding.value.c)
			# Array and slice places need an explicit operation.
			if not copyable(kind):
				raise SourceError(node.line)
			# Capture the value now even if a later statement writes to its slot.
			if binding.writable:
				return self.temporary(binding.value.kind, binding.value.c)
			return binding.value

		expr = node = value_form(node)
		family, separator, operation = expr.tag.partition(":")
		eligible = operation in ({"and", "or"} if family == BOOL else
			{"add", "sub", "mul", "div", "and", "or", "xor"})
		# Resolve an inferred family once before folding; typed intermediate steps avoid repeated prefix probes.
		if colon_form and separator and eligible and len(expr.operands) > 2 and (family == BOOL or family in SCALAR_LIMITS):
			left, right, *rest = expr.operands
			fold = replace(expr, operands=(left, right), metadata=())
			# Each binary step finishes before its next operand; only the outer operation owns metadata.
			for operand in rest[:-1]:
				fold = replace(fold, operands=(fold, operand))
			return self.expression(replace(expr, operands=(fold, rest[-1])))
		# Function literals follow the same rules as module initializers.
		if expr.tag in SCALAR_TYPES:
			return read_scalar_literal(expr)

		# Allocate inactive native storage using the provider's exact C layout.
		if expr.tag in ("native:alloc", "native:try-alloc"):
			operand, = checked_form(expr, arity=1).operands
			owner = self.records.get(identifier(operand))
			# Only a declared storage owner can be allocated by the seed.
			if not isinstance(owner, NativeType) or owner.storage_drop is None:
				raise SourceError(operand.line)
			native = owner.c_name
			# The fallible variant leaves a null descriptor with no destruction obligation.
			if expr.tag == "native:try-alloc":
				return self.temporary(NativeStorage(owner),
					f"wvrt_c_storage_try_new(sizeof({native}), _Alignof({native}))")
			return self.temporary(NativeStorage(owner),
				f"wvrt_c_storage_new(sizeof({native}), _Alignof({native}), -1, {expr.line}, {expr.line})")

		# Store embedded bytes in the translation unit rather than reading them at runtime.
		if expr.tag == "embed":
			operand, = form(expr, arity=1).operands
			constant = None
			# Imported aliases and immutable local aliases retain their defining constant bytes.
			if isinstance(operand, Atom) and not operand.quoted:
				binding = self.binding(operand, read=True)
				if not binding.writable:
					constant = binding.value.constant_bytes
			data = read_embed(expr, self.filename, self.imports, constant)
			value = self.value_slot(_BYTE_VIEW)
			# A function-local embed still has static backing storage.
			for line in static_byte_view(value.c, data):
				self.emit_line(line)
			return Value(value.kind, value.c, data)

		# Fixed-size constructors do not allocate a runtime-owned array.
		if expr.tag in ("[]:new", "[]:repeat"):
			return self.initialize_fixed_array(expr)

		# Binary boolean expressions guard every operation in the right operand.
		if expr.tag in ("bool:and", "bool:or"):
			return self.short_circuit(expr)

		# An expression branch writes one result without evaluating the other arm.
		if expr.tag == "if":
			return self.conditional_value(expr)

		# Compiler enum queries retain their existing copyable scalar or nominal payload result.
		if expr.tag == "match":
			return self.copyable_match_value(expr)

		# Negation requires a boolean and keeps its type.
		if expr.tag == "bool:not":
			operand, = form(expr, arity=1).operands
			value = self.typed(operand, BOOL)
			return self.temporary(BOOL, f"!{value.c}")

		# Discard promoted bits above the exact width of the complemented word.
		if expr.tag in ("u32:not", "u64:not"):
			operand, = form(expr, arity=1).operands
			kind = expr.tag.split(":")[0]
			value = self.typed(operand, kind)
			return self.temporary(kind, f"({C_TYPE[kind]})~(uint64_t){value.c}")

		# Preserve the native operand's sign and width while testing the shared writer's u32 bound.
		if expr.tag == "u32:fits":
			operand, = form(expr, arity=1).operands
			value = self.expression(operand)
			# The seed needs only integer inputs, with native classification left to Clang.
			if value.kind not in SCALAR_LIMITS and not isinstance(value.kind, NativeType):
				raise SourceError(node.line)
			checked = self.temporary(U32, "0")
			return self.temporary(BOOL, f"!__builtin_add_overflow({value.c}, 0, &{checked.c})")

		# Exact typed equality lets shared I/O recognize the native negative-one error value.
		if expr.tag == "int:eq":
			target, left, right = form(expr, arity=3).operands
			name = identifier(target)
			kind = self.records.get(name, name)
			# Reuse the same builtin/native integer domain as checked conversion.
			if kind not in SCALAR_LIMITS and not isinstance(kind, NativeType):
				raise SourceError(node.line)
			first = self.temporary(kind, self.typed(left, kind).c)
			second = self.typed(right, kind)
			return self.temporary(BOOL, f"{first.c} == {second.c}")

		# Match the complete typed alias using only the seed's current integer types.
		destination, separator, origin = expr.tag.partition(":from-")
		# The source-qualified alias reverses the order of the same two types.
		if not separator:
			origin, separator, destination = expr.tag.partition(":to-")
		typed_conversion = bool(separator and destination in SCALAR_LIMITS and origin in SCALAR_LIMITS)
		if expr.tag == "int:convert" or typed_conversion:
			# Both spellings evaluate the same single operand and use the same range limits.
			if typed_conversion:
				operand, = form(expr, arity=1).operands
				kind = destination
				value = self.typed(operand, origin)
			else:
				target, operand = form(expr, arity=2).operands
				name = identifier(target)
				kind = self.records.get(name, name)
				# Check the destination before evaluating the operand.
				if kind not in SCALAR_LIMITS and not isinstance(kind, NativeType):
					raise SourceError(node.line)
				value = self.expression(operand)
				# Native integer aliases keep their C spelling across the conversion.
				if value.kind not in SCALAR_LIMITS and not isinstance(value.kind, NativeType):
					raise SourceError(node.line)
			# Retain the seed's existing direct widening lowering for this alias.
			if typed_conversion and destination == I32 and origin == U8:
				return self.temporary(I32, f"(int32_t){value.c}")
			return self.convert_integer(value, kind, node.line)

		# Scoped callbacks share the native lexical loan representation.
		if expr.tag in ("struct:scope", "struct:visit", "struct:claim"):
			return self.scoped_operation(expr)

		# Pair a transferred array with one concrete checked operation. The descriptor keeps its element drop.
		if expr.tag in ("struct:bind", "struct:invoke"):
			bind = expr.tag == "struct:bind"
			name, *args = checked_form(expr, arity=3 if bind else 2).operands
			record = self.records.get(identifier(name))
			if not isinstance(record, Record) or not record.deferred:
				raise SourceError(name.line)
			slot, = record.fields.values()
			# Invocation transfers the descriptor into the callee and leaves no live job.
			if not bind:
				job = self.typed(args[0], record)
				return self.temporary(I32, f"{job.c}.wvrt_invoke({job.c}.{slot.c_name})")
			callback, = checked_form(args[0], "fn-ref", 1).operands
			target = self.functions.get(identifier(callback))
			# Only a direct one-argument Wove function can consume the input.
			if not isinstance(target, Function) or target.is_entry or target.result != I32 or len(target.params) != 1:
				raise SourceError(callback.line)
			_, kind = target.params[0]
			if not isinstance(kind, BufferType) or kind.access != OWNED:
				raise SourceError(callback.line)
			data = self.typed(args[1], kind)
			return self.temporary(record,
				f"({record.c_name}){{.{slot.c_name} = {data.c}, .wvrt_invoke = {target.c_name}}}")

		# Only independent arrays support transactional replacement with empty owners.
		if expr.tag in ("struct:try-take", "struct:replace"):
			take = expr.tag == "struct:try-take"
			name, *args = checked_form(expr, arity=2 if take else 3).operands
			record = self.records.get(identifier(name))
			# Shared handles, drop hooks and foreign layouts must retain their original storage.
			if (not isinstance(record, Record) or record.native or record.shared or record.deferred or record.drop_hook
				or not record.fields or not all(isinstance(field.kind, BufferType) and field.kind.access == OWNED
					for field in record.fields.values())):
				raise SourceError(name.line)
			# Transfer the incoming owner before borrowing the destination to reject self-replacement.
			if not take:
				incoming = self.typed(args[0], record)
				place = self.borrow_record(args[1], RecordRef(record, True))
				return self.temporary(record, f"wvrt_record_replace({record.c_name}, {place.c}, {incoming.c})")
			place = self.borrow_record(args[0], RecordRef(record, True))
			kind = OptionalRecord(record)
			offsets = ", ".join(f"offsetof({record.c_name}, {m.c_name})" for m in record.fields.values())
			return self.temporary(kind, f"wvrt_record_try_take({c_type(kind)}, {place.c}, {offsets})")

		# An explicit clone retains the sole array and transfers a fresh handle to the caller.
		if expr.tag in ("struct:clone", "struct:same?"):
			compare = expr.tag == "struct:same?"
			name, source, *rest = checked_form(expr, arity=3 if compare else 2).operands
			record = self.records.get(identifier(name))
			# Cloning ordinary records would duplicate their field owners.
			if not isinstance(record, Record) or not record.shared:
				raise SourceError(name.line)
			loan = self.borrow_record(source, RecordRef(record))
			member, = record.fields.values()
			# Shared identity is the retained array descriptor, independent of the handle slot.
			if compare:
				other = self.borrow_record(rest[0], RecordRef(record))
				return self.temporary(BOOL, f"{loan.c}->{member.c_name} == {other.c}->{member.c_name}")
			return self.temporary(record, f"wvrt_record_clone({record.c_name}, {loan.c}, {member.c_name})")

		# A record construction produces a new value of its declared type.
		if expr.tag == "struct:new":
			return self.make_record(expr)

		# A copyable aggregate starts with the same zeroed fields as a new array element.
		if expr.tag in {"struct:alloc", "enum:alloc"}:
			element, = form(expr, arity=1).operands
			kind = read_owned_element(element, self.records)
			# The seed allocates standalone layouts with copyable fields.
			if not isinstance(kind, Record) or not copyable(kind):
				raise SourceError(element.line)
			# The canonical enum spelling names only the existing fieldless zero-value contract.
			if expr.tag == "enum:alloc" and kind.tag_variants is None:
				raise SourceError(element.line)
			return self.temporary(kind, f"({c_type(kind)}){{0}}")

		# A member access copies a non-owning value.
		if expr.tag == "struct:get":
			return self.record_field(expr)
		# Allocate one runtime array with the source location for traps.
		if expr.tag == "[]:alloc":
			element_node, length = form(expr, arity=2).operands
			element = read_owned_element(element_node, self.records)
			size = self.array_u32(length)
			kind = BufferType(OWNED, element)
			# Byte rows already have a runtime element destructor.
			if element == _OWNED_BYTE_ROW:
				return self.temporary(kind, f"wvrt_array_new_rows_at_span({size.c}, -1, {node.line}, {node.line})")
			# The runtime initializes empty record slots and drops the live ones at scope exit.
			if isinstance(element, Record) and owns(element):
				self.owned_slots.add(element)
				slot = f"{element.c_name}_slot"
				return self.temporary(kind,
					f"wvrt_owned_array_new({slot}, {slot}_drop, {size.c}, -1, {node.line}, {node.line})")
			native = c_type(element)
			site = self.site(node.line)
			return self.temporary(
				kind, f"wvrt_array_new({size.c}, sizeof({native}), _Alignof({native}), {site})"
			)

		# Grow the existing descriptor only after the runtime can retain every live element.
		if expr.tag == "[]:try-reserve":
			target, capacity = form(expr, arity=2).operands
			binding, owner = self.project(target, named=True)
			kind = owner.kind
			# Views cannot replace backing storage; the existing owner must be writable.
			if not binding.writable or not isinstance(kind, BufferType) or kind.access != OWNED:
				raise SourceError(target.line)
			requested = self.array_u32(capacity)
			return self.temporary(BOOL, f"wvrt_array_try_reserve({owner.c}, {requested.c})")

		# A successful allocation must retain the same slot layout and cleanup as []:alloc.
		if expr.tag == "[]:try-alloc":
			element_node, length = form(expr, arity=2).operands
			element = read_owned_element(element_node, self.records)
			size = self.array_u32(length)
			kind = OptionalOwner(BufferType(OWNED, element))
			# Record slots begin inactive. The descriptor releases only initialized members.
			if isinstance(element, Record) and owns(element):
				self.owned_slots.add(element)
				slot = f"{element.c_name}_slot"
				return self.temporary(kind, f"wvrt_owned_array_try_new({slot}, {slot}_drop, {size.c})")
			# Rows require a different destructor.
			if not copyable(element):
				raise SourceError(element_node.line)
			native = c_type(element)
			return self.temporary(kind, f"wvrt_array_try_new({size.c}, sizeof({native}), _Alignof({native}))")

		# Borrowed absence has its own presence bit; owners retain their null-pointer ABI.
		if expr.tag == "optional:none":
			payload, = form(expr, arity=1).operands
			# Mutable views need no allocation or dummy backing to represent absence.
			if array_view_operand(payload) is not None:
				kind = read_optional_view(payload, self.records)
				return self.temporary(kind, f"({c_type(kind)}){{0}}")
			kind = read_optional_value(payload, self.records)
			# Record or scalar absence has no active payload, backing allocation or owner to release.
			if kind is not None:
				return self.temporary(kind, f"({c_type(kind)}){{0}}")
			return self.temporary(read_optional_owner(payload, self.records), "NULL")

		# Wrap an existing borrowed descriptor or transferred owner without allocating payload storage.
		if expr.tag == "optional:some":
			operand, = form(expr, arity=1).operands
			operand = shared_borrow_form(operand)
			value = self.borrow(operand, None) if isinstance(operand, Form) and operand.tag == "&mut" else self.expression(operand)
			# A mutable loan retains the original backing even when its length is zero.
			if isinstance(value.kind, BufferType) and value.kind.access == MUT:
				kind = OptionalView(value.kind)
				return self.temporary(kind, f"({c_type(kind)}){{true, {value.c}}}")
			# Preserve the original record identity when constructing a present value.
			if optional_record(value.kind):
				kind = OptionalRecord(value.kind)
				return self.temporary(kind, f"({c_type(kind)}){{true, {value.c}}}")
			# Keep the payload signedness and preserve zero as a present value.
			if value.kind in (U32, I32):
				kind = OptionalScalar(value.kind)
				return self.temporary(kind, f"({c_type(kind)}){{true, {value.c}}}")
			# Other slices or already optional values cannot supply an owned payload.
			if not isinstance(value.kind, BufferType) or value.kind.access != OWNED:
				raise SourceError(operand.line)
			return Value(OptionalOwner(value.kind), value.c)

		# A present query complements one ordinary nonconsuming absence test without evaluating its operand again.
		if expr.tag == "optional:some?":
			value = self.expression(replace(expr, tag="optional:none?"))
			return self.temporary(BOOL, f"!{value.c}")

		# A presence query borrows only the optional slot and leaves the view unconsumed.
		if expr.tag == "optional:none?":
			operand, = form(expr, arity=1).operands
			_, value = self.project(operand)
			# Optional arrays encode absence as a null owner, independently of length.
			if isinstance(value.kind, OptionalOwner):
				return self.temporary(BOOL, f"{value.c} == NULL")
			# Optional record fields and ordinary returned values share the same nonconsuming observation.
			if isinstance(value.kind, (OptionalRecord, OptionalScalar)):
				return self.temporary(BOOL, f"!{value.c}.wvrt_present")
			binding = self.binding(operand)
			# Presence is independent of every valid mutable view length and backing address.
			if not isinstance(binding.value.kind, OptionalView):
				raise SourceError(operand.line)
			return self.temporary(BOOL, f"!{binding.value.c}.wvrt_present")

		# Consuming a borrowed optional exposes one mutable view without transferring its backing owner.
		if expr.tag == "optional:unwrap":
			operand, = form(expr, arity=1).operands
			_, optional = self.project(operand)
			# A copyable option unwrap checks presence and copies its exact payload; affine view consumption remains below.
			if isinstance(optional.kind, (OptionalRecord, OptionalScalar)) and copyable(optional.kind):
				value = self.temporary(optional.kind, optional.c)
				self.emit_line(f"wvrt_optional_require_present_at_span({value.c}.wvrt_present, -1, {node.line}, {node.line});")
				return self.temporary(value.kind.payload, f"{value.c}.wvrt_value")
			binding = self.binding(operand)
			value = binding.value
			# Owning optionals keep their explicit move-and-unwrap path.
			if not isinstance(value.kind, OptionalView):
				raise SourceError(operand.line)
			self.emit_line(f"wvrt_optional_require_present_at_span({value.c}.wvrt_present, -1, {node.line}, {node.line});")
			result = self.temporary(value.kind.payload, f"{value.c}.wvrt_value")
			self.moved.add(binding)
			self.emit_line(f"{value.c} = ({c_type(value.kind)}){{0}};")
			return result

		# Inspect absence without consuming or borrowing the payload.
		if expr.tag == OWNER_NULL_OPERATION:
			operand, = form(expr, arity=1).operands
			# The compiler consumes borrowed pointer temporaries directly as predicates.
			if isinstance(operand, Form):
				value = self.expression(operand)
				if not isinstance(value.kind, NativeType) or not value.kind.scoped_pointer:
					raise SourceError(operand.line)
			else:
				value = self.binding(operand).value
			# Borrowed native pointers contribute no owner or release operation.
			if (not isinstance(value.kind, (OptionalOwner, NativePointerOwner, NativeStorage))
				and not (isinstance(value.kind, NativeType) and value.kind.scoped_pointer)):
				raise SourceError(operand.line)
			return self.temporary(BOOL, f"{value.c} == NULL")

		# Move a whole owner or explicitly unwrap and move its present payload.
		if expr.tag == "move":
			return self.move_owner(expr)

		# Exchange a live array element while preserving every slot and the old owner's cleanup.
		if expr.tag == "[]:replace":
			target, subscript, operand = form(expr, arity=3).operands
			binding, kind, fields = self.array_access(target, node.line, writable=True)
			element = kind.element
			# Capture the original descriptor before evaluating either later operand.
			view = self.temporary(BufferType(MUT, element), array_view(fields, MUT))
			# The seed reuses only the element representations already accepted by array stores.
			index = self.array_u32(subscript)
			value = self.typed(operand, element)
			# Exact owning records transfer through their existing occupancy-aware slot ABI.
			if isinstance(element, Record) and owns(element):
				self.owned_slots.add(element)
				slot = f"{element.c_name}_slot"
				return self.temporary(element,
					f"wvrt_owned_array_replace({slot}, {slot}_drop, {view.c}, {index.c}, {value.c}, "
					f"-1, {node.line}, {node.line})")
			# Nested byte arrays retain their established pointer-valued representation.
			if element == _OWNED_BYTE_ROW:
				return self.temporary(element,
					f"wvrt_array_replace_row_at_span({view.c}, {index.c}, {value.c}, -1, {node.line}, {node.line})")
			return self.temporary(element,
				f"wvrt_array_replace_value({c_type(element)}, {view.c}, {index.c}, {value.c}, "
				f"-1, {node.line}, {node.line})")

		# Removing an owned record transfers its array slot to the caller.
		if expr.tag == "[]:remove":
			target, subscript = form(expr, arity=2).operands
			binding, owner = self.project(target, named=True)
			kind = owner.kind
			# Removal mutates the selected owned array, including through an exclusive record formal.
			if not isinstance(kind, BufferType) or not binding.writable:
				raise SourceError(target.line)
			element = kind.element
			# Mapping removes both copyable jobs and owning result records.
			if kind.access != OWNED or not isinstance(element, Record) or element.native:
				raise SourceError(target.line)
			index = self.array_u32(subscript)
			# Plain records have no live-slot marker or drop operation.
			if copyable(element):
				return self.temporary(element,
					f"wvrt_array_remove_value({element.c_name}, {owner.c}, {index.c}, -1, {node.line}, {node.line})")
			self.owned_slots.add(element)
			return self.temporary(element,
				f"wvrt_owned_array_remove({element.c_name}_slot, {owner.c}, {index.c}, -1, {node.line}, {node.line})")

		# Read the element count of the live owner or received view.
		if expr.tag == "[]:len":
			target, = form(expr, arity=1).operands
			_, _, fields = self.array_access(target, node.line)
			return self.temporary(U32, f"{fields}wvrt_length")

		# Copy an element through either descriptor after checking its index.
		if expr.tag == "[]:get":
			target, subscript = form(expr, arity=2).operands
			_, kind, fields = self.array_access(target, node.line)
			element = kind.element
			# A slot with ownership must be loaned or transferred explicitly.
			if owns(element):
				raise SourceError(node.line)
			index = self.array_u32(subscript)
			# A typed access copies a record value or a shared row descriptor.
			if element != U8:
				return self.temporary(element, self.typed_element(fields, element, index, node.line))
			return self.temporary(
				U8, f"wvrt_slice_load_u8({fields}wvrt_items, {fields}wvrt_length, "
				f"{index.c}, {self.site(node.line)})"
			)

		prefix, _, predicate = expr.tag.partition(":")
		# Capture once and shift unsigned bits so signed encoders preserve their two's-complement bytes.
		if expr.tag in ("u64:to-le-bytes", "i32:to-le-bytes", "i64:to-le-bytes"):
			operand, = form(expr, arity=1).operands
			value = self.typed(operand, prefix)
			width = 4 if prefix == I32 else 8
			kind = FixedArrayType(U8, width)
			self.fixed_arrays.add(kind)
			bits = f"(({c_type(U32 if width == 4 else U64)}){value.c})"
			items = (f"(uint8_t)({bits} >> {shift})" for shift in range(0, width * 8, 8))
			return self.temporary(kind, fixed_array_braces(items))

		# Decode the exact number of bytes using the runtime's endian-independent path.
		width = BYTE_DECODER_WIDTHS.get(expr.tag)
		if width is not None:
			operand, = form(expr, arity=1).operands
			data = self.borrow(operand, _BYTE_VIEW)
			endian = "true" if predicate == "from-be-bytes" else "false"
			return self.temporary(prefix, f"({c_type(prefix)})wvrt_int_from_bytes("
				f"{data.c}, {width}, {endian}, -1, {node.line}, {node.line})")

		# The library codecs check output sizes before allocating their byte buffers.
		if expr.tag in {"u32:add-checked", "u32:mul-checked"}:
			left, right = form(expr, arity=2).operands
			first = self.typed(left, U32)
			second = self.typed(right, U32)
			check = "__builtin_add_overflow" if expr.tag == "u32:add-checked" else "__builtin_mul_overflow"
			return self.temporary(U32, f"wvrt_int_checked({check}, uint32_t, "
				f"{first.c}, {second.c}, -1, {node.line}, {node.line})")

		step = STEP_OPS.get(predicate)
		wrapping = WRAPPING_OPS.get(f"{prefix}:{step}" if step is not None else expr.tag)
		# Evaluate exact-type operands in order before performing wrapping arithmetic.
		if wrapping is not None:
			kind, helper = wrapping
			# A unary step uses the existing arithmetic helper with an implicit one.
			if step is not None:
				operand, = form(expr, arity=1).operands
				value = self.typed(operand, kind)
				return self.temporary(kind, f"{helper}({value.c}, 1)")
			left, right = form(expr, arity=2).operands
			first = self.typed(left, kind)
			second = self.typed(right, kind)
			return self.temporary(kind, f"{helper}({first.c}, {second.c})")

		# The driver increments an unsigned 64-bit counter with wrapping arithmetic.
		if expr.tag == "u64:inc":
			operand, = form(expr, arity=1).operands
			value = self.typed(operand, U64)
			return self.temporary(U64, f"{value.c} + UINT64_C(1)")

		zero_comparison = ZERO_PREDICATES.get(predicate)
		# Reuse the same typed operators when a zero operand is implicit.
		if zero_comparison is not None:
			comparison, reverse = zero_comparison
			operation = BINARY_OPS.get(f"{prefix}:{comparison}")
			# A unary alias cannot introduce a type the binary seed does not support.
			if operation is not None:
				kind, result, operator = operation
				operand, = form(expr, arity=1).operands
				value = self.typed(operand, kind)
				# Keep the operand evaluation when unsigned comparison with zero is constant.
				if kind in (U8, U32, U64) and predicate in ("ltz", "not-ltz"):
					truth = "true" if predicate == "not-ltz" else "false"
					return self.temporary(result, f"((void){value.c}, {truth})")
				left, right = ("0", value.c) if reverse else (value.c, "0")
				return self.temporary(result, f"{left} {operator} {right}")

		# Fieldless comparisons preserve nominal identity and evaluate each operand exactly once.
		# Use the fieldless enum's own zero-based discriminant for explicit ordinal reads.
		if expr.tag == "enum:ordinal":
			value = self.expression(form(expr, arity=1).operands[0])
			# Payload-bearing enums and non-enums have no ordinal operation.
			if not isinstance(value.kind, Record) or value.kind.tag_variants is None:
				raise SourceError(expr.line)
			return self.temporary(U32, f"(uint32_t){value.c}")

		if expr.tag in {"enum:eq", "enum:not-eq"}:
			left, right = form(expr, arity=2).operands
			first = self.expression(left)
			# Payload enums and ordinary records have no implicit equality contract.
			if not isinstance(first.kind, Record) or first.kind.tag_variants is None:
				raise SourceError(left.line)
			second = self.typed(right, first.kind)
			operator = "==" if expr.tag == "enum:eq" else "!="
			return self.temporary(BOOL, f"{first.c} {operator} {second.c}")

		binary = BINARY_OPS.get(expr.tag)
		# Evaluate both exact-type operands in source order.
		if binary is not None:
			kind, result, operator = binary
			left, right = form(expr, arity=2).operands
			first = self.typed(left, kind)
			second = self.typed(right, kind)
			# Recover a signed bitwise word without a checked numeric conversion.
			if expr.tag == "i32:or":
				bits = f"(uint32_t){first.c} | (uint32_t){second.c}"
				return self.temporary(I32, f"wvrt_i32_from_wrapped_bits({bits})")
			# Promoted byte addition and subtraction fit int; retain their modulo-256 result.
			if kind == result == U8:
				return self.temporary(U8, f"(uint8_t)({first.c} {operator} {second.c})")
			# Keep the full unsigned product before reducing it to the low word.
			if expr.tag == "u32:mul":
				return self.temporary(U32, f"(uint32_t)((uint64_t){first.c} * {second.c})")
			# Multiply as unsigned bits so signed overflow has Wove wrapping semantics.
			if expr.tag == "i32:mul":
				product = f"(uint32_t)((uint64_t)(uint32_t){first.c} * (uint32_t){second.c})"
				return self.temporary(I32, f"wvrt_i32_from_wrapped_bits({product})")
			# Reuse exact-width runtime division, including zero and signed minimum/-one handling.
			if expr.tag in ("i64:div", "u64:div", "u64:rem"):
				word = "int64_t" if kind == I64 else "uint64_t"
				remainder = "true" if operator == "%" else "false"
				return self.temporary(kind,
					f"wvrt_int_divide_at_span({word}, {first.c}, {second.c}, {remainder}, -1, {node.line}, {node.line})")
			# Signed 64-bit arithmetic also wraps through its unsigned representation.
			if result == I64:
				bits = f"(uint64_t){first.c} {operator} (uint64_t){second.c}"
				return self.temporary(I64, f"wvrt_i64_from_wrapped_bits({bits})")
			# Guard both division operations at the original seed source location.
			if expr.tag in ("u32:div", "u32:rem"):
				remainder = "true" if operator == "%" else "false"
				return self.temporary(
					result, f"wvrt_u32_divide({first.c}, {second.c}, {remainder}, {self.site(node.line)})"
				)
			# The runtime handles signed quotient and remainder edge cases.
			if expr.tag in ("i32:div", "i32:rem"):
				remainder = "true" if operator == "%" else "false"
				return self.temporary(I32,
					f"wvrt_i32_divide_at_span({first.c}, {second.c}, {remainder}, -1, {node.line}, {node.line})")
			return self.temporary(result, f"{first.c} {operator} {second.c}")

		shift = SHIFT_OPS.get(predicate)
		# Check the exact signed shift count before passing the unsigned word to C.
		if (prefix in (U32, U64) or expr.tag == "i32:shl") and shift is not None:
			left, right = form(expr, arity=2).operands
			word = self.typed(left, prefix)
			count = self.typed(right, I32)
			# Signed left shifts retain the existing runtime's wrapped word and checked count.
			if prefix == I32:
				return self.temporary(I32,
					f"wvrt_i32_shift_at_span({word.c}, {count.c}, false, -1, {node.line}, {node.line})")
			# Preserve the location-bearing seed helper for 32-bit operations.
			if prefix == U32:
				return self.temporary(
					U32, f"(uint32_t)((uint64_t){word.c} {shift} "
					f"wvrt_u32_shift_count({count.c}, {self.site(node.line)}))"
				)
			return self.temporary(
				U64, f"{word.c} {shift} wvrt_u64_shift_count_at_span({count.c}, -1, {node.line}, {node.line})"
			)

		# BLAKE2b rotates an unsigned word using the existing runtime operation.
		if expr.tag == "u64:rotr":
			left, right = form(expr, arity=2).operands
			word = self.typed(left, U64)
			count = self.typed(right, I32)
			return self.temporary(
				U64, f"wvrt_u64_rotr_at_span({word.c}, {count.c}, -1, {node.line}, {node.line})"
			)

		# An explicit text copy evaluates its direct native producer exactly once.
		if expr.tag == "native:copy-cstr":
			# Only record copies have a member operand.
			if len(expr.operands) not in (1, 2):
				raise SourceError(expr.line)
			producer, *members = expr.operands
			request = NativeStringResult(field=identifier(members[0]) if members else None)
			return self.call(checked_form(producer, "call"), request)
		# Lower the already checked call and its native argument adaptations.
		if expr.tag == "call":
			return self.call(expr)

		raise SourceError(node.line)

	# Transfer an owner once and leave its source slot empty on the continuing path.
	def move_owner(self, node: Form) -> Value:
		target, = form(node, arity=1).operands
		target = self.access_form(target)
		unwrap = target if isinstance(target, Form) and target.tag == "optional:unwrap" else None
		# An unwrap exposes the payload of a named optional owner.
		if unwrap is not None:
			target, = checked_form(unwrap, "optional:unwrap", 1).operands
		projected = isinstance(target, Form) and target.tag == "struct:get"
		detached_field = False
		# Terminal child transfers and detached read fields both clear their original slot.
		if projected:
			binding, value = self.project(target, named=True)
			root = binding.value.kind if binding is not None else None
			detached_field = not terminal_record_field(value.kind) and detached_owner_field(value.kind)
			# Moving the direct retained field consumes the whole binding after synchronized cleanup.
			if (isinstance(root, Record) and root.drop_hook and root.drop_hook.retained
				and isinstance(target.operands[0], Atom) and identifier(target.operands[1]) == root.drop_hook.retained[1]):
				owner = self.binding(target.operands[0])
				self.emit_line(f"{root.c_name}_cleanup(&({owner.value.c}));")
				result = self.temporary(value.kind, value.c)
				self.emit_line(f"{value.c} = NULL;")
				self.moved.add(owner)
				return result
			# Only the sole native owner in an ordinary local wrapper can move out as a handle.
			if (binding.sealed_field or unwrap is not None or not isinstance(root, Record) or root.native
				or not (terminal_record_field(value.kind) or detached_field or handle_record(root))):
				raise SourceError(target.line)
		else:
			binding = self.binding(target)
			value = binding.value
		kind = value.kind
		# Transfer a direct affine borrowed option without releasing its caller-owned backing.
		if isinstance(kind, OptionalView) and kind.payload.access == MUT and unwrap is None and not projected:
			result = self.temporary(kind, value.c)
			self.moved.add(binding)
			self.emit_line(f"{value.c} = ({c_type(kind)}){{0}};")
			return result
		# Only an owning value can be transferred.
		if not owns(kind):
			raise SourceError(node.line)
		storage = value.c
		expression = storage
		# A transfer clears both presence and the embedded resource in the original slot.
		if isinstance(kind, OptionalRecord):
			if unwrap is not None:
				self.emit_line(f"wvrt_optional_require_present_at_span({storage}.wvrt_present, -1, {unwrap.line}, {unwrap.line});")
				result = self.temporary(kind.payload, f"{storage}.wvrt_value")
			else:
				result = self.temporary(kind, storage)
			self.emit_line(f"{storage} = ({c_type(kind)}){{0}};")
			self.moved.add(binding)
			return result
		# Check presence before clearing the original slot.
		if unwrap is not None:
			# Once present, the payload keeps its exact array type.
			if not isinstance(kind, OptionalOwner):
				raise SourceError(unwrap.line)
			kind = kind.payload
			expression = f"wvrt_require_array_at_span({storage}, -1, {unwrap.line}, {unwrap.line})"
		result = self.temporary(kind, expression)
		# Detached read fields keep unaffected siblings live; their emptied slot is still dropped safely.
		if not detached_field:
			self.moved.add(binding)
		empty = f"({c_type(kind)}){{0}}" if isinstance(kind, Record) else "NULL"
		self.emit_line(f"{storage} = {empty};")
		return result

	# Release owned slots from the scopes being exited in reverse declaration order.
	def cleanup(self, scopes: list[dict[str, Binding]]) -> None:
		# Clean up inner scopes before outer ones.
		for scope in reversed(scopes):
			# An earlier declaration outlives a later one in the same scope.
			for binding in reversed(scope.values()):
				# Use the same cleanup as an owning record slot.
				for statement in drop_statements(binding.value.kind, binding.value.c):
					self.emit_line(statement)

	# Evaluate the return value before releasing every scope the return leaves.
	def emit_return(self, node: Form) -> None:
		# A void return leaves the function without a value.
		if self.function.result == VOID:
			form(node, arity=0)
			exit_line = "return;"
		# Evaluate the result before dropping the scopes it can read.
		else:
			operand, = form(node, arity=1).operands
			value = self.typed(operand, self.function.result)
			exit_line = f"return {value.c};"
		self.cleanup(self.scopes)
		self.emit_line(exit_line)

	# Recognize a native status check whose failure exits the process immediately.
	def guarded_native(self, node: Node) -> tuple[NativeEffect | None, tuple[Node, ...]]:
		if not isinstance(node, Form) or node.tag != "if" or len(node.operands) != 2:
			return None, ()
		check, failure = node.operands
		# Only zero-success checks can introduce the seed's straight-line lock region.
		if not isinstance(check, Form) or check.tag not in (":nez?", "i32:not-eqz?", "i32:nez?") or len(check.operands) != 1:
			return None, ()
		call, = check.operands
		if not isinstance(call, Form) or call.tag != "call" or not call.operands:
			return None, ()
		target = self.functions.get(identifier(call.operands[0]))
		if not isinstance(target, NativeFunction) or target.effect is None:
			return None, ()
		# A failing native call must terminate before another loan can be made.
		exit_call, = checked_form(failure, "then", 1).operands
		name, = checked_form(exit_call, "call", 1).operands
		terminate = self.functions.get(identifier(name))
		if not isinstance(terminate, NativeFunction) or terminate.effect is not NativeEffect.EXIT:
			raise SourceError(failure.line)
		return target.effect, call.operands[1:]

	# Identify a single direct mutable loan into the synchronized formal.
	def synchronized_place(self, arg: Node) -> tuple[str, str]:
		operand, = checked_form(arg, "&mut", 1).operands
		base, member = checked_form(self.access_form(operand), "struct:get", 2).operands
		return identifier(base), identifier(member)

	# Restrict interior writes to a checked visit bracketed by matching lock and unlock calls.
	def synchronized_arguments(self, nodes: tuple[Node, ...]) -> set[int]:
		# Ordinary functions have no shared lock-bearing formal.
		if not nodes or not any(isinstance(t, RecordRef) and t.record.synchronized for _, t in self.function.params):
			return set()
		effect, args = self.guarded_native(nodes[0])
		if effect is not NativeEffect.ACQUIRE or len(args) != 1:
			return set()
		owner, lock = self.synchronized_place(args[0])
		binding = self.find_binding(owner)
		if binding is None or not isinstance(binding.value.kind, RecordRef):
			return set()
		record = binding.value.kind.record
		if not record.synchronized or record.synchronized[0] != lock:
			return set()
		allowed = {id(args[0])}
		payload = record.synchronized[1]
		visited = False
		# A wait can retry the predicate before the single operation. Notifications follow it.
		for node in nodes[1:]:
			if not isinstance(node, Form):
				raise SourceError(node.line)
			# Only a direct Wove callback can visit the protected data.
			if not visited and node.tag in ("while", "let"):
				call, *rest = checked_form(node, arity=2 if node.tag == "while" else 1).operands
				parts = checked_form(call, "call").operands
				if len(parts) < 2:
					raise SourceError(call.line)
				operation = self.functions.get(identifier(parts[0]))
				if not isinstance(operation, Function) or operation.result not in SCALAR_TYPES:
					raise SourceError(call.line)
				data = parts[1]
				if self.synchronized_place(data) != (owner, payload):
					raise SourceError(data.line)
				allowed.add(id(data))
				# A result binding ends the predicate phase.
				if node.tag == "let":
					visited = True
					continue
				wait, = checked_form(rest[0], "body", 1).operands
				effect, args = self.guarded_native(wait)
				if effect is not NativeEffect.WAIT or len(args) != 2 or self.synchronized_place(args[1]) != (owner, lock):
					raise SourceError(node.line)
			else:
				effect, args = self.guarded_native(node)
				if not visited or len(args) != 1:
					raise SourceError(node.line)
				# Release must address the same lock that began this visit.
				if effect is NativeEffect.RELEASE and self.synchronized_place(args[0]) == (owner, lock):
					allowed.add(id(args[0]))
					return allowed
				if effect is not NativeEffect.NOTIFY:
					raise SourceError(node.line)
			if self.synchronized_place(args[0])[0] != owner:
				raise SourceError(node.line)
			allowed.update(map(id, args))
		raise SourceError(nodes[0].line)

	# Walk the same active statements used to establish the synchronized region.
	def statements(self, nodes: tuple[Node, ...]) -> bool:
		continues = True
		nodes = tuple(selected_statements(nodes))
		self.protected.update(self.synchronized_arguments(nodes))
		# A terminating statement still lets the walker check for trailing statements.
		for node in nodes:
			# Point to the first unreachable statement after a terminator.
			if not continues:
				raise SourceError(node.line)
			continues = self.statement(node)
		return continues

	# Enter a scope for an ordinary conditional arm.
	def block(self, node: Form) -> bool:
		self.scopes.append({})
		return self.scoped_statements(node)

	# Release the current scope's owners on normal fallthrough.
	def scoped_statements(self, node: Form) -> bool:
		continues = self.statements(node.operands)
		# A terminating statement has already dropped the locals in this block.
		if continues:
			self.cleanup(self.scopes[-1:])
		scope = self.scopes.pop()
		self.moved.difference_update(scope.values())
		return continues

	# Emit a boolean branch and merge ownership on paths that reach its join.
	def conditional(self, node: Form) -> bool:
		# An if has a condition, a then arm, and at most one else arm.
		if len(node.operands) not in (2, 3):
			raise SourceError(node.line)
		test, then_node, *otherwise = node.operands
		then_arm = checked_form(then_node, "then")
		else_arm = checked_form(otherwise[0], "else") if otherwise else None
		condition = self.typed(test, BOOL)

		# Both arms start with the state after evaluating the condition.
		incoming = self.moved.copy()
		self.emit_line(f"if ({condition.c}) {{")
		then_continues = self.block(then_arm)
		then_moved = self.moved if then_continues else set()
		self.moved = incoming

		# An omitted else reaches the join with the incoming state.
		else_continues = True
		# Emit the explicit else in its own scope from the incoming state.
		if else_arm is not None:
			self.emit_line("} else {")
			else_continues = self.block(else_arm)
		self.emit_line("}")

		# Any continuing arm can make an outer owner unavailable at the join.
		self.moved = then_moved | self.moved if else_continues else then_moved
		return then_continues or else_continues

	# Select one integer case without adding a C switch that could intercept an enclosing loop exit.
	def integer_match(self, node: Form, arm_body=None) -> bool:
		# A match needs its scrutinee before any case can be lowered.
		if not node.operands:
			raise SourceError(node.line)
		subject_node, *written = node.operands
		value = self.expression(subject_node)
		# Expression matches add no owning-subject or branch-result lifetime semantics.
		if arm_body is not None and not copyable(value.kind):
			raise SourceError(subject_node.line)
		# Fieldless enums use nominal signed ordinals and ordinary lexical match arms.
		if isinstance(value.kind, Record) and value.kind.tag_variants is not None:
			from tag_enums import emit_match
			return emit_match(self, self.temporary(value.kind, value.c), written, node, arm_body)
		# Payload outcomes retain their actual slot when owning and capture a copyable scrutinee once.
		if isinstance(value.kind, Record) and value.kind.payload_variants is not None:
			from payload_enums import emit_match
			subject = self.temporary(value.kind, value.c) if copyable(value.kind) else value
			return emit_match(self, subject, written, node, arm_body)
		# The added expression slice needs only declaration-owned enum patterns.
		if arm_body is not None:
			raise SourceError(subject_node.line)
		# This fixed slice reuses the seed's existing integer values and literal patterns.
		if value.kind not in SCALAR_LIMITS:
			raise SourceError(subject_node.line)
		subject = self.temporary(value.kind, value.c)
		arms = []
		# Resolve the fixed integer patterns before opening any selected case scope.
		for written_arm in written:
			arm = checked_form(written_arm, "case")
			# Every supported case starts with its integer pattern or explicit fallback.
			if not arm.operands:
				raise SourceError(arm.line)
			pattern, *statements = arm.operands
			fallback = isinstance(pattern, Atom) and not pattern.quoted and pattern.text == "_"
			choice = None if fallback else self.typed(pattern, value.kind)
			arms.append((choice, Form("body", tuple(statements), arm.line, tag_line=arm.tag_line)))
		incoming = self.moved.copy()
		continuing = []
		opened = False
		fallback = False
		# Every arm begins with the same outer ownership state and has its own local scope.
		for choice, body in arms:
			self.moved = incoming.copy()
			# An explicit fallback is the final selected path of the valid source form.
			if choice is None:
				self.emit_line("} else {" if opened else "{")
				fallback = True
			else:
				prefix = "} else if" if opened else "if"
				self.emit_line(f"{prefix} ({subject.c} == {choice.c}) {{")
			opened = True
			# Existing block cleanup handles normal fallthrough, returns and enclosing-loop exits.
			if self.block(body):
				continuing.append(self.moved.copy())
		# Close the single if/else chain after every case has been emitted.
		if opened:
			self.emit_line("}")
		# A statement match without fallback can leave all cases unselected.
		if not fallback:
			continuing.append(incoming)
		self.moved = set().union(*continuing)
		return bool(continuing)

	# Emit a pre-test loop with one body scope per iteration.
	def loop(self, node: Form) -> bool:
		test, body_node = form(node, arity=2).operands
		body = checked_form(body_node, "body")
		loop = LoopScope(len(self.scopes), self.moved.copy())
		self.loops.append(loop)
		self.emit_line("while (true) {")
		self.scopes.append({})
		condition = self.typed(test, BOOL)
		exit_moved = self.moved.copy()
		# A literal true loop reaches its successor only by an explicit break.
		if condition.c != "true":
			self.emit_line(f"if (!{condition.c}) {{ break; }}")
		continues = self.scoped_statements(body)
		self.finish_loop(node, continues, exit_moved)
		return condition.c != "true" or loop.found_break

	# Check the back edge and expose moves from paths that exit a loop.
	def finish_loop(self, node: Form, continues: bool, exit_moved: set[Binding]) -> None:
		loop = self.loops.pop()
		# Outer owners available at entry must survive every path back to the test.
		if continues and self.moved - loop.incoming:
			raise SourceError(node.line)
		self.moved = exit_moved | loop.break_moved
		self.emit_line("}")

	# Emit a half-open range or a shared array iteration with one fixed input.
	def for_loop(self, node: Form) -> None:
		binder, iterator, body_node = form(node, arity=3).operands
		pattern = checked_form(binder, "let", 0)
		names = tuple(value_identifier(name) for name in pattern.names)
		body = checked_form(body_node, "body")
		source = checked_form(shared_borrow_form(iterator))
		# The range endpoints evaluate once, before the loop's binding exists.
		if source.tag == "range":
			start_node, end_node = form(source, arity=2).operands
			start = self.expression(start_node)
			# Range iteration needs one name and an exact integer width.
			if len(names) != 1 or start.kind not in (I32, U32, U64):
				raise SourceError(source.line)
			end = self.typed(end_node, start.kind)
			view = None
		# A shared source stays borrowed until every iteration completes.
		else:
			target, = checked_form(source, "&", 1).operands
			_, value = self.project(target, named=True)
			# Indexed iteration introduces a separate name for the current row.
			if not isinstance(value.kind, (BufferType, FixedArrayType)) or len(set(names)) != len(names):
				raise SourceError(source.line)
			view = self.borrow(source, BufferType(SHARED, value.kind.element))
			start = Value(U32, "0")
			end = Value(U32, f"{view.c}.wvrt_length")
		index = self.value_slot(start.kind)
		self.emit_line(f"for ({c_type(index.kind)} {index.c} = {start.c}; {index.c} < {end.c}; ++{index.c}) {{")
		loop = LoopScope(len(self.scopes), self.moved.copy())
		self.loops.append(loop)
		scope = {}
		self.scopes.append(scope)
		# A range binds the cursor, and an indexed view binds it before the row.
		if view is None or len(names) == 2:
			scope[names[0]] = Binding(index)
		# Copy a row or borrow an owned byte row without moving it.
		if view is not None:
			fields = view.c + "."
			element = view.kind.element
			# The seed's owned row layout provides a checked borrowed byte descriptor.
			if element == _OWNED_BYTE_ROW:
				item = self.temporary(_BYTE_VIEW,
					f"wvrt_array_borrow_row_at_span({view.c}, {index.c}, -1, {node.line}, {node.line})")
			# Scalar, copyable record and host argv rows are ordinary C values.
			elif copyable(element) or element == _BYTE_VIEW:
				item = self.temporary(element, self.typed_element(fields, element, index, node.line))
			else:
				raise SourceError(source.line)
			self.emit_line(f"(void){item.c};")
			scope[names[-1]] = Binding(item)
		continues = self.scoped_statements(body)
		self.finish_loop(node, continues, loop.incoming)

	# Drop all iteration locals before a break or continue crosses their scopes.
	def loop_exit(self, node: Form) -> None:
		form(node, arity=0)
		# An exit must belong to an enclosing loop.
		if not self.loops:
			raise SourceError(node.line)
		loop = self.loops[-1]
		outer_moved = self.moved.intersection(binding for scope in self.scopes[:loop.depth]
			for binding in scope.values())
		# A break contributes its outer ownership state to the loop successor.
		if node.tag == "break":
			loop.found_break = True
			loop.break_moved.update(outer_moved)
		# A continue must restore owners before returning to the loop header.
		elif outer_moved - loop.incoming:
			raise SourceError(node.line)
		self.cleanup(self.scopes[loop.depth:])
		self.emit_line(f"{node.tag};")

	# Lower a statement and report whether execution can continue past it.
	def statement(self, node: Node) -> bool:
		statement = node = checked_form(self.access_form(self.assignment_form(node)))
		# Branches emit and join their own lexical scopes.
		if statement.tag == "if":
			return self.conditional(statement)

		# Integer cases retain ordinary block scopes and do not fall through to later arms.
		if statement.tag == "match":
			return self.integer_match(statement)

		# A pre-test loop can fall through when its condition becomes false or it breaks.
		if statement.tag == "while":
			return self.loop(statement)

		# An empty or exhausted iterator always has a natural exit.
		if statement.tag == "for":
			self.for_loop(statement)
			return True

		# Loop exits terminate only the current statement path.
		if statement.tag in ("break", "continue"):
			self.loop_exit(statement)
			return False

		# Assignment replaces the value in the named mutable slot.
		if statement.tag == "set":
			target, operand = form(statement, arity=2).operands
			target = self.access_form(target)
			projected = isinstance(target, Form)
			# Project before evaluating the replacement, retaining the actual field storage.
			if projected:
				binding, destination = self.project(target, named=True)
			else:
				binding = self.find_binding(identifier(target))
				# A moved owner still has a slot that an assignment can refill.
				if binding is None:
					raise SourceError(target.line)
				destination = binding.value
			kind = destination.kind
			replace_owner = (isinstance(kind, BufferType) and kind.access == OWNED
				or isinstance(kind, Record) and owns(kind) and (not projected or detached_owner_field(kind)))
			copy_value = kind in SCALAR_TYPES or isinstance(kind, (Record, OptionalRecord, OptionalScalar)) and copyable(kind) or binding.native
			# Whole owning records reuse their existing slot and recursive cleanup.
			if not binding.writable or not (copy_value or replace_owner):
				raise SourceError(node.line)
			value = self.typed(operand, kind)
			# The replacement can read or move the old owner before the slot is retired.
			if replace_owner:
				# Nested fields share the same reverse-order destruction as lexical cleanup.
				for statement in drop_statements(kind, destination.c):
					self.emit_line(statement)
				# Only a whole-slot replacement restores a moved root binding.
				if not projected:
					self.moved.discard(binding)
			self.emit_line(f"{destination.c} = {value.c};")
			return True

		# A return exits the function and every enclosing block.
		if statement.tag == "return":
			self.emit_return(statement)
			return False

		# Append one captured element through the array's existing representation.
		if statement.tag == "[]:push":
			target, operand = form(statement, arity=2).operands
			binding, owner = self.project(target, named=True)
			kind = owner.kind
			element = kind.element if isinstance(kind, BufferType) and kind.access == OWNED else None
			owning_record = isinstance(element, Record) and not element.native and owns(element)
			plain_value = copyable(element) and clearable_byte_record(element)
			# Named mutable fields and whole bindings retain their actual owned-array storage.
			if not binding.writable or not (plain_value or element == _OWNED_BYTE_ROW or owning_record):
				raise SourceError(target.line)
			# Capture the original descriptor before evaluating an incoming value or growing its backing.
			owner = self.temporary(kind, owner.c)
			# Evaluate the incoming value once before growth can replace the backing storage.
			value = self.typed(operand, element)
			# Copy an addressable scalar or borrow-free record before a self-aliased source can be invalidated.
			if plain_value:
				value = self.temporary(element, value.c)
			# The owning slot helper transfers the record and retires it if growth traps.
			if owning_record:
				self.owned_slots.add(element)
				slot = f"{element.c_name}_slot"
				self.emit_line(f"wvrt_owned_array_push({slot}, {owner.c}, {value.c}, -1, {node.line}, {node.line});")
			# Plain values and byte rows share their existing raw-array append ABI.
			else:
				self.emit_line(f"wvrt_array_push_at_span({owner.c}, &{value.c}, -1, {node.line}, {node.line});")
			return True

		# Truncate byte paths as well as copyable record and u32 compiler metadata.
		if statement.tag == "[]:truncate":
			target, count = form(statement, arity=2).operands
			binding, owner = self.project(target, named=True)
			kind = owner.kind
			# Keep writable ownership mandatory; only actual row and inline-field representations are admitted.
			if (not binding.writable or not isinstance(kind, BufferType) or kind.access != OWNED
					or not (kind.element in (U8, U32) or (isinstance(kind.element, Record) and copyable(kind.element)))):
				raise SourceError(target.line)
			captured = self.temporary(kind, owner.c)
			length = self.array_u32(count)
			self.emit_line(f"wvrt_array_truncate_at_span({captured.c}, {length.c}, -1, {node.line}, {node.line});")
			return True

		# Store directly into the backing storage of a mutable owner or view.
		if statement.tag == "[]:set":
			target, subscript, operand = form(statement, arity=3).operands
			binding, kind, fields = self.array_access(target, node.line, writable=True)
			element = kind.element
			owning_record = isinstance(element, Record) and owns(element)
			# Capture the index before the incoming value, preserving source evaluation order.
			index = self.array_u32(subscript)
			value = self.typed(operand, element)
			# Storing an owning record transfers its fields and retires the previous slot.
			if owning_record:
				self.owned_slots.add(element)
				slot = f"{element.c_name}_slot"
				view = array_view(fields, MUT)
				self.emit_line(
					f"wvrt_owned_array_store({slot}, {slot}_drop, {view}, {index.c}, {value.c}, "
					f"-1, {node.line}, {node.line});")
			# A row store transfers the incoming allocation and drops any previous owner.
			elif element == _OWNED_BYTE_ROW:
				view = array_view(fields, MUT)
				self.emit_line(f"wvrt_array_store_row_at_span({view}, {index.c}, {value.c}, -1, {node.line}, {node.line});")
			# The existing byte path checks the signed index.
			elif element == U8:
				self.emit_line(
					f"wvrt_slice_store_u8({fields}wvrt_items, {fields}wvrt_length, "
					f"{index.c}, {value.c}, {self.site(node.line)});"
				)
			# The checked element index selects one writable record slot.
			else:
				slot = self.typed_element(fields, element, index, node.line, writable=True)
				self.emit_line(f"{slot} = {value.c};")
			return True

		# Calls used as statements complete without a result.
		if statement.tag == "call":
			self.typed(statement, VOID)
			return True

		# Every other statement in the seed introduces a binding.
		if statement.tag not in ("let", "let-mut"):
			raise SourceError(node.line)
		# Environment-backed locals remain outside the compiler-used seed subset.
		if environment_name(statement) is not None:
			raise SourceError(statement.line)
		initializer, = form(statement, arity=1).operands
		initializer = shared_borrow_form(initializer)
		name, = statement.names
		symbol = value_identifier(name)
		scope = self.scopes[-1]
		# Each name can be declared once in the current lexical scope.
		if symbol in scope:
			raise SourceError(name.line)
		# A local view keeps the original descriptor's permission and storage without owning it.
		if statement.tag == "let" and isinstance(initializer, Form) and initializer.tag in ("&", "&mut"):
			value = self.borrow(initializer, None)
		else:
			value = self.expression(initializer)
		# A binding needs an ordinary value or a view.
		if value.kind == VOID:
			raise SourceError(initializer.line)
		writable = statement.tag == "let-mut"
		# A mutable copyable binding needs its own slot.
		if writable and copyable(value.kind):
			value = self.temporary(value.kind, value.c)
		scope[symbol] = Binding(value, writable=writable)
		# Wove can ignore a local result while retaining its evaluated initializer.
		self.emit_line(f"(void)({value.c});")
		return True

	# Emit the function and require a result from each value-returning exit path.
	def emit(self, retained: tuple[str, ...] = ()) -> list[str]:
		body = self.function.body
		self.lines.append(signature(self.function) + " {")
		# Every named parameter may be unused in the Wove body.
		for index in range(len(self.function.params)):
			self.emit_line(f"(void)wv_value_{index};")
		# Keep loaded provider functions and module bindings private while marking them used.
		for name in retained:
			self.emit_line(f"(void){name};")
		# A path reaching the end of the body may only exit a void function.
		if self.statements(body.operands):
			# A result must be supplied by an explicit return.
			if self.function.result != VOID:
				raise SourceError(body.line)
			self.cleanup(self.scopes)
		self.lines.extend(["}", ""])
		return self.lines


# Select bootstrap declarations against the target of the generated C.
def cfg_matches(node: Node) -> bool:
	# The seed recognizes bootstrap and excludes tests.
	if isinstance(node, Atom):
		predicate = identifier(node, WORD)
		# Keep the existing rejection of unknown flag predicates.
		if predicate not in ("bootstrap", "test"):
			raise SourceError(node.line)
		return predicate == "bootstrap"
	# Negation has exactly one child.
	if node.tag == "not":
		predicate, = form(node, arity=1).operands
		return not cfg_matches(predicate)
	# Evaluate every child so selection does not hide malformed expressions.
	if node.tag in ("all", "any"):
		results = [cfg_matches(child) for child in node.operands]
		return all(results) if node.tag == "all" else any(results)
	operand, = form(node, arity=1).operands
	# The trusted seed has no explicit Wove flags; the recognized unary form observes that empty set.
	if node.tag == "flag":
		return False
	# Target identity takes a quoted OS or architecture name.
	if node.tag in ("os", "arch"):
		# A bare atom is not a target name.
		if not isinstance(operand, Atom) or not operand.quoted or not IDENTIFIER.fullmatch(operand.text):
			raise SourceError(operand.line)
		os_name, arch, _ = compiler_target()
		return operand.text == (os_name if node.tag == "os" else arch)
	# Deployment bounds are inclusive and match only when Clang reports a deployment.
	if node.tag in ("os_min", "os_max"):
		# Versions are nonnegative decimal atoms in the native selector.
		if not isinstance(operand, Atom) or operand.quoted or not re.fullmatch(r"[0-9]+", operand.text):
			raise SourceError(operand.line)
		digits = operand.text.lstrip("0") or "0"
		# Keep the deployment representable in the same signed domain.
		if len(digits) > 10 or (bound := int(digits)) > SCALAR_LIMITS[I32][1]:
			raise SourceError(operand.line)
		_, _, deployment = compiler_target()
		# A target without deployment metadata cannot satisfy either bound.
		if deployment == "-":
			return False
		version = int(deployment)
		return version >= bound if node.tag == "os_min" else version <= bound
	raise SourceError(node.line)


# Apply the seed's known selection pragmas to an eligible form.
def metadata_enabled(node: Form, *, selectable: bool = False) -> bool:
	environment_name(node)
	enabled = True
	# Other metadata entries and unknown pragma payloads stay opaque to Stage 1.
	for entry in node.metadata:
		# Only pragma entries affect selection.
		if entry.tag != "@pragma":
			continue
		# Validate every known directive, including those after an exclusion.
		for directive in entry.operands:
			pragma = form(directive)
			# Each cfg must permit the bootstrap build.
			if pragma.tag == "cfg":
				predicate, = form(pragma, arity=1).operands
				selected = cfg_matches(predicate)
			# Test declarations are excluded from the bootstrap build.
			elif pragma.tag == "test":
				form(pragma, arity=0)
				selected = False
			# Leave the payload of an unknown directive uninterpreted.
			else:
				continue
			# Module roots, declarations, and declaration groups support selection.
			if not selectable:
				raise SourceError(pragma.line)
			enabled = selected and enabled
	return enabled


# Validate metadata on an ordinary operand or statement.
def checked_form(node: Node, tag: str | None = None, arity: int | None = None) -> Form:
	value = form(node, tag, arity)
	metadata_enabled(value)
	return value


# Classify a use by its bare provider while leaving every other operand opaque.
def use_provider(node: Form) -> str | None:
	# An absent, quoted, or malformed provider goes through ordinary use diagnostics.
	if node.operands:
		provider = node.operands[0]
		# Keep an arbitrary well-formed foreign provider available to the skip rule.
		if isinstance(provider, Atom) and not provider.quoted and WORD.fullmatch(provider.text):
			return provider.text
	return None


# Flatten active groups in source order before declaring any names.
def selected_declarations(nodes: tuple[Node, ...], *, skip_host: bool = False) -> Iterator[Form]:
	# Exclude declarations before opening imported files or validating bodies.
	for node in nodes:
		declaration = form(node)
		# Bootstrap discards skipped host providers before interpreting their pragmas.
		if skip_host:
			# A bridge and every member belong to later compilation stages.
			if declaration.tag == "bridge":
				continue
			# Wove edges and C-header includes both participate in bootstrap selection.
			if declaration.tag == "use" and use_provider(declaration) not in (None, "wove-file", "wove-lib", "c-header"):
				continue
		# An inactive declaration or group contributes no definitions.
		if not metadata_enabled(declaration, selectable=True):
			continue
		# A group declares its active children in the enclosing module.
		if declaration.tag == "group":
			yield from selected_declarations(declaration.operands, skip_host=skip_host)
		# Keep active declarations and their source locations intact.
		else:
			yield declaration


# Expand only statement groups, preserving ordinary statement metadata and the current scope.
def selected_statements(nodes: tuple[Node, ...]) -> Iterator[Node]:
	# Selection precedes the active child sequence; documentation-only groups contribute nothing.
	for node in nodes:
		# Every other statement still reaches the existing statement reader unchanged.
		if isinstance(node, Form) and node.tag == "group":
			# Inactive children neither resolve values nor emit cleanup or control boundaries.
			if metadata_enabled(node, selectable=True):
				yield from selected_statements(node.operands)
		else:
			yield node


# Add the defining file to any line-only error from local parsing or lowering.
@contextmanager
def source_file(filename: str) -> Iterator[None]:
	# Keep a nested import's diagnostic at its original file.
	try:
		yield
	except SourceError as error:
		# Most syntax and type checks only know the local line.
		if error.filename is None:
			error.filename = filename
		raise


# Collect active local declarations and preserve their emission order.
def read_module(
	source: str, filename: str, record_index: int, function_index: int, value_index: int,
	*, entry: bool = False, imports: dict[str, None] | None = None,
	environment: CompileTimeEnvironment | None = None
) -> Module:
	# Every provider shares the root invocation's snapshot.
	if environment is None:
		environment = CompileTimeEnvironment.capture()
	# Parsing and declaration selection belong to the defining file.
	with source_file(filename):
		module = form(parse(source), "module")
		# An excluded file contributes no declarations or edges to the import graph.
		if not metadata_enabled(module, selectable=True):
			# A build still needs its entry module to be active.
			if entry:
				raise SourceError(module.line)
			return Module(filename, function_index, environment=environment)
		records = {}
		function_declarations = {}
		traits = {}
		templates = {}
		implementations = []
		uses = []
		values = {}
		# Select active declarations before looking at any import's operands or path.
		for node in selected_declarations(module.operands, skip_host=True):
			# Collect imports for the dependency walk.
			if node.tag == "use":
				uses.append(node)
			# Delay explicit generic layouts and bodies until their concrete uses are known.
			elif (node.tag in ("fn", "struct") and node.operands
					and isinstance(node.operands[0], Form) and node.operands[0].tag == "generic"):
				key = ("type" if node.tag == "struct" else "fn", identifier(node.names[0]))
				# Reject a duplicate template before materializing any applications.
				if key in templates:
					raise SourceError(node.line)
				templates[key] = node
			# Imported traits share the type namespace with records.
			elif node.tag == "trait" and node.operands:
				name = identifier(node.operands[0])
				# Keep the contract in its defining module.
				if name in traits or name in records:
					raise SourceError(node.line)
				traits[name] = node
			# Bind local implementations after resolving imports and signatures.
			elif node.tag == "impl":
				implementations.append(node)
			# Collect nominal record names before resolving any field type.
			elif node.tag in ("struct", "enum"):
				# Compiler-used fieldless enums and payload enums preserve nominal identity.
				if node.tag == "enum":
					from tag_enums import read_enum
					name, record = read_enum(node, record_index + len(records))
				else:
					name, record = read_record(node, record_index + len(records))
				# A file has one declaration per record name.
				if name in records or name in traits:
					raise SourceError(node.line)
				records[name] = record
			# Seed module storage only accepts immutable literal declarations.
			elif node.tag == "let":
				name, value = read_module_value(node, value_index + len(values), filename, imports, values, environment)
				# A file has one module binding per value name.
				if name in values:
					raise SourceError(node.line)
				values[name] = value
			# Collect function names now and check their signatures after imports bind.
			else:
				name = value_identifier(form(node, "fn").names[0])
				# A file has one declaration per function name in its function namespace.
				if name in function_declarations:
					raise SourceError(node.line)
				function_declarations[name] = node
		# The root supplies the executable entry point even when a provider defines main.
		if entry and "main" not in function_declarations:
			raise SourceError(module.line)
		return Module(filename, function_index, records, function_declarations, uses, records.copy(),
			values=values, syntax=module, environment=environment,
			traits=traits, trait_bindings=traits.copy(), implementations=implementations, templates=templates)


# Substitute Self and associated types only inside the contract signature.
def specialize(node: Node, types: dict[str, Node]) -> Node:
	# Leave scalar and other concrete type names intact.
	if isinstance(node, Atom):
		# Preserve the borrow prefix when the underlying formal is specialized.
		if not node.quoted and node.text.startswith("&") and node.text[1:] in types:
			return replace(node, text="&" + identifier(types[node.text[1:]]))
		return types.get(node.text, node)
	return replace(node, operands=tuple(specialize(child, types) for child in node.operands))


# Index the seed subset of named associated types and functions.
def trait_members(nodes: tuple[Node, ...]) -> dict[tuple[str, str], Form]:
	members = {}
	# Require a single declaration of each member in its namespace.
	for node in nodes:
		item = checked_form(node)
		# Only named members participate in a seed implementation.
		if item.tag not in ("type", "fn") or not item.operands:
			raise SourceError(item.line)
		key = item.tag, identifier(item.operands[0], RECEIVER_OPERATION if item.tag == "fn" else IDENTIFIER)
		# Avoid replacing an earlier contract or mapping.
		if key in members:
			raise SourceError(item.line)
		members[key] = item
	return members


# Resolve explicit receiver bindings after ordinary and specialized imports are available.
def bind_implementation(module: Module, node: Form) -> None:
	# Both forms require a record and at least one member.
	if len(node.operands) < 2:
		raise SourceError(node.line)
	subject, *items = node.operands
	contract = None
	# A named contract precedes its implementing type.
	if getattr(items[0], "tag", None) not in ("fn", "type"):
		trait = module.trait_bindings.get(identifier(subject))
		if trait is None:
			raise SourceError(node.line)
		subject, *items = items
		contract = trait_members(trait.operands[1:])
	record = module.type_bindings.get(identifier(subject))
	mappings = trait_members(tuple(items))
	# Inherent bindings derive their signature from the first parameter.
	if not isinstance(record, Record) or (contract is not None and contract.keys() != mappings.keys()):
		raise SourceError(node.line)
	types = {"Self": subject}
	# Resolve associated types before checking any operation.
	for key, item in mappings.items():
		# Every mapping has one target.
		_, target = checked_form(item, arity=2).operands
		# Associated types have no default in the seed subset.
		if item.tag == "type":
			if contract is None:
				raise SourceError(item.line)
			checked_form(contract[key], arity=1)
			types[key[1]] = target
	# Match every specialized signature against its ordinary function.
	for key, item in mappings.items():
		# Type mappings were collected above.
		if item.tag != "fn":
			continue
		target = item.operands[1]
		function = module.bindings.get(identifier(target))
		method = record, key[1]
		# Only concrete Wove functions can implement an unambiguous method.
		if method in module.operations or not isinstance(function, Function):
			raise SourceError(item.line)
		actual = tuple(kind for _, kind in function.params)
		# An inherent method must take its receiver as the first argument.
		if contract is None:
			if not actual:
				raise SourceError(item.line)
			receiver = actual[0]
		else:
			_, params, result = checked_form(contract[key], arity=3).operands
			fields, returns = read_signature(specialize(params, types), specialize(result, types), module.type_bindings)
			# Associated functions omit self entirely.
			if returns != function.result or tuple(fields.values()) != actual or ("self" in fields and next(iter(fields)) != "self"):
				raise SourceError(item.line)
			receiver = fields.get("self")
		# A receiver must refer to the implementing record.
		if receiver is not None and receiver not in (record, RecordRef(record), RecordRef(record, True)):
			raise SourceError(item.line)
		module.operations[method] = TraitOperation(target, receiver)


# Resolve record fields and signatures in the defining module's complete type namespace.
def prepare_functions(module: Module, *, entry: bool) -> None:
	# Report errors at the original field or signature in this file.
	with source_file(module.filename):
		# A field can refer to a local or selectively imported Wove record.
		for record in module.records.values():
			# Keep every resolved field in its original layout slot.
			for name, member in record.fields.items():
				# Built-in scalar fields already carry their resolved type.
				if member.kind in SCALAR_TYPES and not (record.shared or record.deferred):
					continue
				# An array field keeps its exact inline or owning representation.
				if isinstance(member.kind, Form):
					# A compiler-used copyable option field keeps presence and its exact canonical payload together.
					if member.kind.tag == "&":
						kind = parameter_type(member.kind, module.type_bindings)
						if not isinstance(kind, RecordRef) or kind.writable:
							raise SourceError(member.line)
					elif member.kind.tag == "optional":
						payload, = checked_form(member.kind, "optional", 1).operands
						kind = read_optional_value(payload, module.type_bindings)
						# Other optional field categories retain their existing refusal.
						if kind is None:
							raise SourceError(member.line)
					# Exact copyable fields use the same inline layout as local fixed values.
					elif len(member.kind.operands) == 2:
						kind = read_fixed_array_type(member.kind, module.type_bindings)
					else:
						element, = checked_form(member.kind, "[]", 1).operands
						kind = BufferType(OWNED, read_owned_element(element, module.type_bindings))
				# Other named fields must refer to declared records.
				else:
					kind = module.type_bindings.get(member.kind)
					# Preserve the destructor selected by the native pointer declaration.
					if isinstance(kind, NativeType) and kind.pointer_drop and len(record.fields) == 1 and record.payload_variants is None:
						kind = NativePointerOwner(kind)
					elif isinstance(kind, NativeType) and kind.storage_drop:
						kind = NativeStorage(kind)
					elif not isinstance(kind, Record):
						raise SourceError(member.line)
				# The opaque descriptor field is always declared as an owning byte array.
				if record.deferred and kind != _OWNED_BYTE_ROW:
					raise SourceError(member.line)
				# Reject a shared declaration without an owning array before emitting any clones.
				if record.shared and not (isinstance(kind, BufferType) and kind.access == OWNED):
					raise SourceError(member.line)
				record.fields[name] = RecordField(kind, member.c_name, member.line)
		# Number only local definitions, in their original declaration order.
		for index, (name, node) in enumerate(module.function_declarations.items(), module.function_index):
			module.functions[name] = read_function(name, node, index, module.type_bindings, entry_module=entry)
		# Bind cleanup in the declaring module after all forward signatures are available.
		for record in module.records.values():
			hook = record.drop_hook
			# Plain records use field cleanup alone.
			if hook is None:
				continue
			# Pair a native join right with exactly one owned frame array.
			if hook.retained:
				right, storage = (record.fields[name].kind for name in hook.retained)
				if (not isinstance(right, Record) or not right.native or not isinstance(storage, BufferType)
					or storage.access != OWNED or not isinstance(storage.element, Record)):
					raise SourceError(hook.line)
			target = module.functions.get(hook.name)
			# A live move-only record lends itself exclusively to its own void cleanup function.
			if (record.shared or not owns(record) or target is None or target.result != VOID
				or tuple(kind for _, kind in target.params) != (RecordRef(record, True),)):
				raise SourceError(hook.line)
			hook.target = target
	module.bindings.update(module.functions)
	module.value_bindings.update((name, declaration.binding) for name, declaration in module.values.items())


# Read the repository profile's whole-line comments and trailing commas only for bootstrap.
def bootstrap_paths() -> dict[str, Path]:
	config = (Path(__file__).resolve().parents[1] / "wovec.jsonc").resolve()
	lines = config.read_text(encoding="utf-8").splitlines()
	data = "\n".join(line for line in lines if not line.lstrip().startswith("//"))
	# Only a comma at a line boundary can be removed without touching quoted text.
	try:
		profile = json.loads(re.sub(r",(?=[ \t]*\n\s*[}\]])", "", data))
	except json.JSONDecodeError as error:
		raise OSError(f"{config}: {error}") from None
	return {name: config.parent / root for name, root in profile.get("paths", {}).items()}


# Decode a local Wove provider and its explicit selection list.
def read_use(node: Form, paths: dict[str, Path]) -> tuple[str, Form]:
	provider, source, only = form(node, "use", 3).operands
	# Stage 1 only opens Wove source files.
	if identifier(provider, WORD) not in ("wove-file", "wove-lib"):
		raise SourceError(provider.line)
	# The path is a quoted string, including when it contains escaped characters.
	if not isinstance(source, Atom) or not source.quoted:
		raise SourceError(source.line)
	requested = source.text
	# Expand only configured library imports, leaving ordinary file names literal.
	if provider.text == "wove-lib":
		alias, _, module = requested.partition(":")
		# The seed needs a known root and a nonempty relative module path.
		if alias not in paths or not module or Path(module).is_absolute():
			raise SourceError(source.line)
		requested = str(paths[alias] / module)
	return requested, checked_form(only, "only")


# Derive the deduplication key and emitted operand from an active C-header use.
def read_header_include(node: Form, directory: Path) -> tuple[str, str]:
	# A C-header provider needs at least its header operand.
	if len(node.operands) < 2:
		raise SourceError(node.line)
	operand = node.operands[1]
	# The outer Wove quotes protect the C search delimiters and path.
	if not isinstance(operand, Atom) or not operand.quoted:
		raise SourceError(operand.line)
	spelling = operand.text
	opener = spelling[:1]
	# Validate the complete literal before emitting an include directive.
	if opener in ('<', '"'):
		closer = ">" if opener == "<" else '"'
		# Only a matched delimiter pair can enclose a nonempty path.
		if not spelling.endswith(closer):
			raise SourceError(operand.line)
		spelling = spelling[1:-1]
	# Match the native include operand's path alphabet.
	if not HEADER_PATH.fullmatch(spelling):
		raise SourceError(operand.line)
	# Angle brackets keep system search with the original checked path.
	if opener == "<":
		include = f"<{spelling}>"
		return include, include

	candidate = directory / spelling
	key = str(candidate)
	anchored = spelling.startswith(("./", "../", "/"))
	# Local files use their resolved containing directory for comparison.
	try:
		# Keep the header basename so file aliases can retain their include context.
		if candidate.is_file():
			anchored = True
			key = os.path.join(os.path.realpath(candidate.parent, strict=True), candidate.name)
	# If the path cannot be inspected, keep the original lookup for Clang.
	except OSError:
		pass
	# Anchor local paths without collapsing parent traversal across symlinks.
	if anchored:
		spelling = str(candidate)
	else:
		key = spelling
	# The containing directory can contain spaces but must fit a C header-name token.
	if any(byte in spelling for byte in '"\r\n\0'):
		raise SourceError(operand.line)
	return f'"{key}"', f'"{spelling}"'


# Read the explicit type selections that a C bridge imports into its own namespace.
def native_type_selections(use: Form) -> Iterator[tuple[Atom, Atom]]:
	# Other provider and selector forms stay outside this fixed seed slice.
	if use.tag != "use" or use_provider(use) != "c-header" or len(use.operands) != 3:
		return
	only = use.operands[2]
	# Only the explicit selection list contributes imported type names.
	if not isinstance(only, Form) or only.tag != "only":
		return
	# Each selected type retains its provider spelling independently of a local alias.
	for item in only.operands:
		# Other namespaces remain opaque when collecting native type aliases.
		if not isinstance(item, Form) or item.tag != "type" or len(item.operands) != 1:
			continue
		selection, = item.operands
		# Bare selections keep their spelling; aliases retain both original and local names.
		if isinstance(selection, Atom):
			yield selection, selection
		elif isinstance(selection, Form) and selection.tag == "as" and len(selection.operands) == 2:
			original, local = selection.operands
			yield original, local


# Index supported native declarations by the same header key used to emit the include.
def native_declaration_index(modules: Iterator[tuple[str, Form]]):
	index = {}
	namespaces = {"type": "type", "struct": "type", "fn": "fn",
		"const": "value", "let": "value", "let-mut": "value"}
	# Sources can extend the same header while retaining its original C spelling.
	for filename, module in modules:
		# Only declared bridge members can supply names to a native use.
		for bridge in c_bridges(module):
			# A bridge with an invalid header cannot match an active include.
			try:
				key, _ = read_header_include(bridge.node, Path(filename).resolve().parent)
			except SourceError:
				continue
			scope = (*bridge.enclosing, bridge.node)
			# Keep selection deferred until the seed actually needs this name.
			for declaration in declarations(bridge.node.operands[2:], scope):
				node = declaration.node
				# Selected types resolve through their defining header rather than losing their layout.
				for _, local in native_type_selections(node):
					identity = (key, "type-import", identifier(local))
					index.setdefault(identity, []).append((filename, declaration))
				namespace = namespaces.get(node.tag)
				# Other C members cannot provide seed bindings in this subset.
				if namespace is not None and node.names:
					identity = (key, namespace, node.names[0].text)
					index.setdefault(identity, []).append((filename, declaration))
	return index


# Resolve a void-erased Wove record loan without losing its actual type.
def erased_record(node, records, access):
	ref = form(node, access, 1)
	pragmas = list(native_pragmas(ref))
	# Erasure is explicit at each end of the callback.
	if len(pragmas) != 1:
		raise SourceError(node.line)
	form(pragmas[0], "c-ext-void-ptr", 0)
	kind = parameter_type(replace(ref, metadata=()), records)
	# This adapter cannot borrow a scalar or a native handle.
	if not isinstance(kind, RecordRef):
		raise SourceError(node.line)
	return kind


class NativeDeclarations:
	# Share selected type identities across every use of the same bridge.
	def __init__(self, index, headers):
		self.index = index
		self.headers = headers
		self.types = {}

	# Resolve a selected declaration under its own active module, group, and target cfg.
	def select(self, key: str, namespace: str, name: str) -> tuple[str, Form] | None:
		# A project declaration encountered after supplied providers can extend the view.
		for filename, declaration in reversed(self.index.get((key, namespace, name), ())):
			# Selection errors belong to the provider's source.
			with source_file(filename):
				node = declaration.node
				# Excluded definitions contribute no seed binding.
				if all(metadata_enabled(part, selectable=True) for part in (*declaration.enclosing, node)):
					return filename, node
		return None

	# Lower a selected type through its C declaration and the active target cfg.
	def resolve_type(self, key: str, name: str) -> NamedType | None:
		identity = key, name
		# A native record can refer to a type already created while resolving its fields.
		if identity in self.types:
			return self.types[identity]
		selected = self.select(key, "type", name)
		# Save misses too, since several functions can use a typedef from one header.
		if selected is None:
			self.types[identity] = None
			return None
		filename, node = selected
		# Type and record fields are checked in the defining provider.
		with source_file(filename):
			# Forward a private selection without creating a second native type or record layout.
			if node.tag == "type" and len(node.operands) == 1 and isinstance(node.operands[0], Atom):
				target = identifier(node.operands[0])
				# Reserve the unresolved identity so a cycle fails at its referring declaration.
				self.types[identity] = None
				kind = self.local_type(key, target)
				# A forward must end at an active native declaration.
				if kind is None:
					raise SourceError(node.line)
				self.types[identity] = kind
				return kind
			spelling, fields = read_native_type(node)
			# A typedef takes its representation and pointer-owner marker from the bridge.
			if fields is None:
				owner = next((pragma for pragma in native_pragmas(node) if pragma.tag == "c-ext-owned"), None)
				storage_drop = None
				storage_mode = StorageMode.ADDRESS
				pointer_drop = None
				# The simple owner forms name the native destructor, with an explicit marker for storage.
				if owner is not None and len(owner.operands) in (1, 2):
					release, *representation = owner.operands
					drop = identifier(form(release, "drop", 1).operands[0])
					# An implicit representation denotes a native pointer owner.
					if not representation:
						pointer_drop = drop
					elif (isinstance(representation[0], Atom) and not representation[0].quoted
						and representation[0].text in {mode.value for mode in StorageMode}):
						storage_mode = StorageMode(representation[0].text)
						storage_drop = drop
				# The authored pointer marker selects null predicates without interpreting C spelling.
				scoped_pointer = any(pragma.tag == "c-ext-scoped" and any(
					isinstance(part, Atom) and part.text == "pointer" for part in pragma.operands)
					for pragma in native_pragmas(node))
				kind = NativeType(spelling, owner is not None, storage_drop=storage_drop, storage_mode=storage_mode,
					pointer_drop=pointer_drop, scoped_pointer=scoped_pointer)
				self.types[identity] = kind
				return kind
			record = self.types[identity] = Record(spelling, {}, native=True)
			# Only scalar or native named fields are in the seed's record subset.
			for field, operand in fields.items():
				# Keep other field shapes opaque until the seed needs to lower them.
				if not isinstance(operand, Atom) or operand.quoted:
					continue
				field_type = operand.text
				kind = field_type if field_type in SCALAR_TYPES else self.local_type(key, field_type)
				# An unsupported member has no seed field access.
				if kind is not None:
					record.fields[field] = RecordField(kind, field)
			return record

	# Resolve private bridge selections without exporting their local aliases from the consuming header.
	def local_type(self, key: str, name: str) -> NamedType | None:
		selected = self.select(key, "type-import", name)
		# A local declaration retains the existing directly exported identity.
		if selected is None:
			return self.resolve_type(key, name)
		filename, node = selected
		# Interpret the selection relative to the source file that declares the consuming bridge.
		with source_file(filename):
			provider, include = read_header_include(node, Path(filename).resolve().parent)
			self.headers.setdefault(provider, include)
			# Only this bridge's matching selection supplies the defining header and original name.
			for original, local in native_type_selections(node):
				# Reuse the directly exported object instead of manufacturing an alias record.
				if identifier(local) == name:
					return self.resolve_type(provider, identifier(original))
		return None

	# Distinguish direct borrowed handles from addresses of caller-owned places.
	def reference(self, key: str, node: Form) -> NativeRef | NativePlaceRef:
		operand, = checked_form(node, arity=1).operands
		name = identifier(operand)
		writable = node.tag == "mut"
		# Built-in scalar references use an ordinary typed pointer.
		if name in SCALAR_TYPES:
			return NativePlaceRef(name, writable)
		kind = self.local_type(key, name)
		# Caller-owned storage lends the address of its backing C object.
		if isinstance(kind, NativeType) and kind.storage_drop is not None:
			return NativePlaceRef(NativeStorage(kind), writable)
		# A borrowed pointer handle already carries the pointer ABI in its declared type.
		if isinstance(kind, NativeType) and (kind.pointer_drop is not None):
			return NativeRef(kind, writable)
		# Native layouts and integer typedefs lend the address of the actual object.
		if isinstance(kind, (Record, NativeType)):
			return NativePlaceRef(kind, writable)
		raise SourceError(operand.line)

	# Resolve copyable scalar operands using their exact native typedef identity.
	def scalar(self, key: str, node: Node) -> str | NativeType:
		name = identifier(node)
		# Built-in scalars keep the ordinary seed representation.
		if name in SCALAR_TYPES:
			return name
		kind = self.local_type(key, name)
		# Owning and pointer values require a separate bridge contract.
		if isinstance(kind, NativeType) and not kind.owned:
			return kind
		raise SourceError(node.line)

	# A bare native pointer owner is transferred into or out of a C call.
	def call_value_type(self, key: str, node: Node) -> Type:
		name = identifier(node)
		# Built-in scalar operands do not resolve through the foreign provider index.
		if name in SCALAR_TYPES:
			return name
		kind = self.local_type(key, name)
		# A declared opaque native record passes its existing native value directly.
		if isinstance(kind, Record) and kind.native and not kind.fields:
			return kind
		# Ordinary scalar forms continue through the same exact type resolver.
		if isinstance(kind, NativeType) and kind.pointer_drop is not None:
			return NativePointerOwner(kind)
		return self.scalar(key, node)

	# Resolve the C signature and adapt only the contracts admitted by the seed.
	def function(self, key: str, node: Form, records=None) -> NativeFunction:
		symbol, operands, constants, result_node = read_native_function(node)
		effect = None
		# A condition wait may also declare the native result that releases a held lock.
		for directive in native_pragmas(node):
			if directive.tag in {item.value for item in NativeEffect} and effect is not NativeEffect.WAIT:
				effect = NativeEffect(directive.tag)
		# Bootstrap uses only the explicit null branch of a destination-selected acquisition.
		allocation = None
		for directive in native_pragmas(node):
			# Identify the destination before reading its array and nullable contracts.
			if directive.tag == "c-ext-allocated-when-null":
				destination, owner = form(directive, arity=2).operands
				kind = self.local_type(key, identifier(owner))
				if allocation is not None or not isinstance(kind, NativeType) or kind.pointer_drop is None:
					raise SourceError(directive.line)
				allocation = identifier(destination), kind.pointer_drop
		parameters = {}
		# Keep named formal order and distinguish borrowed handles from byte descriptors.
		for name, operand in operands.items():
			operand = type_prefix_form(operand)
			# Typed indexed dispatch borrows the shared context and a single exclusive lane.
			if records is not None and isinstance(operand, Form) and operand.tag == "fn-type":
				params, result = checked_form(operand, arity=2).operands
				context, lane = checked_form(params, "params", 2).operands
				# The dispatcher has no result slot.
				if identifier(checked_form(result, "returns", 1).operands[0]) != VOID:
					raise SourceError(result.line)
				parameters[name] = NativeCallback((erased_record(context, records, "&"), erased_record(lane, records, "mut")), VOID)
				continue
			# Direct scalar callbacks use the original ABI.
			if isinstance(operand, Form) and operand.tag == "fn-type":
				params, result = checked_form(operand, arity=2).operands
				types = tuple(identifier(t) for t in checked_form(params, "params").operands)
				output = identifier(checked_form(result, "returns", 1).operands[0])
				# A destructor receives the provider's original opaque pointer.
				if len(types) == 1 and (output == VOID or (output == types[0] and output not in SCALAR_TYPES)):
					pointer = self.local_type(key, types[0])
					if not isinstance(pointer, NativeType) or not pointer.scoped_pointer:
						raise SourceError(operand.line)
					types = (pointer,)
					# A thread root also returns the provider's opaque pointer.
					if output != VOID:
						output = pointer
				elif types != (I32,) or output != I32:
					raise SourceError(operand.line)
				parameters[name] = NativeCallback(types, output)
				continue
			# No descriptor or element conversion is evaluated for the absent destination.
			if allocation is not None and name == allocation[0]:
				parameters[name] = _MUT_BYTE_VIEW
				continue
			view = array_view_operand(operand)
			# A named native borrow retains its handle or caller-place representation.
			if isinstance(operand, Form) and operand.tag in ("&", "mut") and view is None:
				# Context erasure differs from a native pool handle.
				if records is not None and operand.metadata:
					kind = erased_record(operand, records, "&")
				else:
					kind = self.reference(key, operand)
			# Byte descriptors need a checked extent or C-string adaptation.
			elif view is not None:
				access, element = view
				# A specialized indexed callback retains the nominal lane element.
				if records is not None and access == MUT:
					kind = parameter_type(operand, records)
				elif access == SHARED and isinstance(element, Form):
					if read_owned_element(element, {}) != _OWNED_BYTE_ROW:
						raise SourceError(element.line)
					kind = _C_STRING_ROWS
				else:
					element_kind = identifier(element)
					# Native byte views keep their original element types.
					if element_kind not in (U8, I32):
						raise SourceError(element.line)
					kind = BufferType(access, element_kind)
			else:
				kind = self.call_value_type(key, operand)
			parameters[name] = kind
		positions = {name: index for index, name in enumerate(parameters)}
		# A hidden constant carries an integer rather than a loan or aggregate.
		if any(parameters[name] not in SCALAR_LIMITS and not isinstance(parameters[name], NativeType)
			for name in constants):
			raise SourceError(node.line)
		extents = {}
		nonnull = set()
		arrays = {}
		strings = set()
		string_views = set()
		vectors = set()
		null_only = set()
		static_strings = {identifier(form(item, arity=1).operands[0]) for item in native_pragmas(node)
			if item.tag in ("c-ext-static-cstr", "c-ext-static-mut-cstr")}
		nullable = set()
		initializers = set()
		snapshot = None
		text_field = None
		immediate = False
		macro = False
		variadic_start = None
		selected_tail = None
		indexed = {}
		callbacks = {name for name, kind in parameters.items() if isinstance(kind, NativeCallback)}
		# Recover adaptation contracts using the names in the original signature.
		for pragma in native_pragmas(node):
			# Selection was applied before the declaration was resolved.
			if pragma.tag == "cfg":
				continue
			# Keep the indexed source tied to the exact shared object and lane layout.
			if pragma.tag == "c-ext-callback-source" and records is not None:
				run, shared, items = form(pragma, arity=3).operands
				callback = parameters.get(identifier(run))
				context = parameters.get(identifier(form(shared, "object", 1).operands[0]))
				array = identifier(form(items, "indexed", 1).operands[0])
				view = parameters.get(array)
				# A single indexed source describes exactly one operation on an exclusive record.
				if (indexed or not isinstance(view, BufferType) or view.access != MUT or not isinstance(view.element, Record)
					or not isinstance(context, RecordRef)
					or callback != NativeCallback((context, RecordRef(view.element, True)), VOID)):
					raise SourceError(pragma.line)
				indexed[identifier(run)] = array
				continue
			# Stage 2 proves the transitive effects. The seed retains the exact callback signature.
			if pragma.tag == "c-ext-callback-thread":
				target = identifier(form(pragma, arity=1).operands[0])
				if target not in callbacks:
					raise SourceError(pragma.line)
				callbacks.remove(target)
				continue
			# Effect metadata governs the checked region, leaving native arguments intact.
			if pragma.tag in {item.value for item in NativeEffect} or pragma.tag == "c-ext-held":
				continue
			# These declarations do not change the seed call ABI. The seed has no retained configuration calls.
			if pragma.tag in ("c-ext-optional", "c-ext-prototype", "c-ext-fresh", "c-ext-thread-safe"):
				form(pragma, arity=0)
				continue
			# Model only the original-byte descriptor contract consumed by compiler source.
			if pragma.tag == "c-ext-nonnull":
				names = tuple(map(identifier, pragma.operands))
				# Fixed-input bridge names must identify the seed's existing byte views.
				if not names or any(parameters.get(name) not in (_BYTE_VIEW, _MUT_BYTE_VIEW) for name in names):
					raise SourceError(pragma.line)
				nonnull.update(names)
				continue
			# A macro uses its declared scalar inputs but contributes no addressable prototype.
			if pragma.tag == "c-ext-macro":
				form(pragma, arity=0)
				macro = True
				continue
			# Retain the bridge keys for direct commands. Only bootstrap integer arms are lowered.
			if pragma.tag == "c-ext-selects":
				if selected_tail is not None or len(pragma.operands) < 3:
					raise SourceError(pragma.line)
				command, tail, *arms = pragma.operands
				position = positions.get(identifier(command))
				# Only an open variadic destination can supply command-dependent arguments.
				if position is None or not isinstance(tail, Atom) or tail.quoted or tail.text != "...":
					raise SourceError(pragma.line)
				choices = {}
				# Retain even unsupported arms so duplicate declarations cannot pick a different ABI.
				for arm in arms:
					if not isinstance(arm, Form) or (key, arm.tag) in choices:
						raise SourceError(arm.line)
					choices[key, arm.tag] = arm.operands
				selected_tail = position, choices
				continue
			# An open tail follows all declared fixed parameters; named tails retain their fixed Wove arity.
			if pragma.tag == "c-ext-variadic":
				if not pragma.operands:
					raise SourceError(pragma.line)
				first, *guards = pragma.operands
				# The seed always requires the complete typed tail, irrespective of optionality.
				if guards and (len(guards) != 1 or not isinstance(guards[0], Form) or guards[0].tag != "required-if"):
					raise SourceError(pragma.line)
				open_tail = isinstance(first, Atom) and not first.quoted and first.text == "..."
				position = len(parameters) if open_tail else positions.get(identifier(first))
				# C requires a fixed prefix, and this slice admits scalar tail operands.
				if variadic_start is not None or not position or any(
					kind not in SCALAR_TYPES and not isinstance(kind, NativeType)
					for kind in tuple(parameters.values())[position:]
				):
					raise SourceError(pragma.line)
				variadic_start = position
				continue
			# A retained literal uses the direct immutable byte representation.
			if pragma.tag == "c-ext-thread-root":
				form(pragma, arity=0)
				continue
			# The retained payload may instead be a typed frame for a checked entry.
			if pragma.tag in ("c-ext-static-cstr", "c-ext-static-mut-cstr"):
				if any(parameters.get(name) != _BYTE_VIEW for name in static_strings):
					raise SourceError(pragma.line)
				continue
			# A nullable native reference accepts either its ordinary loan or literal null.
			if pragma.tag == "c-ext-allocated-when-null":
				continue
			# The seed rejects every supplied destination at the actual argument.
			if pragma.tag == "c-ext-nullable":
				names = tuple(map(identifier, pragma.operands))
				if allocation is not None and names == (allocation[0],):
					null_only.add(allocation[0])
					continue
				# A missing literal, callback or native reference has a null representation.
				if not names or any(name not in static_strings and not isinstance(parameters.get(name), (NativeRef, NativePlaceRef, NativeCallback)) for name in names):
					raise SourceError(pragma.line)
				nullable.update(names)
				continue
			# An initializer can borrow inactive storage and make it active on success.
			if pragma.tag == "c-ext-init":
				# The seed activates storage only for a zero-success initializer.
				if len(pragma.operands) == 2:
					operand, statuses = pragma.operands
					status, = form(statuses, "statuses", 1).operands
					if not isinstance(status, Atom) or status.quoted or status.text != "0":
						raise SourceError(pragma.line)
				else:
					operand, = form(pragma, arity=1).operands
				name = identifier(operand)
				kind = parameters.get(name)
				# Initialization requires a writable storage loan.
				if not isinstance(kind, NativePlaceRef) or not kind.writable or not isinstance(kind.kind, NativeStorage):
					raise SourceError(pragma.line)
				initializers.add(name)
				continue
			# Resolve string and null contracts before lowering any arguments.
			if pragma.tag in ("c-ext-cstr", "c-ext-null"):
				names = tuple(map(identifier, pragma.operands))
				# Both contracts describe byte parameters in this subset.
				if not names or any(parameters.get(name) not in (_BYTE_VIEW, _MUT_BYTE_VIEW) for name in names):
					raise SourceError(pragma.line)
				(strings if pragma.tag == "c-ext-cstr" else null_only).update(names)
				continue
			# The seed reuses the existing descriptor for original terminated byte storage.
			if pragma.tag == "c-ext-cstr-view":
				string_views.update(map(identifier, pragma.operands))
				continue
			# Vector operands detach call-scoped C strings from a shared row view.
			if pragma.tag == "c-ext-cstrs":
				names = tuple(map(identifier, pragma.operands))
				# The original array owns one byte buffer for each row.
				if not names or any(parameters.get(name) != _C_STRING_ROWS for name in names):
					raise SourceError(pragma.line)
				vectors.update(names)
				continue
			# The seed consumes ambient text only through an immediate copy.
			if pragma.tag == "c-ext-immediate-result":
				form(pragma, arity=0)
				immediate = True
				continue
			# A native pointer alone grants no permission to scan for a terminator.
			if pragma.tag == "c-ext-cstr-result":
				form(pragma, arity=0)
				if text_field is not None:
					raise SourceError(pragma.line)
				text_field = NativeStringResult()
				continue
			# Retain the native field and extent names without copying an ordinary result.
			if pragma.tag == "c-ext-cstr-field":
				member, bound = map(identifier, form(pragma, arity=2).operands)
				if text_field is not None or member == bound:
					raise SourceError(pragma.line)
				text_field = NativeStringResult(field=member, extent=bound)
				continue
			# A text snapshot returns a nullable byte owner, optionally releasing the native text.
			if pragma.tag == "c-ext-snapshot":
				# One C result carries one snapshot contract.
				if snapshot is not None or not pragma.operands:
					raise SourceError(pragma.line)
				kind, *options = pragma.operands
				# Other snapshot shapes have their own native result layouts.
				if identifier(kind) != "cstr":
					raise SourceError(pragma.line)
				fields = {}
				# Preserve the exact native field or release identifiers for the C checks.
				for option in options:
					field = form(option, arity=1)
					# Unrecognized or repeated options have no seed representation.
					if field.tag not in ("drop", "field", "extent") or field.tag in fields:
						raise SourceError(field.line)
					fields[field.tag] = identifier(field.operands[0])
				# A record snapshot borrows its fields, and an extent must describe one of those fields.
				if ("field" in fields and "drop" in fields) or ("extent" in fields and "field" not in fields):
					raise SourceError(pragma.line)
				snapshot = NativeStringResult(fields.get("drop"), fields.get("field"), fields.get("extent"))
				continue
			# Element extents use a captured integer or a checked literal count.
			if pragma.tag == "c-ext-array":
				buffer, count = form(pragma, arity=2).operands
				name = identifier(buffer)
				# This branch cannot access a destination and has no capacity to check.
				if allocation is not None and name == allocation[0]:
					continue
				# A typed array contract needs a unique non-vector view.
				view = parameters.get(name)
				if not isinstance(view, BufferType) or view == _C_STRING_ROWS or name in arrays:
					raise SourceError(pragma.line)
				# A small decimal literal can be emitted directly as an element count.
				if isinstance(count, Atom) and not count.quoted and re.fullmatch(r"[0-9]{1,10}", count.text):
					width = int(count.text)
					if width > SCALAR_LIMITS[U32][1]:
						raise SourceError(count.line)
					length = str(width)
				else:
					count_name = identifier(count)
					count_kind = parameters.get(count_name)
					if count_kind not in SCALAR_LIMITS and not isinstance(count_kind, NativeType):
						raise SourceError(count.line)
					length = positions[count_name]
				arrays[name] = (positions[name], length)
				continue
			# Byte extents use either one count or a size and count product.
			if pragma.tag != "c-ext-bytes" or len(pragma.operands) not in (2, 3):
				raise SourceError(pragma.line)
			buffer, *factors, count = map(identifier, pragma.operands)
			# The guarded view and all factors retain their exact captured types.
			if parameters.get(buffer) not in (_BYTE_VIEW, _MUT_BYTE_VIEW) or buffer in extents or any(
				parameters.get(name) not in SCALAR_LIMITS and not isinstance(parameters.get(name), NativeType)
				for name in (*factors, count)
			):
				raise SourceError(pragma.line)
			size = positions[factors[0]] if factors else None
			extents[buffer] = (positions[buffer], size, positions[count])
		# A view has exactly one supported representation. A null-only formal passes no backing bytes.
		absent = set()
		# The allocation branch requires a declared nullable destination and an explicit text copy.
		if allocation is not None:
			name, release = allocation
			if name not in parameters or name not in null_only or text_field != NativeStringResult():
				raise SourceError(node.line)
			absent.add(name)
			text_field = NativeStringResult(release=release)
		absent.update(null_only - strings)
		adapted = [*static_strings, *strings, *string_views, *extents, *arrays, *vectors, *absent]
		if len(adapted) != len(set(adapted)) or any(
			isinstance(kind, BufferType) and name not in adapted for name, kind in parameters.items()
		):
			raise SourceError(node.line)
		# A non-null fact composes with the consumed byte extent instead of creating an adapter.
		if not nonnull.issubset(extents):
			raise SourceError(node.line)
		# Hidden constants supply the fixed native call prefix, before any named variadic operand.
		if variadic_start is not None and any(positions[name] >= variadic_start for name in constants):
			raise SourceError(node.line)
		# Only the declared root with an adjacent mutable payload can adapt a Wove frame.
		for name, callback in parameters.items():
			if isinstance(callback, NativeCallback) and isinstance(callback.result, NativeType):
				payloads = [identifier(form(item, arity=1).operands[0]) for item in native_pragmas(node)
					if item.tag == "c-ext-static-mut-cstr"]
				if (not any(item.tag == "c-ext-thread-root" for item in native_pragmas(node))
					or len(payloads) != 1 or positions[payloads[0]] != positions[name] + 1):
					raise SourceError(node.line)
		# Reject a function slot without a matching, explicit concurrent lifetime.
		if callbacks:
			raise SourceError(node.line)
		# Every generic indexed array must have exactly the declared checked extent.
		if records is not None and (len(indexed) != 1 or set(indexed.values()) != set(arrays)
				or len([v for v in parameters.values() if isinstance(v, NativeCallback)]) != 1):
			raise SourceError(node.line)
		# Macros in this subset operate on scalar captures without per-call adapters.
		if macro and (snapshot or variadic_start is not None or any(isinstance(kind, (NativeCallback, BufferType, NativeRef, NativePlaceRef, NativePointerOwner))
			for kind in parameters.values())):
			raise SourceError(node.line)
		# Resolve the borrowed native record separately from an implicit string snapshot.
		if allocation is not None:
			result = self.call_value_type(key, result_node)
			# Only the fixed direct call can carry this acquisition into an explicit copy.
			if immediate or snapshot or macro or variadic_start is not None or not isinstance(result, NativeType) or not result.scoped_pointer:
				raise SourceError(node.line)
		elif immediate:
			result = self.call_value_type(key, result_node)
			# Reject a bare ambient pointer or a borrowed record carrying contradictory lifetime markers.
			if text_field != NativeStringResult() or snapshot or macro or variadic_start is not None or not isinstance(result, NativeType) or not result.scoped_pointer:
				raise SourceError(node.line)
		elif text_field is not None:
			payload, = checked_form(result_node, "optional", 1).operands
			result = self.reference(key, checked_form(type_prefix_form(payload), "&", 1))
			# Only the shared native record pointer used by direct bounded copies is needed here.
			if snapshot or macro or variadic_start is not None or not isinstance(result, NativePlaceRef) or not isinstance(result.kind, Record):
				raise SourceError(node.line)
		elif snapshot is not None:
			payload, = checked_form(result_node, "optional", 1).operands
			result = read_optional_owner(payload, {})
			# Only byte payloads can own the copied text.
			if result.payload != _OWNED_BYTE_ROW:
				raise SourceError(payload.line)
		else:
			result = VOID if identifier(result_node) == VOID else self.call_value_type(key, result_node)
		# Macro evaluation cannot synthesize a native owner from an unchecked result.
		if macro and isinstance(result, NativePointerOwner):
			raise SourceError(node.line)
		# An initializer's status is the exact i32 result used to activate storage.
		if initializers and (result != I32 or initializers & nullable):
			raise SourceError(node.line)
		return NativeFunction(
			c_name=symbol, params=tuple(parameters.items()), result=result, effect=effect,
			byte_extents=tuple(extents.values()),
			nonnull_bytes=tuple(positions[name] for name in parameters if name in nonnull),
			c_strings=tuple(positions[name] for name in parameters if name in strings),
			c_string_views=tuple(positions[name] for name in parameters if name in string_views),
			static_strings=frozenset(positions[name] for name in static_strings),
			null_only=frozenset(positions[name] for name in null_only),
			nullable=frozenset(positions[name] for name in nullable),
			initializers=frozenset(positions[name] for name in initializers),
			snapshot=snapshot, text_field=text_field, macro=macro, variadic_start=variadic_start, selected_tail=selected_tail,
			constants={positions[name]: symbol for name, symbol in constants.items()},
			array_extents=tuple(arrays.values()),
			vectors=tuple(positions[name] for name in parameters if name in vectors),
		)


	# Bind scalar C values and borrowed handles to the actual header expression.
	def value(self, key: str, node: Form) -> Binding:
		operand, = form(node, arity=1).operands
		operand = type_prefix_form(operand)
		adaptations = tuple(pragma for pragma in native_pragmas(node) if pragma.tag not in ("cfg", "c-ext-optional"))
		# The native lvalue itself selects thread-local storage. Preserve its ordinary scalar ABI.
		if len(adaptations) == 1 and adaptations[0].tag == "c-ext-thread-local":
			form(adaptations[0], arity=0)
			if node.tag != "let-mut" or identifier(operand) not in SCALAR_TYPES:
				raise SourceError(node.line)
			adaptations = ()
		# Vector globals are immutable expressions that produce fresh byte-row owners.
		if adaptations:
			if len(adaptations) != 1 or node.tag != "let":
				raise SourceError(node.line)
			mode, = form(adaptations[0], "c-ext-snapshot", 1).operands
			element, = checked_form(operand, "[]", 1).operands
			# A borrowed table is not writable through its snapshot binding.
			if identifier(mode) != "cstrs" or read_owned_element(element, {}) != _OWNED_BYTE_ROW:
				raise SourceError(node.line)
			return Binding(Value(_OWNED_STRING_ROWS, identifier(node.names[0])), native=True, snapshot_vector=True)
		writable = node.tag == "let-mut"
		# An immutable handle can be copied without taking ownership of its pointee.
		if isinstance(operand, Form) and operand.tag == "&":
			kind = self.reference(key, operand)
			# Caller-owned reference globals and writable handle slots have separate contracts.
			if node.tag != "let" or not isinstance(kind, NativeRef):
				raise SourceError(node.line)
		else:
			kind = self.scalar(key, operand)
		name = identifier(node.names[0])
		return Binding(Value(kind, name), writable=writable, native=True,
			native_constant=(key, name) if node.tag == "const" else None)

	# Bind explicit selections without opening declarations outside the seed's current subset.
	def bind(self, module: Module, use: Form, key: str) -> None:
		# Includes with absent or opaque selectors still pass through to C.
		if len(use.operands) != 3:
			return
		only = use.operands[2]
		# Other selectors stay opaque until the seed lowers their corresponding features.
		if not isinstance(only, Form) or only.tag != "only":
			return
		# Reuse the ordinary namespace and alias spelling.
		for item in only.operands:
			namespace = "fn"
			# Explicit type and value selectors wrap a name or rename.
			if isinstance(item, Form) and item.tag in ("type", "value") and len(item.operands) == 1:
				namespace = item.tag
				item, = item.operands
			original = local = item
			# Renames only affect the importing module's spelling.
			if isinstance(item, Form) and item.tag == "as" and len(item.operands) == 2:
				original, local = item.operands
			# Leave unsupported selectors opaque.
			if not isinstance(original, Atom) or not isinstance(local, Atom):
				continue
			# Explicit type selections already participate in normal Wove signatures.
			if namespace == "type":
				target = self.resolve_type(key, identifier(original))
				bindings, reserved = module.type_bindings, C_TYPE
			else:
				# An opaque include selector does not contribute a function or value binding.
				if original.quoted or not IDENTIFIER.fullmatch(original.text):
					continue
				selected = self.select(key, namespace, original.text)
				# Like Wove imports, a bare selector prefers a function before falling back to a value.
				if selected is None and namespace == "fn":
					namespace = "value"
					selected = self.select(key, namespace, original.text)
				# A bare selection may belong to the header's opaque declaration set.
				if selected is None:
					continue
				_, node = selected
				# Keep other C declaration forms opaque until the seed supports their ABI.
				try:
					target = self.function(key, node) if namespace == "fn" else self.value(key, node)
				except SourceError:
					continue
				bindings, reserved = (module.bindings, module.function_declarations) if namespace == "fn" else (
					module.value_bindings, module.values)
			# An include's unused declarations need not be modeled by the seed.
			if target is not None:
				name = identifier(local) if namespace == "type" else value_identifier(local)
				# Keep the selected native and Wove names in the same local namespace.
				if name in reserved or name in bindings:
					raise SourceError(local.line)
				bindings[name] = target


# Share explicit selection and alias syntax between discovery and binding.
def selections(only: Form):
	# Each item selects a definition in its provider, including an immutable value.
	for item in only.operands:
		namespace = item.tag if isinstance(item, Form) and item.tag in ("type", "value") else None
		# Qualified selectors share the same bare-name and alias syntax.
		if namespace is not None:
			item, = checked_form(item, namespace, 1).operands
		# A bare name uses the provider spelling locally.
		if isinstance(item, Atom):
			original = local = item
		# A renamed import carries both the defining and local names.
		else:
			original, local = checked_form(item, "as", 2).operands
		yield namespace, original, local


# Bind provider declarations directly so aliases retain the defining identity.
def bind_use(only: Form, provider: Module, importer: Module) -> None:
	# Resolve concrete definitions after the template walk has registered its instances.
	for namespace, original, local in selections(only):
		spelling = identifier(original)
		# Explicit applications have already been bound in the template pass.
		if (namespace or "fn", spelling) in provider.templates:
			continue
		# A trait selector imports the contract without importing implementation methods.
		if namespace == "type" and spelling in provider.traits:
			target = provider.traits[spelling]
			bindings = importer.trait_bindings
			reserved = importer.type_bindings
		# An explicit type selector always uses the provider's own type definitions.
		elif namespace == "type":
			target = provider.records.get(spelling)
			bindings = importer.type_bindings
			reserved = C_TYPE
		# An unqualified selection preserves function precedence at the provider.
		elif namespace is None and spelling in provider.functions:
			target = provider.functions[spelling]
			bindings = importer.bindings
			reserved = importer.function_declarations
		# Value bindings share the selected declaration's existing storage.
		else:
			declaration = provider.values.get(spelling)
			target = declaration.binding if declaration is not None else None
			bindings = importer.value_bindings
			reserved = importer.values
		# Only declarations defined in the provider can be selected.
		if target is None:
			raise SourceError(original.line)
		name = identifier(local) if namespace == "type" else value_identifier(local)
		# Keep builtins and local declarations distinct from imports in their own namespace.
		if name in bindings or name in reserved or (namespace == "type" and (name in importer.trait_bindings or name in C_TYPE)):
			raise SourceError(local.line)
		bindings[name] = target


# Read an active provider and distinguish its source errors from failures to open it.
def read_provider(path: Path, filename: str, use: Form) -> str:
	# File and encoding failures have different source origins.
	try:
		return path.read_text(encoding="utf-8")
	except OSError:
		raise SourceError(use.line) from None
	except UnicodeDecodeError as error:
		prefix = error.object[:error.start]
		line = prefix.count(b"\n") + prefix.count(b"\r") - prefix.count(b"\r\n") + 1
		raise SourceError(line, filename) from None


class SeedInstances:
	"""Expand explicit named types and function arguments in the defining module."""

	# Keep imported aliases tied to their original declarations through nested applications.
	def __init__(self, modules, pending, native):
		self.native = native
		self.bridges = {}
		self.modules = modules
		self.pending = pending
		self.names = {}
		self.cache = {}
		self.calls = {}
		self.prefix = "wv_instance_"
		self.record_index = sum(len(m.records) for m in modules.values())

	# Resolve each named argument once, including callbacks passed on by another template.
	def resolve(self, owner, namespace, node):
		name = identifier(node)
		return self.names.get((owner, namespace, name), (owner, name))

	# Instantiate each requested combination once, in its original lexical namespace.
	def instance(self, owner, namespace, app):
		target, *args = app.operands
		provider, name = self.resolve(owner, namespace, target)
		module = self.modules[provider]
		bridge = self.bridges.get((provider, name)) if namespace == "fn" else None
		template = bridge[1] if bridge else module.templates.get((namespace, name))
		# This slice supports only explicit applications with one named argument per formal.
		if template is None or len(args) != len(template.operands[0].operands):
			raise SourceError(app.line)
		params = template.operands[0].operands
		# Bridge type formals are represented as operands of the native signature.
		if bridge:
			params = tuple(replace(form(t, "type", 1), names=t.operands, operands=()) for t in params)
		actuals = []
		# Canonicalize aliases before interning either a nested type or a function.
		for param, arg in zip(params, args):
			# Constants and higher-order type expressions are outside the bootstrap subset.
			if param.tag not in ("type", "fn") or len(param.names) != 1:
				raise SourceError(param.line)
			# Nested record arguments acquire an ordinary concrete layout first.
			if param.tag == "type" and isinstance(arg, Form) and arg.tag == "specialize":
				arg = self.instance(owner, "type", arg)
			# Forward the concrete operation identity through higher-order callback parameters.
			if param.tag == "fn" and isinstance(arg, Form) and arg.tag == "fn-ref":
				target, = checked_form(arg, "fn-ref", 1).operands
				arg = self.lower(owner, target, "fn")
			origin, spelling = self.resolve(owner, param.tag, arg)
			# Scalar identities are shared across modules.
			if param.tag == "type" and spelling in SCALAR_TYPES:
				origin = None
			actuals.append((origin, spelling))
		key = provider, namespace, name, tuple(actuals)
		# Register the name before descending into further specializations.
		if key not in self.cache:
			concrete = f"{self.prefix}{len(self.cache)}"
			self.cache[key] = concrete
			arguments = {}
			# Install unique local names for foreign callbacks and nominal argument types.
			for i, (param, (origin, spelling)) in enumerate(zip(params, actuals)):
				local = spelling
				# Reuse scalar spellings in every module.
				if origin is not None:
					local = f"{concrete}_arg_{i}"
					self.names[provider, param.tag, local] = origin, spelling
					# Callback signatures are checked after all importing modules are prepared.
					if param.tag == "fn":
						self.calls[provider, local] = origin, spelling, param
					else:
						record = self.modules[origin].records.get(spelling)
						# Nominal key arguments must already exist.
						if record is None:
							raise SourceError(app.line)
						module.type_bindings[local] = record
				arguments[param.names[0].text] = Atom(local, app.line)
			# Check typed function arguments even when the body does not call them.
			for param in params:
				if param.tag == "fn":
					local = arguments[param.names[0].text].text
					origin, spelling, _ = self.calls[provider, local]
					self.calls[provider, local] = origin, spelling, specialize(param, arguments)
			body = replace(template, names=(Atom(concrete, template.line),), operands=template.operands[1:])
			body = self.lower(provider, specialize(body, arguments))
			# Reuse the normal layout and function readers, including ownership checks.
			if bridge:
				# Preserve the actual native symbol while binding its specialized Wove signature.
				declaration = replace(body, names=template.names)
				module.bindings[concrete] = self.native.function(bridge[0], declaration, module.type_bindings)
			elif namespace == "type":
				_, record = read_record(body, self.record_index)
				self.record_index += 1
				module.records[concrete] = module.type_bindings[concrete] = record
				# Reuse this concrete record when the cleanup signature refers back to it.
				if record.drop_hook:
					hook = record.drop_hook
					operation = replace(app, operands=(Atom(hook.name, hook.line), *arguments.values()))
					hook.name = self.instance(provider, "fn", operation).text
			else:
				module.function_declarations[concrete] = body
		concrete = self.cache[key]
		# Imported applications reference the same concrete definition as local ones.
		if namespace == "type":
			self.names[owner, "type", concrete] = provider, concrete
			self.modules[owner].type_bindings[concrete] = module.records[concrete]
		else:
			# Native bindings are already concrete and require no Wove body lookup.
			if bridge:
				self.modules[owner].bindings[concrete] = module.bindings[concrete]
			else:
				self.names[owner, "fn", concrete] = provider, concrete
				self.calls[owner, concrete] = provider, concrete, app
		return Atom(concrete, app.line)

	# Only a call target selects a function template. Other applications name record types.
	def lower(self, owner, node, namespace="type"):
		# Ordinary operands already carry their concrete spelling.
		if isinstance(node, Atom):
			return node
		# Applications require a target before their explicit argument list.
		if node.tag == "specialize":
			# Reject a missing name at the application site.
			if not node.operands:
				raise SourceError(node.line)
			return self.instance(owner, namespace, node)
		return replace(node, operands=tuple(self.lower(owner, child,
			"fn" if node.tag in ("call", "fn-ref") and i == 0 else "type") for i, child in enumerate(node.operands)))

	# Collect explicitly selected native templates without instantiating unused contracts.
	def register_bridges(self, owner, provider, use, users):
		# Opaque includes contribute no generic names.
		if len(use.operands) != 3 or getattr(use.operands[2], "tag", None) != "only":
			return
		# Only function selectors can supply a callback registrar.
		for namespace, original, local in selections(use.operands[2]):
			# Skip types, values and opaque selector spellings.
			if namespace or not isinstance(original, Atom) or original.quoted:
				continue
			selected = self.native.select(provider, "fn", original.text)
			# Leave ordinary bridge selections to the standard binding pass.
			if selected is not None and selected[1].operands and getattr(selected[1].operands[0], "tag", None) == "generic":
				self.bridges[owner, identifier(local)] = provider, selected[1]
				users.add(owner)

	# Gather explicit imports before requesting concrete layouts in dependency order.
	def expand(self):
		# Ordinary seeds need no extra syntax walk.
		if not any(m.templates for m in self.modules.values()):
			return
		users = set()
		reserved = set()
		# Establish source identities independently of traversal order.
		for owner, edges in self.pending.items():
			module = self.modules[owner]
			reserved.update(module.records)
			reserved.update(module.function_declarations)
			# Local templates can call other templates without an import.
			if module.templates:
				users.add(owner)
			# Resolve native and ordinary imports in their own namespaces.
			for only, provider in edges:
				# Explicit native selections can supply the indexed callback bridge.
				if only.tag == "use":
					self.register_bridges(owner, provider, only, users)
					continue
				# Follow aliases for both templates and their actual arguments.
				for namespace, original, local in selections(only):
					# Immutable values cannot name seed operations or types.
					if namespace == "value":
						continue
					namespace = namespace or "fn"
					spelling = identifier(original)
					name = identifier(local)
					reserved.add(name)
					key = owner, namespace, name
					# An imported template cannot shadow a declaration or another selected operation.
					if (namespace, spelling) in self.modules[provider].templates:
						local_names = module.records if namespace == "type" else module.function_declarations
						# Imported and local declarations share their ordinary namespace.
						if key in self.names or (namespace, name) in module.templates or name in local_names:
							raise SourceError(local.line)
						users.add(owner)
					self.names[key] = provider, spelling
		# Never replace a visible source binding with a generated name.
		while any(name.startswith(self.prefix) for name in reserved):
			self.prefix += "_"
		# New instances lower their nested requests immediately.
		for owner, module in self.modules.items():
			# Skip modules with no visible templates.
			if owner not in users:
				continue
			with source_file(module.filename):
				# A nongeneric record can name a specialized field before any function requests it.
				for record in list(module.records.values()):
					# Lower field applications in their declaring namespace, including array elements.
					for name, member in record.fields.items():
						# Ordinary field names already have their final spelling.
						if isinstance(member.kind, Form):
							kind = self.lower(owner, member.kind)
							record.fields[name] = replace(member, kind=identifier(kind) if isinstance(kind, Atom) else kind)
				# Only the target of an implementation method is a function application.
				for index, impl in enumerate(module.implementations):
					members = []
					# Lower the subject, associated types and operation targets in their own namespaces.
					for member in impl.operands:
						# Preserve the method name separately from its specialization.
						if getattr(member, "tag", None) == "fn":
							name, target = checked_form(member, "fn", 2).operands
							member = replace(member, operands=(name, self.lower(owner, target, "fn")))
						else:
							member = self.lower(owner, member)
						members.append(member)
					module.implementations[index] = replace(impl, operands=tuple(members))
				# Keep iteration stable when this module also defines a requested template.
				for name, fn in list(module.function_declarations.items()):
					module.function_declarations[name] = self.lower(owner, fn)
		# Extra concrete functions need distinct native indices across the graph.
		offset = 0
		for owner, module in self.modules.items():
			self.modules[owner] = replace(module, function_index=offset)
			offset += len(module.function_declarations)

	# A caller can supply a function defined later in the dependency walk.
	def bind(self):
		for (owner, local), (origin, spelling, site) in self.calls.items():
			target = self.modules[origin].functions.get(spelling)
			# Function arguments always select an ordinary concrete declaration.
			if target is None:
				raise SourceError(site.line)
			# Resolve each typed callback contract against the concrete nominal types.
			if site.tag == "fn":
				signature, = checked_form(site, "fn", 1).operands
				params, result = checked_form(signature, "fn-type", 2).operands
				records = self.modules[owner].type_bindings
				expected = tuple(parameter_type(t, records) for t in checked_form(params, "params").operands)
				# Only exact signatures can supply a typed compile-time operation.
				if expected != tuple(t for _, t in target.params) or result_type(result, records) != target.result:
					raise SourceError(site.line)
			self.modules[owner].bindings[local] = target
		# Specialized targets can refer to later functions in the import graph.
		for module in self.modules.values():
			with source_file(module.filename):
				for declaration in module.implementations:
					bind_implementation(module, declaration)


# Identify files across spelling aliases, symbolic links, and hard links.
def file_identity(path: Path) -> tuple[int, int]:
	status = path.stat()
	return status.st_dev, status.st_ino


# Visit active imports, collecting native includes and optional Make prerequisites.
def load_modules(
	root: Module, *, imports: dict[str, None] | None = None, bridge_files: tuple[str, ...] = ()
) -> tuple[list[Module], list[str]]:
	# A file with no uses only needs signature preparation.
	if not root.uses:
		instances = SeedInstances({0: root}, {0: []}, None)
		instances.expand()
		prepare_functions(root, entry=True)
		instances.bind()
		return [root], [RUNTIME_INCLUDE]
	path = Path(root.filename).resolve()
	# The root text can also be supplied in memory under a prospective filename.
	try:
		root_identity = file_identity(path)
	except FileNotFoundError:
		root_identity = path
	modules = {root_identity: root}
	headers = {RUNTIME_INCLUDE: RUNTIME_INCLUDE}
	active = {root_identity}
	pending = {root_identity: []}
	order = []
	stack = [(root_identity, path, iter(root.uses))]
	record_index = len(root.records)
	function_index = len(root.function_declarations)
	value_index = len(root.values)
	absolute_paths = Path(root.filename).is_absolute()
	paths = {}
	# Keep active importers on the stack until their last use has been processed.
	while stack:
		identity, path, uses = stack[-1]
		importer = modules[identity]
		use = next(uses, None)
		# Finish graph discovery in dependency order before resolving signatures.
		if use is None:
			order.append(identity)
			active.remove(identity)
			stack.pop()
			continue
		# An include, edge, or invalid selection is diagnosed in this importer.
		with source_file(importer.filename):
			# An active C header contributes an include and any selected native types.
			if use_provider(use) == "c-header":
				key, include = read_header_include(use, path.parent)
				headers.setdefault(key, include)
				pending[identity].append((use, key))
				continue
			# Standalone seed graphs without library imports need no repository profile.
			if use_provider(use) == "wove-lib" and not paths:
				paths = bootstrap_paths()
			requested, only = read_use(use, paths)
			# Resolve from the file containing the use and collapse path aliases.
			try:
				candidate = module_entry(path.parent, requested)
				target = candidate.resolve(strict=True)
				target_identity = file_identity(target)
			except (OSError, RuntimeError, ValueError):
				raise SourceError(use.line) from None
			# Track the active import and its resolved file before deduplicating modules.
			if imports is not None:
				track_file(imports, candidate, target, absolute_paths)
			# An edge back into the current path is a cycle.
			if target_identity in active:
				raise SourceError(use.line)
			pending[identity].append((only, target_identity))
			# A provider reached again needs no second discovery pass.
			if target_identity in modules:
				continue
			filename = str(target) if absolute_paths else os.path.relpath(target)
			source = read_provider(target, filename, use)
			provider = read_module(source, filename, record_index, function_index, value_index, imports=imports,
				environment=root.environment)
			modules[target_identity] = provider
			record_index += len(provider.records)
			function_index += len(provider.function_declarations)
			value_index += len(provider.values)
			active.add(target_identity)
			pending[target_identity] = []
			stack.append((target_identity, target, iter(provider.uses)))

	# Supply compiler inventory declarations before project declarations.
	def declaration_sources() -> Iterator[tuple[str, Form]]:
		# Inventory files contribute their C bridges only.
		for filename in bridge_files:
			with source_file(filename):
				path = Path(filename)
				# The same dependency inventory tracks any supplied bridge source.
				if imports is not None:
					track_file(imports, path, path.resolve(), absolute_paths)
				yield filename, form(parse(path.read_text(encoding="utf-8")), "module")
		# Project bridges come from the same discovered source graph as their users.
		for module in modules.values():
			# Excluded modules contribute no declarations.
			if module.syntax is not None:
				yield module.filename, module.syntax

	native = NativeDeclarations(native_declaration_index(declaration_sources()), headers)
	# Materialize the explicit seed applications before resolving signatures.
	instances = SeedInstances(modules, pending, native)
	instances.expand()
	# The imports of each Wove provider are ready before any importer binds it.
	for identity in order:
		module = modules[identity]
		with source_file(module.filename):
			# Resolve each use in its original source order.
			for selection, provider in pending[identity]:
				# C and Wove providers contribute names from separate declaration indexes.
				if selection.tag == "use":
					native.bind(module, selection, provider)
				else:
					bind_use(selection, modules[provider], module)
			prepare_functions(module, entry=identity == root_identity)
	instances.bind()
	return list(modules.values()), list(headers.values())


# Emit each Wove record after the records that it contains by value.
def ordered_records(modules: list[Module]) -> Iterator[Record]:
	sources = {record: module.filename for module in modules for record in module.records.values()}
	active = set()
	emitted = set()

	# Follow named records directly and through fixed fields; scalar members are already defined.
	def visit(record: Record) -> Iterator[Record]:
		active.add(record)
		# A C field by value needs the complete type before the containing definition.
		for member in record.fields.values():
			dependency = member.kind
			# The seed uses anonymous typedefs, so borrowed fields also need a declared pointee.
			if isinstance(dependency, RecordRef):
				dependency = dependency.record
			# An optional wrapper requires its complete canonical enum before the containing layout.
			if isinstance(dependency, OptionalRecord):
				dependency = dependency.payload
			# An inline array requires its complete record element before the containing layout.
			if isinstance(dependency, FixedArrayType):
				dependency = dependency.element
			# Only Wove definitions in the source graph participate in layout ordering.
			if not isinstance(dependency, Record) or dependency not in sources or dependency in emitted:
				continue
			# A recursive value layout cannot be emitted as a complete C type.
			if dependency in active:
				raise SourceError(member.line, sources[record])
			yield from visit(dependency)
		# Forward record declarations are fully resolved now; reject newly exposed owning elements.
		for member in record.fields.values():
			# An earlier unresolved field cannot smuggle an owning payload into inline copied storage.
			if isinstance(member.kind, FixedArrayType) and not copyable(member.kind.element):
				raise SourceError(member.line, sources[record])
			# Forward enum fields cannot acquire an owning payload after their optional wrapper was first resolved.
			if isinstance(member.kind, OptionalRecord) and not copyable(member.kind.payload):
				raise SourceError(member.line, sources[record])
		# The trusted source needs ordinary records with copyable or safely detachable owned fields.
		if record.payload_variants is not None:
			payloads = [record.fields[key] for _, key in record.payload_variants if key is not None]
			# The generic multiple-payload slice is copyable; existing single owning outcomes keep their established detach contract.
			for payload in payloads:
				kind = payload.kind
				# Existing scalar types and ordinary copyable records need no new payload ownership semantics.
				if (isinstance(kind, str) and kind in SCALAR_LIMITS) or kind == BOOL:
					continue
				# Native, noncopyable multi-payload, and unsupported single owning shapes remain outside this seed slice.
				if (not isinstance(kind, Record) or kind.native
					or not (copyable(kind) or (len(payloads) == 1 and detached_owner_field(kind)))):
					raise SourceError(payload.line, sources[record])

		active.remove(record)
		emitted.add(record)
		yield record

	# Preserve declaration order where no field dependency requires an earlier definition.
	for record in sources:
		# Imported layouts can already be present through a containing record.
		if record not in emitted:
			yield from visit(record)


# Emit a complete C translation unit after the source graph succeeds.
def compile_source(
	source: str, filename: str, *, imports: dict[str, None] | None = None, bridge_files: tuple[str, ...] = (),
	environment: CompileTimeEnvironment | None = None
) -> str:
	root = read_module(source, filename, 0, 0, 0, entry=True, imports=imports, environment=environment)
	modules, headers = load_modules(root, imports=imports, bridge_files=bridge_files)
	return emit_graph(modules, headers, imports=imports)


# Emit the resolved graph so callers can use the same declaration identities as the C unit.
def emit_graph(modules: list[Module], headers: list[str], *, imports: dict[str, None] | None = None) -> str:
	records = list(ordered_records(modules))
	functions = [function for module in modules for function in module.functions.values()]
	values = [value for module in modules for value in module.values.values()]
	retained = (
		*(function.c_name for module in modules[1:] for function in module.functions.values()),
		*(value.binding.value.c for value in values),
	)
	fixed_arrays = {kind for function in functions for _, kind in function.params
		if isinstance(kind, FixedArrayType)}
	fixed_arrays.update(function.result for function in functions
		if isinstance(function.result, FixedArrayType))
	fixed_arrays.update(field.kind for record in records for field in record.fields.values()
		if isinstance(field.kind, FixedArrayType))
	fixed_arrays.update(value.binding.value.kind for value in values
		if isinstance(value.binding.value.kind, FixedArrayType))

	optional_values = {kind for function in functions for _, kind in function.params if isinstance(kind, (OptionalRecord, OptionalScalar))}
	optional_values.update(function.result for function in functions if isinstance(function.result, (OptionalRecord, OptionalScalar)))
	optional_values.update(member.kind for record in records for member in record.fields.values() if isinstance(member.kind, (OptionalRecord, OptionalScalar)))
	bodies = []
	owned_slots = set()
	thread_callbacks = set()
	indexed_callbacks = {}
	# Lower bodies before the C preamble so the used inline and owning slot layouts are known.
	for module in modules:
		# Runtime sites and embedded paths belong to the source that defines each function.
		with source_file(module.filename):
			# Emit provider bodies only once, regardless of their local aliases.
			for function in module.functions.values():
				references = retained if function.is_entry else ()
				emitter = FunctionEmitter(function, module, fixed_arrays, owned_slots, imports, optional_values)
				bodies.extend(emitter.emit(references))
				indexed_callbacks.update(emitter.indexed_callbacks)
				thread_callbacks.update(emitter.thread_callbacks)
				# Reuse the same borrowed host argument vector as the native compiler.
				if function.is_entry:
					bodies.extend([f"WVRT_HOST_ENTRY({function.c_name})", ""])

	lines = [f"#include {operand}" for operand in headers]
	lines.append("")
	# Erase the runtime callback ABI through an actual native call, without classifying the destructor signature.
	releases = sorted({copy.release for module in modules for binding in module.bindings.values()
		if isinstance(binding, NativeFunction) for copy in (binding.snapshot, binding.text_field)
		if copy is not None and copy.release is not None})
	# Emit one thunk per authored destructor name before any body can use it.
	for release in releases:
		lines.append(f"static inline __attribute__((unused)) void wv_seed_snapshot_release_{release}(void *value) {{ (void)({release})((char *)value); }}")

	shapes = sorted(fixed_arrays, key=lambda shape: (c_type(shape.element), shape.count))
	# Scalar inline shapes have no record dependency and keep their original preamble position.
	for kind in shapes:
		# Record shapes wait until their complete element definition has been emitted.
		if isinstance(kind.element, Record):
			continue
		lines.append(f"typedef struct {{ {c_type(kind.element)} items[{max(1, kind.count)}]; }} {c_type(kind)};")
	# Separate any generated array types from the record declarations.
	if fixed_arrays:
		lines.append("")
	# Scalar options have no named-layout dependency and must precede their containing records.
	for kind in sorted((kind for kind in optional_values if isinstance(kind, OptionalScalar)), key=lambda kind: kind.payload):
		lines.extend(optional_value_definition(kind))
	# Define nested layouts before emitting any functions that use them by value.
	for record in records:
		lines.extend(record_definition(record))
		# Derive only used optional wrappers from the complete canonical enum, before containing records and functions.
		if OptionalRecord(record) in optional_values:
			lines.extend(optional_value_definition(OptionalRecord(record)))
		# Emit each record-array layout immediately after its element and before dependent records.
		for kind in shapes:
			# Nominal record identity also distinguishes structurally equal imported element types.
			if kind.element is record:
				lines.append(f"typedef struct {{ {c_type(record)} items[{max(1, kind.count)}]; }} {c_type(kind)};")
	# Emit each module binding once, ahead of every function body.
	for value in values:
		lines.extend(module_value_definition(value))
	# Separate static storage from function declarations when the file has bindings.
	if values:
		lines.append("")
	lines.extend(signature(function) + ";" for function in functions)
	lines.append("")
	# Reuse the native emitter's marked guard for each concrete seed cleanup operation.
	if any(record.drop_hook for record in records):
		root = Path(__file__).resolve().parent
		template = (root / "cleanup.c.in").read_text(encoding="utf-8")
		source = (root.parent / "runtime/templates/emit/record_drop.tmpl.c").read_text(encoding="utf-8")
		guard = source.split("@guard@", 1)[1].split("@end@", 1)[0]
		# Ordinary records need only their field destructors.
		for record in records:
			if record.drop_hook:
				body = guard.replace("@hook@", record.drop_hook.target.c_name)
				lines.append(template.replace("@type@", record.c_name).replace("@guard@", body))
	# Slot destructors can call Wove hooks once every function prototype is visible.
	for record in records:
		# Only records used in live array slots require a destructor adapter.
		if record in owned_slots:
			lines.extend(record_slot_definition(record))
	# Emit the concrete typed adapters after their underlying Wove prototypes.
	if thread_callbacks:
		template = Path(__file__).resolve().parent.parent / "runtime/templates/emit/callback_borrow.tmpl.c"
		source = template.read_text(encoding="utf-8")
		result, params, call = (source.split(f"@opaque-{part}@", 1)[1].split(f"@opaque-{part}-end@", 1)[0]
			for part in ("result", "input", "call"))
		# Reuse the native emitter's exact opaque entry convention for each concrete target.
		for handler in sorted(thread_callbacks):
			lines.append(f"static {result}{handler}_entry{params}{handler}{call}")
	if indexed_callbacks:
		template = Path(__file__).with_name("indexed.c.in").read_text(encoding="utf-8")
		# Each concrete callback gets one adapter using its own lane layout.
		for handler, (lane, line) in indexed_callbacks.items():
			lines.append(template.replace("@adapter@", handler + "_indexed").replace("@handler@", handler)
				.replace("@slot@", lane.c_name + "_slot").replace("@line@", str(line)))
	return "\n".join(lines + bodies)
