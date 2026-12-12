<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native count domains

Run `make test-native/count-domains/cases.tsv` with the shared final compiler.
The existing native runner stages each case independently and links its native
consumer through the public CLI.

Runtime controls preserve original pointers, counts, native errors and results
across valid, zero, negative and oversized requests, including native 128-bit
counts. Two arrays share one original count decision; an observable count
expression runs once. Native state is shared across generated translation units.
Original-zero and unconditional null policies retain their separate behavior.
Short in-domain arrays and disallowed nulls trap before an observable native
consumer runs. Builds use O3, strict C17 warnings, ASan and UBSan.

Declaration rejections protect exact authored spans for incomplete or repeated
intervals, unknown formals/constants, unsupported endpoint forms, runtime
expression bounds, count references, spare relations and conflicting absence
promises. An unconsumed scalar domain cannot disappear from semantic identity.
The build-path unknown-bound control preserves a previously published program.
