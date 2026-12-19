# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Read tagged Wove IR forms and keep their source lines."""

from __future__ import annotations

from dataclasses import dataclass, replace
import json
import re

from boolean_aliases import boolean_alias, requires_boolean_marker


class SourceError(Exception):
	# Keep the source line and, once known, its defining file available to the CLI.
	def __init__(self, line: int, filename: str | None = None):
		self.line = line
		self.filename = filename
		super().__init__(line)


@dataclass(frozen=True)
class Atom:
	text: str
	line: int
	quoted: bool = False


@dataclass(frozen=True)
class Form:
	# Opaque string heads retain JSON quotes so they cannot impersonate syntax tags.
	tag: str
	operands: tuple[Node, ...]
	line: int
	metadata: tuple[Form, ...] = ()
	names: tuple[Atom, ...] = ()
	tag_line: int = 0


Node = Atom | Form


@dataclass(frozen=True)
class IndexedReceiver(Form):
	"""Retain a parsed postfix value until its existing receiver operations can be typed."""
	receiver: Node | None = None
	operations: tuple[str, ...] = ()


@dataclass(frozen=True)
class SharedTypePrefix(Form):
	"""Keep compound shared type syntax separate from executable value borrows."""


@dataclass(frozen=True)
class ArrayConstructorHead(Atom):
	"""Keep a parsed array type attached to its colon operation until call operands attach."""

	receiver: Node | None = None
	operation: str = ""


# A raw literal cannot close on the first byte of a doubled backtick.
TOKEN = re.compile(
	r'(?P<space>\s+)|(?P<open>\()|(?P<close>\))|'
	r'(?P<string>"(?:\\[^\n]|[^"\\\n])*"|`(?:``|[^`])*`(?!`))|'
	r'(?P<atom>[^\s();"`]+)|(?P<invalid>.)'
)
# The seed only interprets brackets in executable operands.
BODY_TOKEN = re.compile(TOKEN.pattern.replace(
	r'(?P<atom>[^\s();"`]+)', r'(?P<range_separator>\.\.)|(?P<atom>(?:\[\]|&)+(?:(?!\.\.)[^\s();"`\[\]])*|(?:(?!\.\.)[^\s();"`\[\]])+)|(?P<index_open>\[)|(?P<index_close>\])'
))
INDEX_BASE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*(?:/[A-Za-z_][A-Za-z0-9_]*)*")
IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
WORD = re.compile(r"[A-Za-z_][A-Za-z0-9_.-]*")
QUALIFIED_PART = r"[A-Za-z_][A-Za-z0-9_-]*"
OPERATION_PART = QUALIFIED_PART + r"\??"
# Only builtin namespaces reserve predicate spellings; nominal variants keep ordinary names.
PREDICATE_NAMESPACE = re.compile(r"(?:[iu](?:8|16|32|64|128|256)|f(?:16|32|64|80|128)|bool|int|enum)")
INDEX_SUFFIX = re.compile(rf"(?P<fields>(?:/{IDENTIFIER.pattern})*)(?P<operations>(?:\.{OPERATION_PART})*)")
PATH_RECEIVER_HEAD = re.compile(rf"{IDENTIFIER.pattern}(?:/{IDENTIFIER.pattern})+(?:\.{OPERATION_PART})+")
# Keep literal head admission to the decimal/hex integer types adopted by compiler source.
LITERAL_RECEIVER_HEAD = re.compile(rf"-?(?:0[xX][0-9a-fA-F]+|[0-9]+)(?:i32|u32|i64|u64|u8)(?:\.{OPERATION_PART})+")
TAG = re.compile("@?" + WORD.pattern + "|" + QUALIFIED_PART + ":" + OPERATION_PART
	+ rf"(?:\.{OPERATION_PART})*|{QUALIFIED_PART}(?:\.{OPERATION_PART})+"
	+ r"|\[\](?::" + QUALIFIED_PART + r")?|&(?:mut)?")
# Only compiler-needed constructor spellings enter the existing array family.
ARRAY_CONSTRUCTOR_OPERATIONS = frozenset(("new", "repeat", "alloc", "try-alloc"))
# Shared compiler source needs named fixed types with one existing atomic extent.
BRACED_TYPE_ATOM = re.compile(
	r"(?P<base>(?:\[\]|&)+[A-Za-z_][A-Za-z0-9_]*)\{"
	r"(?P<extent>[A-Za-z_][A-Za-z0-9_]*|(?:0[xX][0-9a-fA-F]+|[0-9]+)(?:u32)?)\}"
	r"(?::(?P<operation>[A-Za-z_][A-Za-z0-9_-]*))?"
)

# Admit only inferred operations backed by the seed's existing typed lowering.
INFERRED_OPERATIONS = frozenset((
	"none?", "some?", "same?",
	"add-checked", "mul-checked", "add", "sub", "mul", "div", "rem", "inc", "dec", "and", "or", "xor", "not",
	"eq", "not-eq", "lt", "le", "gt", "ge", "not-lt", "not-gt",
	"eqz", "not-eqz", "ltz", "not-ltz", "gtz", "not-gtz", "lez", "shl", "shr", "rotr",
	"to-i32", "to-u8", "to-u32", "to-i64", "to-u64", "len", "set", "push", "get", "remove",
	"is-null", "unwrap", "try-reserve", "truncate", "range",
	"has-ready", "pop-ready",
))
NUL_OR_ESCAPED_BACKSLASH = re.compile(r"\\\\|\\0")


# Only a type reader may interpret the shared prefix as its existing permission form.
def type_prefix_form(node: Node) -> Node:
	# Compound prefixes have no executable borrow tag in the parsed tree.
	if isinstance(node, SharedTypePrefix):
		return Form("&", node.operands, node.line, node.metadata, node.names, node.tag_line)
	# A bare &name keeps the existing value representation until its consuming role is known.
	if (isinstance(node, Atom) and not node.quoted and node.text.startswith("&")
			and IDENTIFIER.fullmatch(node.text[1:])):
		return Form("&", (Atom(node.text[1:], node.line),), node.line, tag_line=node.line)
	return node


# Recognize metadata entries without interpreting their payloads.
def is_metadata(node: Node) -> bool:
	return isinstance(node, Form) and node.tag.startswith("@")


# Identify a C bridge provider even when leading metadata occupies its slot.
def c_header_provider_index(children: list[Node], index: int = 0) -> int | None:
	# Find the provider solely to distinguish C bridge syntax from opaque providers.
	while index < len(children) and is_metadata(children[index]):
		index += 1
	# An empty remainder cannot identify a provider.
	if index == len(children):
		return None
	provider = children[index]
	return index if isinstance(provider, Atom) and not provider.quoted and provider.text == "c-header" else None


# Read a bare enclosing head without treating data forms as declarations.
def open_head(children: list[Node]) -> str | None:
	head = children[0] if children else None
	return head.text if isinstance(head, Atom) and not head.quoted else None


# Follow only declaration containers back to the source root.
def declaration_context(parents: list[tuple[int, list[Node]]], tag: str) -> str | None:
	in_bridge = False
	# The synthetic accumulator has no tag.
	for depth in range(len(parents) - 1, 0, -1):
		children = [child for child in parents[depth][1] if not is_metadata(child)]
		head = open_head(children)
		# Only the root module can introduce declaration ancestry.
		if head == "module":
			name = children[1] if len(children) > 1 else None
			# The module's own check reports a malformed name.
			if depth == 1 and isinstance(name, Atom) and not name.quoted and IDENTIFIER.fullmatch(name.text):
				return "c" if in_bridge else "wove"
			return None
		# Groups and disabled declarations preserve the enclosing namespace.
		if head in ("group", "disabled"):
			continue
		# Only C header bridges give their members this declaration grammar.
		if head != "bridge" or in_bridge or tag not in ("fn", "struct", "type", "const", "let", "let-mut", "snapshot"):
			return None
		index = c_header_provider_index(children, 1)
		# Recognize the provider before its closing form checks the header slots.
		if index is None:
			return None
		in_bridge = True
	# Standalone named types, functions and bridges can be inspected as source forms.
	if in_bridge or tag in ("fn", "struct", "enum", "type", "bridge"):
		return "c" if in_bridge else "wove"
	return None


# Locate a body of an actual Wove function without looking through metadata.
def in_function_body(parents: list[tuple[int, list[Node]]]) -> bool:
	# A nested body can contain expression forms as well as statement blocks.
	for depth in range(len(parents) - 1, 1, -1):
		head = open_head(parents[depth][1])
		# Metadata entries own opaque payload forms.
		if head is not None and head.startswith("@"):
			return False
		# A pending computed head has no bare tag yet; its actual function body still owns inner field receivers.
		if head is None:
			continue
		# The body field belongs to a function only in a Wove declaration context.
		if head == "body" and open_head(parents[depth - 1][1]) == "fn":
			return declaration_context(parents[:depth - 1], "fn") == "wove"
	return False


# Return the number of opening names owned by this occurrence of a tag.
def name_slots(tag: str, children: list[Node], parents: list[tuple[int, list[Node]]]) -> int:
	# Only the source root declares a module.
	if tag == "module":
		return int(len(parents) == 1)
	# Ordinary declarations and C bridge members have explicit name slots.
	if tag in ("fn", "struct", "enum", "type", "const", "let", "let-mut", "snapshot"):
		context = declaration_context(parents, tag)
		# Constants, mutable bridge bindings and snapshots use this slot only in C bridges.
		if context == "c" or (context == "wove" and tag not in ("const", "let-mut", "snapshot")):
			return 1
	# Unrelated tags cannot introduce a local or generic parameter here.
	if len(parents) < 2:
		return 0
	parent = [child for child in parents[-1][1] if not is_metadata(child)]
	head = open_head(parent)
	# Only the first ordinary field of a Wove function or struct supplies its generic parameters.
	if head == "generic" and tag in ("type", "const", "fn") and len(parents) >= 3:
		owner = [child for child in parents[-2][1] if not is_metadata(child)]
		owner_head = open_head(owner)
		# At this point the enclosing generic form has not been appended to its owner.
		if (owner_head in ("fn", "struct") and len(owner) >= 2
				and all(is_metadata(item) for item in owner[2:])
				and declaration_context(parents[:-2], owner_head) == "wove"):
			return 1
	# Binding-shaped payloads outside a function body keep ordinary form grammar.
	if tag not in ("let", "let-mut") or not in_function_body(parents):
		return 0
	# The first ordinary child of a for header binds one or two ordinary names.
	if head == "for" and tag == "let" and all(is_metadata(item) for item in parent[1:]):
		return 2 if len(children) >= 2 and not is_metadata(children[1]) else 1
	depth = len(parents) - 1
	# A transparent statement group keeps the surrounding block's ordinary binding role.
	while head == "group" and depth > 1:
		depth -= 1
		parent = [child for child in parents[depth][1] if not is_metadata(child)]
		head = open_head(parent)
	# These blocks declare ordinary local bindings and match payload binders.
	return int(head in ("body", "then", "else", "case"))


# Separate metadata from the logical operands of a completed form.
def read_form(children: list[Node], line: int, parents: list[tuple[int, list[Node]]], *, opaque_metadata: bool = False) -> Form:
	# Every opener needs a head; only metadata data may use a quoted string.
	if not children:
		raise SourceError(line)
	head, *children = children
	# Retire comparison heads and typed Boolean logic before constructing internal canonical forms.
	if isinstance(head, Atom) and not head.quoted and not opaque_metadata:
		qualifier, separator, operation = head.text.split(".", 1)[0].partition(":")
		# Inferred logical operations need their resolved receiver type before this decision.
		if (separator and (not qualifier or PREDICATE_NAMESPACE.fullmatch(qualifier))
				and requires_boolean_marker(operation, logical=qualifier == "bool")):
			raise SourceError(head.line)
	# A colon operation owns all written operands; attached unary suffixes wrap its complete result.
	head_operations = ()
	# Opaque metadata and value-root receiver words retain their existing interpretation.
	if isinstance(head, Atom) and not head.quoted and not opaque_metadata and ":" in head.text and "." in head.text:
		base, *suffixes = head.text.split(".")
		# Keep this normalization within the seed's supported operation subset.
		if (base.startswith(":") and (base[1:] in INFERRED_OPERATIONS or boolean_alias(base[1:]) in INFERRED_OPERATIONS)
				or not base.startswith(":") and TAG.fullmatch(base)
				and (base.partition(":")[2] in INFERRED_OPERATIONS or boolean_alias(base.partition(":")[2]) in INFERRED_OPERATIONS)):
			# Every result operation must be a complete existing suffix component.
			if not suffixes or any(re.fullmatch(OPERATION_PART, suffix) is None for suffix in suffixes):
				raise SourceError(head.line)
			head_operations = tuple(suffixes)
			head = replace(head, text=base)
	# A formatted outer array prefix wraps the already parsed nested allocation receiver.
	if (isinstance(head, Atom) and not head.quoted and head.text == "[]"
			and children and isinstance(children[0], ArrayConstructorHead)
			and children[0].operation == "alloc"):
		constructor = children.pop(0)
		head = replace(constructor, receiver=wrap_type_prefix(constructor.receiver, ("[]",), head.line))
	array_constructor = head if isinstance(head, ArrayConstructorHead) else None
	indexed = head if isinstance(head, IndexedReceiver) else None
	# Only a parsed postfix suffix can introduce this internal receiver head.
	if indexed is not None:
		head = Atom("index:receiver", indexed.tag_line)
	# Retain a quoted data head as quoted syntax, so keyword and metadata readers cannot interpret its decoded text.
	if opaque_metadata and isinstance(head, Atom) and head.quoted:
		tag = json.dumps(head.text)
	# A projected call head is an executable form, never a name or metadata payload.
	elif isinstance(head, Atom) and "/" in head.text and in_function_body(parents):
		tag = identifier(head, PATH_RECEIVER_HEAD)
	elif isinstance(head, Atom) and LITERAL_RECEIVER_HEAD.fullmatch(head.text):
		tag = identifier(head, LITERAL_RECEIVER_HEAD)
	# Inferred executable heads do not reopen the obsolete colon metadata grammar.
	elif (isinstance(head, Atom) and not head.quoted
			and head.text.startswith(":") and (head.text[1:] in INFERRED_OPERATIONS or boolean_alias(head.text[1:]) in INFERRED_OPERATIONS)):
		# Namespace-only shorthands preserve the complete canonical operand list.
		tag = {":range": "[]:range", ":same?": "struct:same?"}.get(head.text, head.text)
	else:
		tag = identifier(head, TAG)
	# The old attachment forms are reserved so they fail at their old spelling.
	if tag in ("with-meta", "meta"):
		raise SourceError(head.line)
	# Direct metadata belongs to this form regardless of its position among the ordinary children.
	metadata = [child for child in children if is_metadata(child)]
	children = [child for child in children if not is_metadata(child)]
	slots = name_slots(tag, children, parents)
	names = []
	# Names retain their order among ordinary operands, independently of attached metadata.
	for index in range(slots):
		# Missing names still point to the owning declaration.
		if index >= len(children):
			raise SourceError(line)
		name = children[index]
		identifier(name)
		names.append(name)
	operands = children[slots:]
	# C bridge provider/header slots count ordinary children only.
	if tag == "bridge" and declaration_context(parents, tag):
		index = c_header_provider_index(operands)
		# Other bridge providers retain their existing opaque operand grammar.
		if index is not None:
			# A missing header points to the bridge, while a present invalid header keeps its own line.
			if len(operands) < 2:
				raise SourceError(line)
			header = operands[1]
			if not isinstance(header, Atom) or not header.quoted:
				raise SourceError(header.line)
	node = Form(tag, tuple(operands), line, tuple(metadata), tuple(names), head.line)
	# A parsed array type supplies exactly the canonical operation's existing type operand.
	if array_constructor is not None:
		receiver = form(array_constructor.receiver, "[]")
		# Allocation accepts only a growable descriptor and keeps its canonical element argument.
		if array_constructor.operation in ("alloc", "try-alloc"):
			element, = form(receiver, arity=1).operands
		else:
			element = receiver
		return replace(node, operands=(element, *node.operands))
	# Preserve the original index expression while ordinary form metadata and operands attach.
	if indexed is not None:
		return replace(indexed, operands=node.operands, line=node.line, metadata=node.metadata,
			names=node.names, tag_line=node.tag_line)
	# Existing computed receivers check every unary suffix without adding runtime evaluation.
	if head_operations:
		return IndexedReceiver("index:receiver", (), node.line, tag_line=node.tag_line,
			receiver=node, operations=head_operations)
	return node


# Read unary type operators while leaving a complete bare &name in its existing representation.
def type_prefix_parts(text: str) -> tuple[tuple[str, ...], int]:
	cursor = 0
	operators = []
	# Every prefix consumes one complete following type, with no mutable-prefix spelling.
	while cursor < len(text):
		# A complete bracket pair contributes exactly one array operator.
		if text.startswith("[]", cursor):
			operators.append("[]")
			cursor += 2
		elif text[cursor] == "&":
			operators.append("&")
			cursor += 1
		else:
			break
	# Bare names remain valid value borrows and become types only through type_prefix_form.
	if operators == ["&"] and IDENTIFIER.fullmatch(text[cursor:]):
		return (), 0
	return tuple(operators), cursor


# Array wrappers stay canonical; shared wrappers require an explicit type-consuming reader.
def wrap_type_prefix(element: Node, operators: tuple[str, ...], line: int) -> Node:
	# The rightmost operator consumes the terminal before its enclosing prefixes.
	for operator in reversed(operators):
		# Shared wrappers retain a type-only marker until the consuming role is known.
		if operator == "&":
			element = SharedTypePrefix("type:shared-prefix", (element,), line, tag_line=line)
		else:
			element = Form("[]", (element,), line, tag_line=line)
	return element


# Retain a fixed extent on the nearest array, using the seed's existing canonical forms.
def braced_type_atom(token: str, line: int) -> tuple[Node, str | None] | None:
	matched = BRACED_TYPE_ATOM.fullmatch(token)
	# Other syntax remains with its ordinary parser, including unsupported extent expressions.
	if matched is None:
		return None
	base = matched["base"]
	operators, terminal = type_prefix_parts(base)
	# A brace extent needs an array rather than only a shared permission prefix.
	if "[]" not in operators:
		raise SourceError(line)
	element: Node = Atom(base[terminal:], line)
	extent = Atom(matched["extent"], line)
	sized = False
	# The closest array gets the extent; outer prefixes retain their original meanings.
	for operator in reversed(operators):
		# Shared permission keeps its existing type-only marker.
		if operator == "&":
			element = SharedTypePrefix("type:shared-prefix", (element,), line, tag_line=line)
		else:
			operands = (element,) if sized else (element, extent)
			element = Form("[]", operands, line, tag_line=line)
			sized = True
	return element, matched["operation"]


# Fold Wove syntax into forms while retaining opaque metadata and original source lines.
def parse(source: str) -> Form:
	# Keep logical lines and raw string values consistent with file input.
	source = source.replace("\r\n", "\n").replace("\r", "\n")
	stack: list[tuple[int, list[Node]]] = [(1, [])]
	indexes: set[int] = set()
	shared_indexes: set[int] = set()
	type_prefixes: dict[int, tuple[tuple[str, ...], int]] = {}
	body_depth = metadata_depth = -1
	line = 1
	cursor = 0
	previous_kind = None
	# Fold tokens into the current form, enabling indexes only in an executable body.
	while cursor < len(source):
		lexer = BODY_TOKEN if body_depth >= 0 and metadata_depth < 0 else TOKEN
		match = lexer.match(source, cursor)
		assert match is not None
		token = match.group()
		kind = match.lastgroup
		cursor = match.end()
		prior = previous_kind
		previous_kind = kind
		# Count newlines while skipping inter-token whitespace.
		if kind == "space":
			line += token.count("\n")
			continue
		# Empty brackets belong to a whole array head, never an adjacent empty index.
		if kind == "atom" and token.startswith("[]") and prior in ("atom", "index_close", "index_fields", "index_receiver"):
			raise SourceError(line)
		# Attach a bracket to one immediately preceding seed binding or indexed row.
		if kind == "index_open":
			children = stack[-1][1]
			# A form head or a separate expression cannot provide an implicit array receiver.
			if not children or prior not in ("atom", "index_close", "index_fields"):
				raise SourceError(line)
			receiver = children.pop()
			shared = isinstance(receiver, Form) and receiver.tag == "&"
			# Continue indexing the place inside its pending shared prefix.
			if shared:
				receiver, = receiver.operands
			elif isinstance(receiver, Atom) and receiver.text.startswith("&"):
				shared = True
				receiver = replace(receiver, text=receiver.text[1:])
			# The seed needs only named array roots and existing nested array reads.
			if isinstance(receiver, Atom) and not INDEX_BASE.fullmatch(receiver.text):
				raise SourceError(receiver.line)
			indexes.add(len(stack))
			# The loan encloses every following suffix rather than just the named array.
			if shared:
				shared_indexes.add(len(stack))
			stack.append((line, [Atom("[]:get", line), receiver]))
			continue
		# One separator at the bracket's own depth retains both canonical range operands.
		if kind == "range_separator":
			depth = len(stack) - 1
			children = stack[-1][1]
			# Ordinary forms, omitted starts and repeated separators cannot introduce a range.
			if (depth not in indexes or len(children) != 3 or children[0].text != "[]:get"
					or (cursor < len(source) and source[cursor] == ".")):
				raise SourceError(line)
			children[0] = Atom("[]:range", children[0].line)
			continue
		# Complete an ordinary index or a range with its required canonical operand count.
		if kind == "index_close":
			depth = len(stack) - 1
			# A closer cannot cross an ordinary parenthesis.
			if depth not in indexes:
				raise SourceError(line)
			start, children = stack.pop()
			tag = children[0].text
			# Both range endpoints are required; the canonical backend still owns their exact types.
			if len(children) != (4 if tag == "[]:range" else 3):
				raise SourceError(line)
			indexes.remove(depth)
			node = Form(tag, tuple(children[1:]), start, tag_line=start)
			# Preserve a pending loan across another index or field suffix.
			if depth in shared_indexes:
				shared_indexes.remove(depth)
				node = Form("&", (node,), start, tag_line=start)
			stack[-1][1].append(node)
			continue
		# A colon after an adjacent complete array type supplies its existing constructor head.
		if (prior == "close" and kind == "atom" and token.startswith(":") and metadata_depth < 0):
			operation = token[1:]
			children = stack[-1][1]
			# The shared compiler needs only array constructors; arbitrary value postfixes stay unsupported.
			if operation not in ARRAY_CONSTRUCTOR_OPERATIONS or not children:
				raise SourceError(line)
			receiver = form(children.pop(), "[]")
			children.append(ArrayConstructorHead("[]:" + operation, line, receiver=receiver, operation=operation))
			previous_kind = "array_constructor"
			continue
		# Existing indexed suffixes and adjacent expression-result operations share one typed receiver path.
		if ((prior == "index_close" and kind in ("atom", "string"))
				or (prior == "close" and kind == "atom" and token.startswith(".")
					and body_depth >= 0 and metadata_depth < 0)):
			suffix = INDEX_SUFFIX.fullmatch(token) if kind == "atom" else None
			# A suffix cannot introduce arbitrary calls, quoted operands or incomplete paths.
			if (suffix is None or not token
					or (prior == "close" and (suffix["fields"] or not suffix["operations"]))):
				raise SourceError(line)
			children = stack[-1][1]
			receiver = children.pop()
			shared = isinstance(receiver, Form) and receiver.tag == "&"
			# Attached fields project the complete place before its shared loan.
			if shared:
				receiver, = receiver.operands
			# Each suffix retains the same canonical projection as an explicit field read.
			for name in suffix["fields"].split("/")[1:]:
				receiver = Form("struct:get", (receiver, Atom(name, line)), receiver.line, tag_line=line)
			# A bare suffix and a parenthesized receiver head share the same typed operation path.
			if suffix["operations"]:
				receiver = IndexedReceiver("index:receiver", (), receiver.line, tag_line=line,
					receiver=receiver, operations=tuple(suffix["operations"].split(".")[1:]))
			# The existing canonical borrow readers own type, permission, and lifetime checks.
			if shared:
				receiver = Form("&", (receiver,), receiver.line, tag_line=receiver.line)
			children.append(receiver)
			previous_kind = "index_receiver" if suffix["operations"] else "index_fields"
			continue
		# Start a new operand list at the opening token.
		if kind == "open":
			stack.append((line, []))
			continue
		# Complete the innermost form when its delimiter closes.
		if kind == "close":
			# The outer accumulator has no matching delimiter.
			depth = len(stack) - 1
			if depth == 0 or depth in indexes:
				raise SourceError(line)
			start, children = stack.pop()
			node = read_form(children, start, stack,
				opaque_metadata=metadata_depth >= 0 and depth > metadata_depth)
			prefix = type_prefixes.pop(depth, None)
			# An adjacent parenthesized type supplies the complete operand of every pending prefix.
			if prefix is not None:
				# A single executable shared prefix borrows its complete canonical operand.
				if prefix[0] == ("&",) and body_depth >= 0:
					node = Form("&", (node,), prefix[1], tag_line=prefix[1])
				else:
					node = wrap_type_prefix(node, prefix[0], prefix[1])
			# Leave an opaque metadata entry or an executable body at its own closer.
			if depth == metadata_depth:
				metadata_depth = -1
			if depth == body_depth:
				body_depth = -1
		# Raw strings collapse doubled backticks and retain the remaining text.
		elif kind == "string" and token.startswith("`"):
			node = Atom(token[1:-1].replace("``", "`"), line, quoted=True)
			line += token.count("\n")
		# Double-quoted Wove strings add NUL to the JSON escape set.
		elif kind == "string":
			# Consume escaped backslashes together so a following zero stays literal.
			json_token = NUL_OR_ESCAPED_BACKSLASH.sub(
				lambda escape: r"\u0000" if escape[0] == r"\0" else escape[0], token
			)
			# Decode escapes before storing the string value.
			try:
				node = Atom(json.loads(json_token), line, quoted=True)
			# Point malformed escapes back to their token.
			except ValueError:
				raise SourceError(line) from None
		# Keep unquoted text for the operation that consumes it.
		elif kind == "atom":
			node = Atom(token, line)
			depth = len(stack) - 1
			head = not stack[-1][1]
			# Metadata payloads stay raw. Only a real Wove function introduces an executable body.
			if metadata_depth < 0 and not stack[-1][1] and depth not in indexes:
				if token.startswith("@"):
					metadata_depth = depth
				elif (body_depth < 0 and token == "body" and depth > 1
						and open_head(stack[-2][1]) == "fn"
						and declaration_context(stack[:-2], "fn") == "wove"):
					body_depth = depth
			# The actual compiler's formatted fixed scratch arrays reuse their existing canonical layout.
			braced = braced_type_atom(token, line) if metadata_depth < 0 else None
			# Only the seed subset is expanded here; other tokens retain ordinary admission.
			if braced is not None:
				type_node, operation = braced
				# Constructor heads retain their complete fixed type as the implicit first operand.
				if operation is not None:
					# A constructor operation must occupy the form head.
					if not head or operation not in ARRAY_CONSTRUCTOR_OPERATIONS:
						raise SourceError(line)
					node = ArrayConstructorHead("[]:" + operation, line,
						receiver=type_node, operation=operation)
				# Redundant outer parentheses keep an ordinary array tag and its canonical operands.
				elif head:
					# Only an array descriptor can supply the surrounding form tag.
					if not isinstance(type_node, Form) or type_node.tag != "[]":
						raise SourceError(line)
					stack[-1][1].extend((Atom("[]", line), *type_node.operands))
					continue
				else:
					node = type_node
				stack[-1][1].append(node)
				continue
			# A complete named array type before a colon uses the same existing prefix grammar.
			if metadata_depth < 0 and head and token.startswith("[]") and ":" in token:
				receiver, operation = token.rsplit(":", 1)
				operators, prefix = type_prefix_parts(receiver)
				terminal = receiver[prefix:]
				# Canonical []:operation and unknown operations retain their original tag path.
				if (operation in ARRAY_CONSTRUCTOR_OPERATIONS and operators
						and operators[0] == "[]" and IDENTIFIER.fullmatch(terminal)):
					node = ArrayConstructorHead("[]:" + operation, line,
						receiver=wrap_type_prefix(Atom(terminal, line), operators, line), operation=operation)
					stack[-1][1].append(node)
					continue
			# An adjacent array element shares the written form's canonical [] head.
			if metadata_depth < 0 and head and token.startswith("[]") and len(token) > 2:
				operators, prefix = type_prefix_parts(token)
				element = token[prefix:]
				# Split only a complete named or adjacent compound element; array operations keep their tags.
				if IDENTIFIER.fullmatch(element) or (not element and cursor < len(source) and source[cursor] == "("):
					stack[-1][1].append(Atom("[]", line))
					token = token[2:]
					node = Atom(token, line)
					head = False
			# Type operands share canonical wrappers while metadata keeps its written grammar.
			if metadata_depth < 0 and not head:
				operators, prefix = type_prefix_parts(token)
				element = token[prefix:]
				# A named terminal retains each array wrapper and type-only shared marker.
				if operators and IDENTIFIER.fullmatch(element):
					node = wrap_type_prefix(Atom(element, line), operators, line)
				# A prefix binds an immediately adjacent form, never a detached following operand.
				elif operators and not element and cursor < len(source) and source[cursor] == "(":
					type_prefixes[len(stack)] = (operators, line)
					previous_kind = "array_prefix"
					continue
		# Reject characters that match no token kind.
		else:
			raise SourceError(line)
		stack[-1][1].append(node)

	# Report the opening line of an unfinished form.
	if len(stack) != 1:
		raise SourceError(stack[-1][0])
	roots = stack[0][1]
	# The seed consumes exactly one root form.
	if len(roots) != 1:
		raise SourceError(roots[1].line if roots else 1)
	root = form(roots[0])
	# The source root has no enclosing form to own a metadata entry.
	if root.tag.startswith("@"):
		raise SourceError(root.line)
	return root


# Require the form and operand count used by an IR operation.
def form(node: Node, tag: str | None = None, arity: int | None = None) -> Form:
	# Atoms have no tag or operands to match.
	if not isinstance(node, Form):
		raise SourceError(node.line)
	# A fixed tag selects the operation the caller expects.
	if tag is not None and node.tag != tag:
		raise SourceError(node.line)
	# Check the operand count before the caller unpacks it.
	if arity is not None and len(node.operands) != arity:
		raise SourceError(node.line)
	return node


# Read a user name or a fixed language word with its own spelling rules.
def identifier(node: Node, pattern: re.Pattern[str] = IDENTIFIER) -> str:
	# The caller supplies the separate word grammar for fixed syntax.
	if not isinstance(node, Atom) or node.quoted or not pattern.fullmatch(node.text):
		raise SourceError(node.line)
	return node.text
