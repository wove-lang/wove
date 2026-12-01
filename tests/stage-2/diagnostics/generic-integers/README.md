<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generic integer argument diagnostics

Issue [#1387](https://github.com/wove-lang/wove/issues/1387) retains the exact
literal facts already established by `normalize_generic_i32`. Reasons 28/29
travel through the existing record and function specialization results into
the owned packet. Their canonical required type is i32, with exact decimal
bounds `-2147483648` through `2147483647` for complete out-of-range values.
Malformed spelling publishes the required type without a parsed value or
range claim. No new syntax, evaluator, key normalization or generic feature
is introduced.

The independently frozen baseline uses the completed parent tree at
`86f7052384495a9cfc68fdf9a014fb3c96dcb00d`. It contains 125 programs in both
output modes: 62 identified failures and 63 accepted or unchanged controls.
Decimal, hexadecimal and binary endpoints and adjacent failures appear in
both explicit and suffixed forms, through records and functions. Malformed
digits, separators, 1024-digit magnitudes and a trailing malformed byte test
the established distinction between spelling and range. Wrong kind, type,
arity, unknown/absent suffix, operation, character, float and extent controls
retain the original code, primary span, rejection order and output.

The public CLI manifest contains 267 rows: 250 paired check outcomes, twelve
cc/bin failure variants protecting previous outputs, and five accepted native
endpoint/forwarding programs returning 42. The existing radix regression and
the earlier integer manifest adopt two JSON expectations and one paired human
expectation. The existing integer graph case adopts the same facts. Other
structured/numeric consumers retain their protocols and primary facts.

Ten new graph cases assert reason, type, original primary coordinates and
formal-declaration evidence, including imported aliases and requests inside
selected generic clones. Provider fixtures contain UTF-8 and physical CRLF.
The formal declaration comes directly from the known defining scope at the
rejecting check; it is never resolved or parsed by a renderer. Both output
modes label the whole formal `required integer type declared here`.

The existing integer packet utility adds eight scenarios. It overwrites and
releases primary and provider source/path buffers before both renderers run.
They cover full range/spelling facts, a known path with unavailable source,
missing path/file identity, reversed/outside spans, and invalid required type.
Invalid optional evidence is omitted. Exact-capacity and one-byte-short JSON
buffers also include the related declaration.

The change appends a 12-byte logical `SourceLocation` to `EntryRead` and
`GraphSignatures`, and 20 logical bytes (reason, canonical type and location)
to `SpecializationKey`, `SpecializationRead` and `FunctionExpansion`.
Containing records inherit these costs. No scanner token, constant cache,
layout row or diagnostic context grows. Failure capture uses the formal node
and defining scope already available; accepted identity calculation and
resolver work are unchanged.
