<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Scoped native record fields

Run `make test-native/scoped-native-fields/cases.tsv` with the shared final
compiler. The existing native runner stages each case independently.

The runtime cases preserve original pointers and values through raw native
heap/fixed arrays, scalar and pointer member assignment, nested native members,
readonly helpers and a pointer copied beyond its containing record's block.
They compile at O3 with strict C17 warnings, ASan and UBSan. The nested native
consumer observes the actual C value without dereferencing a pointer.

Rejections retain exact authored primary spans, diagnostic framing and useful
loan reasons. They cover assignment and nested lifetime escape, mutation of
captured lenders, ambiguous cursor windows, unknown native producers, positive
default allocation and malformed or incompatible field roles. The build-path
escape also preserves a previously published executable.

These tests grant no raw pointee bounds, writable access or native ABI
verification beyond compiling and executing the declared native contract.
