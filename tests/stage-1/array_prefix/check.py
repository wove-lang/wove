# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Keep the Seed's adopted array prefix grammar identical to canonical syntax."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "stage-1"))
from syntax import Atom, Form, SourceError, parse


# Compare canonical nodes at every existing operand position without widening type semantics.
def main() -> None:
	pairs = [
		("[]u8", "([] u8)"), ("[]Header", "([] Header)"),
		("[][]u8", "([] ([] u8))"), ("[]([] u32)", "([] ([] u32))"),
		("[](& u32)", "([] (& u32))"), ("[][](& u32)", "([] ([] (& u32)))"),
		("[]([] (& u32))", "([] ([] (& u32)))"),
		("(& []u8)", "(& ([] u8))"), ("(mut [][]Header)", "(mut ([] ([] Header)))"),
		("([] []u8 4u32)", "([] ([] u8) 4u32)"),
		("[](specialize Box []T)", "([] (specialize Box ([] T)))"),
	]
	contexts = [
		"(let value TYPE)", "(struct S (fields (items TYPE)))",
		"(fn f (params (bytes TYPE)) (returns TYPE) (body (return bytes)))",
		"(fn f (params) (returns i32) (body (let bytes ([]:alloc TYPE 0u32)) (return 0i32)))",
		"(fn f (params) (returns i32) (body (let bytes (optional:none TYPE)) (return foo[(bar.add 20u32)])))",
	]
	# Only type spellings change; metadata and literals remain byte-for-byte identical data.
	for prefix, canonical in pairs:
		for context in contexts:
			source = '(module m (:example []u8 [](& u32) "[][]u8") ' + context + ')'
			assert parse(source.replace('TYPE', prefix)) == parse(source.replace('TYPE', canonical)), (prefix, context)
	# A parenthesized element retains its line while wrappers retain the opening prefix line.
	module = parse('(module m\n (let value [](\n & u32)))')
	value = module.operands[0].operands[0]
	assert isinstance(value, Form) and value.tag == '[]' and value.line == 2
	assert value.operands[0].operands == (Atom('u32', 3),)
	# An empty index and a malformed shorthand head remain parser errors.
	for source in ['(module m ([]u8 x))', '(module m (fn f (params) (returns i32) (body (return foo[]))))']:
		try:
			parse(source)
		except SourceError:
			continue
		raise AssertionError(source)
	print(f"Seed array prefix controls: {len(pairs) * len(contexts)} canonical pairs")


# The script is an explicit Seed syntax test, independent of general native test tooling.
if __name__ == '__main__':
	main()
