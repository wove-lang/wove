<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Exact integer operator operands

Issue [#1546](https://github.com/wove-lang/wove/issues/1546) explains existing
Source 24 failures below checked exact integer arithmetic and comparisons.
Reason 35, `scalar_operator_operand_type_mismatch`, is public
`operator.operand_type_mismatch`. The failing operand keeps its original byte
span. The explanation uses the existing captured builtin expected/actual
names and the checked direct parent's numeric operand requirement, including
when a comparison produces bool. The error-only sibling zip yields a
**one-based** `operand_index`; JSON also exposes `expected_type` and
`actual_type`. Human output uses the same owned message. There is no parameter,
binding or declaration evidence, type inference, resolver search or cast advice.

The independently frozen baseline uses actual master `fdd125a7`, with the
reviewed normal release honestly identified as `0.0.261202.0704-88a8281`.
Their source trees are identical. Nineteen programs capture 38 paired JSON
and human observations before adopting known operand facts. They cover first
and second operands, explicit and receiver syntax, arithmetic and comparisons,
checked arithmetic, division, unary steps and zero predicates, nested forms,
unsigned expectations and physical CRLF/UTF-8 paths. An imported body adds
paired views retaining the provider's original file and span. Six controls
keep the original resolution, arity, float, shift, explicit type-operand
equality and unproven call-result failures. Valid check-only views and a
native call returning 42 provide positive controls.

The public manifest has 53 cases, including ten production cc/bin failures that
preserve previous output and retained C bytes. Seven graph controls pin the
reason and unchanged primary coordinates independently of rendering. The
packet unit checks fifteen valid, malformed and unrelated contexts, copied
UTF-8/escaped paths and source ownership, absent excerpts, one-based ordinals,
canonical names, omitted foreign provenance, exact capacity and short buffers.
It is registered with the shared final-compiler `UNIT_PROGRAMS` rule.

The existing consumer audit executes every surviving generic Source 24 row
in native CLI manifests independently: 346 rows, of which 333 keep their
observations. Thirteen authored rows adopt the exact operand explanation in
argument/return, integer/lexical, iteration, wide-integer and literal suites;
each original row separately passes with the parent producer before adoption.
The header profile manifests use a different driver. A source-only inventory
of their 502 generic Source 24 records, using the existing Wove tokenizer,
finds only call/return/borrow/assignment/container parents and no eligible
integer operator parents. Both bridge origins and platform/feature conditions
remain unchanged. The library JSON consumer's generic errors belong to other
source codes. No header or library expectation changes, foreign-source parsing
or duplicate native header execution are needed.

The ordinary call-result control is subsequently adopted by #1704 using this
same reason and projector after retaining its already checked result facts.


Issue [#2781](https://github.com/wove-lang/wove/issues/2781) subsequently adds the
existing checked floating family to this same parent reader and owned type
transport. The dedicated floating suite retains the former float fallback
primary while adopting reason35; all other exclusions and precedence controls
remain unchanged.
