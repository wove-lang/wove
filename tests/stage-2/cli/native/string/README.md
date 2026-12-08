<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The existing string header group owns both provider origins and all C/profile
contexts. Its profile cases build one executable for normal comparisons and
both byte-extent traps. Move and loan diagnostics remain source checks in
the same context. No additional header group or shard is needed.

`bounded.wove` uses the ordinary checked C-string model: its three-byte input
has no terminator, so the adapter must append one before `strnlen` can safely
observe a larger bound. Embedded NUL is excluded by that existing contract.
The independent C expectation uses native `strlen` and `size_t`; the largest
bound comes from `SIZE_MAX`. The optional declaration query selects the runtime
case when `strnlen` is visible. Otherwise the unchanged oracle's native
prototype assertion fails in Clang while observing the required scalar alias;
the fixture retains that Clang error and the exact trailing Wove tool span.

Comparison tests retain only the specified sign of nonzero `memcmp` results.
The independent C control may be folded differently from the Wove call.

[Native erasure](ERASURE.md) uses the existing byte-loan contract for Linux
`explicit_bzero`, with guarded binary storage and a public C consumer.
