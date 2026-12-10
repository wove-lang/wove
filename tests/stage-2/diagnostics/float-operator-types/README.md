<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Floating operator operand types

[#2781](https://github.com/wove-lang/wove/issues/2781) extends the existing
`operator.operand_type_mismatch` explanation to the checked floating operator
family. Source24, the original failed operand and its one-based index stay the
same. Expected and actual names use the existing closed owned scalar transport;
there is no new reason, schema, native type comparison or renderer lookup.

The shared parent reader uses the existing float opcode decoder for every
supported language width, then retains its existing result/arity/type-proof
checks. Comparisons keep a Boolean result and a floating operand requirement.
Already-admitted ordinary direct and callable result proofs reuse this reader.
Native calls, nominal/owning values, shifts and conversions keep their paths.

Exact public and supplied-graph cases cover current canonical, inferred,
receiver and unary head-chain forms; arithmetic, comparison and unary/first
operands; all float widths; imported bodies; and physical UTF-8/CRLF positions.
Earlier unresolved, moved and borrowed-owner failures retain their original
bytes and cause. A failed ordinary build preserves prior output. Two matching
repairs execute with strict warnings, ASan and UBSan and return 42; the effectful
repair evaluates its call once. Wide-width rejecting checks do not assert that
every target supports native execution of each floating format.

The existing operator packet root calls an all-width parent-contract helper and
checks three owned float packets with the existing overwrite/release and
exact/short/zero-capacity machinery. Existing integer/Boolean diagnostics,
short-circuit execution, result-before-inner-call precedence, malformed facts,
unavailable excerpts, warnings and argv namespace controls remain intact.

The four complete original owning manifests retain 365 outcomes: 359 stay
byte-identical and only the three known float families gain six exact JSON/human
explanations. Their three existing supplied graphs change only context 0 to 35.
The targeted transitive audit keeps earlier assignment and excluded conversion
consumers unchanged. Header/profile native parameter/result/overlap cases and
library errors in other source namespaces require no expectation edits.
