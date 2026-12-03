<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native pointer owners in arrays

The portable user bridge allocates real resources and records each original
pointer, identity and destruction count. Reads and mutations verify the native
pointer; invalid or repeated destruction aborts. The normal-success exit audit
requires every allocation to have been destroyed exactly once. The authored C
implementation gives every generated translation unit the same ledger storage. Pointer typedefs
and distinct nominal declarations share the same C representation without
sharing Wove identity.

Heap/fixed controls exercise vacant slots, initialized nulls, replacement,
exchange, removal, reservation/growth, moves, partial cleanup, nested storage,
early return and loop exit. Indexed loans include shared and exclusive helper
calls, dependent descriptors and once-evaluated initialization indices. The
bundled `File` control performs real stream I/O and checks that all four native
descriptors are closed after their Wove owners leave scope.

Source rejections cover copying, direct indexed heap-element moves (use removal),
wrong nominal identity, repeated owners,
immutable mutation, overlapping argument loans and live dependent descriptors.
Existing unsupported owning fixed-array references/default allocation and
fallible owning allocation stay explicit boundaries. Runtime controls distinguish
vacancy, moved fixed slots, initialized nulls and already initialized native
output slots. Fatal guard cases do not install the normal-success exit audit.

Native value, lifecycle and artifact checks run through the final release
compiler in C11/C17/C23, with selected O3 AddressSanitizer/UndefinedBehaviorSanitizer
and Thin/full LTO controls. No generated C spelling or macro expansion is parsed
by the assertions.

Run `make test-native/native-owner-arrays/cases.tsv`.
