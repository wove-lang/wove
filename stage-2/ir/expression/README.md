<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Expression operations

A checked row carries an `ExpressionKind`. Use `Simple` for an `Operation`
without operands. Arithmetic, division, comparison, bit operations, counts
and floating operations carry their exact input types and operation variants.
Comparison inputs distinguish an explicit type operand, a pair and an implicit
zero. Deferred array and optional reads carry their selected operation until
the operand is resolved.

Match the family to read its payload. Use `is_operation` for a simple operation
and `same_operation` when the whole selection must agree, including operands.
Keep type identities and source indices in their own fields.

Run `make test-expression-kinds test-expression-kind-operations` to check
source selection, operand facts and native behavior.
