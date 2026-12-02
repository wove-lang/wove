<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Proven array index types

Issue [#1565](https://github.com/wove-lang/wove/issues/1565) explains only an
existing builtin mismatch at the actual subscript of a completed supported
array load/store row. Reason 36, `array_index_type_mismatch`, is public
`array.index_type_mismatch`. Source 24 and the authored operand's byte span
stay unchanged. The captured expected type must be exact builtin u32; the
actual type must be a different closed builtin scalar. The checked receiver's
next sibling identifies the index, independently of any stored value.

The existing two-type facts use index zero and no parameter identity. JSON
exposes `expected_type` and `actual_type` without inventing an ordinal,
parameter, declaration or cast advice. Both renderers use one owned message.
No accepted index rule, lookup, type check, ownership or lowering changes.
Unsupported pending/projected rows, native/nominal identities, ranges,
growth/allocation lengths and operator-result indices without retained
mismatch facts remain outside this slice. An erroneous operator inside the
index keeps its separate `operator.operand_type_mismatch` explanation.

The independently frozen baseline uses actual master `93c43796` and the
reviewed normal release honestly identified as `0.0.261202.0738-f73cbd0`.
Their compiler/runtime/provider inputs match; only test/CI/Make scheduling
files differ. Thirty-six programs retain 72 paired JSON/human observations
before explicitly adopting known subscript facts. They cover canonical,
bracket, receiver and nested forms, heap/fixed reads and stores, local and
parameter reads, imported and specialized generic bodies, physical CRLF/UTF-8
paths, integer/bool/float actual types, admitted u32 controls and earlier
arity/resolution/move/loan failures. A wrong store value whose expected type
is also u32 proves that type equality alone cannot identify an index failure.
Native aliases and nominal indices retain their distinct existing failures.
Store-value controls separately adopt [#1595](https://github.com/wove-lang/wove/issues/1595)
without acquiring an index reason or changing their code/span contracts.

The public manifest has 88 cases, including fourteen production cc/bin
failures that preserve previous output and retained C, plus two native calls
returning 42. Twelve graph controls pin the checked reason and original span
independently of rendering. The shared final-compiler packet unit covers
fifteen valid/malformed/unrelated contexts, copied UTF-8/escaped paths and
source ownership, absent excerpts, missing/equal/unknown types, rejected
ordinals and parameter identities, omitted false provenance and exact/short
writer capacities.

The native CLI consumer audit executes all 349 surviving generic Source 24
rows independently; all retain their existing observations. External header
profile manifests use their own schema. A source-only inventory of their
558 generic records uses the existing Wove tokenizer, without native header
execution or C parsing. Of 36 setter records, 32 fail at stored values and
four at receivers; none identify a subscript failure. The other records have
borrow/call/return/assignment/binding parents. No existing public diagnostic
expectation is regenerated. One old bracket-test description is corrected
from i32 to u32 to match its unchanged fixture, rejecting span and admission
rule; its executable contract stays intact.
