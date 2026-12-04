<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Array mutation operand diagnostics

Reason 56 explains the requested length of a completed truncate operation.
Remove indices reuse reason 36 through a separate direct-first branch; the
ordinary access helper's receiver/index links are unchanged. Both require the
original Source24 span, a copied u32 operand seed, the retained closed mismatch
and checked owning receiver. Neither element nor result type supplies that
expectation.

The 111 paired CLI programs cover both operation spellings, all 17 other
closed actual scalar types for each operation, generic/imported origins,
metadata, UTF8/CRLF, indexed/field receivers and six owner element
representations. Earlier arity, owner, permission, loan, result, literal,
operator and call errors keep their observations. Truncate remains a statement;
remove returns its exact element and cannot be discarded as a statement.
Wrong remove indices and valid-type loan conflicts retain their actual order.

Four accepted programs run with strict warnings and sanitizers. The source
probe lacks native lowering facts and preserves its original import-phase
error for native-owner graph rows; the public CLI independently proves their
length/index explanations. The 18-context packet checks the length reason's
fixed u32 contract, malformed contexts, stale evidence removal, ownership and
bounded writers, plus the distinct existing index message.
