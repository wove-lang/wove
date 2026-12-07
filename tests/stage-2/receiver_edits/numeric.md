<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The numeric source-edit unit uses the existing checked graph API, then applies
the staged original-coordinate edits through the formatter's edit writer.
Exact byte comparison is intentional here: it protects raw metadata, literal
spellings, operand order and untouched gaps before normal layout formatting.
The comparison returns bool while its receiver remains u32; the conversion
retains both its i64 source and u32 destination. A mutable parameter remains a
place through the unary edit.

Preserve and already requested forms are byte-idempotent. Non-bare operands,
chains and nonnumeric receivers remain unchanged. Generic definition rewrites
are unavailable even when instantiated: an earlier eligible edit must not
escape alongside the unavailable site. Short edit tables and replacement
buffers likewise leave every destination sentinel untouched.

Run with `make test-stage-2-numeric-receiver-edits`.
