# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Capture compile-time environment values independently of Wove binding storage."""

from dataclasses import dataclass, field
import hashlib
import json
import os

from syntax import Atom, Form, SourceError, form


# A dependency sidecar queries only named values and returns a fingerprint, never their contents.
ENVIRONMENT_QUERY = (
	"import hashlib,json,os,sys;"
	"names=json.loads(bytes.fromhex(sys.argv[1]));"
	"values=[[name,os.fsencode(os.environ[name]).hex() if name in os.environ else None] for name in names];"
	"print(hashlib.sha256(json.dumps(values,separators=(',',':')).encode()).hexdigest())"
)


# Frame names, absence and exact bytes identically to the dependency sidecar's query.
def environment_signature(values: dict[str, bytes | None]) -> tuple[str, str]:
	names = sorted(values)
	rows = [[name, values[name].hex() if values[name] is not None else None] for name in names]
	digest = hashlib.sha256(json.dumps(rows, separators=(",", ":")).encode()).hexdigest()
	return json.dumps(names).encode().hex(), digest


# Read a single environment selector while retaining the ordinary initializer as fallback.
def environment_name(node: Form) -> str | None:
	name = None
	# Only an immutable Wove binding can select its initializer from the environment.
	for metadata in node.metadata:
		if metadata.tag != "@pragma":
			continue
		# Unknown pragmas remain opaque to this binding-specific check.
		for directive in metadata.operands:
			if not isinstance(directive, Form) or directive.tag != "env":
				continue
			operand, = form(directive, arity=1).operands
			# Environment names are nonempty strings without a native terminator or assignment delimiter.
			if node.tag != "let" or name is not None or not isinstance(operand, Atom) or not operand.quoted:
				raise SourceError(directive.line)
			if not operand.text or "\0" in operand.text or "=" in operand.text:
				raise SourceError(operand.line)
			# A source key must be valid Unicode before it can enter the native environment query.
			try:
				operand.text.encode("utf-8")
			except UnicodeEncodeError:
				raise SourceError(operand.line) from None
			name = operand.text
	return name


@dataclass
class CompileTimeEnvironment:
	values: dict[str, bytes] = field(repr=False)
	dependencies: dict[str, bytes | None] = field(default_factory=dict)

	# Copy the invocation's environment once, preserving explicitly empty and non-UTF-8 byte values.
	@classmethod
	def capture(cls):
		return cls({name: os.fsencode(value) for name, value in os.environ.items()})

	# Record presence separately from bytes so an empty value never selects the fallback.
	def read(self, name: str) -> bytes | None:
		value = self.values.get(name)
		self.dependencies[name] = value
		return value
