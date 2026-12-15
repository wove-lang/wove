<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The bundled string fixtures use C17 for comparisons, ownership and extent
checks. The C23 ISO client exercises the standard duplication declarations.

`bounded.wove` uses the ordinary checked C-string model. Its three-byte input
has no terminator, so the adapter must append one before `strnlen` can safely
observe a larger bound. Embedded NUL is excluded by that existing contract.
The independent C expectation uses native `strlen` and `size_t`. The largest
bound comes from `SIZE_MAX`. The extensions profile runs the native comparison.
Linux ISO C17 keeps the hidden prototype failure from Clang and the exact
trailing Wove diagnostic at the required scalar alias.

Comparison tests retain only the specified sign of nonzero `memcmp` results.
The independent C control may be folded differently from the Wove call.

[Native erasure](ERASURE.md) uses the existing byte-loan contract for Linux
`explicit_bzero`, with guarded binary storage and a public C consumer.
