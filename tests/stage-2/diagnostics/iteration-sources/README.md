<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Explicit iteration source forms

Part of #3063 under #826 and the real AoC feedback in #3057.

These dedicated presentation contracts keep exact JSON and human diagnostics
for both `check` and `format`. The terminal `read_iteration_source` guard
accepts a range, explicit shared or mutable borrow, or move. It has not resolved
the rejected source's name or type. A bare borrowed formal, a bare unresolved
source and a whole call form retain their original Source24 primary spans
while gaining the source-form reason and supported-form help.

The malformed binder control fails earlier in the source scanner. An explicit
borrow reaches storage-name resolution, and a malformed range keeps its own
unclassified rejection. Their existing codes, reasons, messages and precedence
remain exact. No accepted iteration, type, coercion or ownership rule changes.

The relocated stock host recipe selects a deliberately unformatted clean file
before each failing source. All selected files, open descriptors and previous
output bytes survive failure, with no format temporary publication. The
`&items` reborrow counterpart checks, formats, builds and returns 70 natively.
Existing `for/cases.tsv`, consuming/tracked and range diagnostic suites retain
range, shared, mutable, consuming and ownership/type controls.
