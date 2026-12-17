<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native collection providers

The existing native-header runner checks bundled `<stdlib.h>` and equivalent
user-header declarations in C11/C17/C23 and all four normal feature profiles,
using four context shards. Each executable uses O3, strict warnings, ASan and
UBSan. Generic qsort sorts the original builtin subview with untouched outer
sentinels and duplicate values; a distinct native integer alias protects generic
parity. Binary search uses an i64 key over i32 elements and checks only opaque
present/absent state. Zero-count calls keep valid nonempty base storage, pass the
original zero width and abort if a comparator is invoked. A found result retains
only the base lender; the key can change after the call, while base mutation
waits until result bindings leave scope.

The stock native admission manifest retains separate qsort count/width and
bsearch width traps, exact source spans, readonly qsort refusal, a live-result
base-loan conflict and rejection of opaque result indexing. It does not assert
private generated names or source sizes. Provider activation changes only the
stdlib declarations and their documentation; language support belongs to the
lower stack layer. Raw counts, widths, pointers and comparators remain explicit.

The C17 extensions profile exercises both origins of `qsort_r` in the
target's native operand order. The comparator updates a signed counter
in the original context and uses its sign to select direction. The test
checks that the comparator ran without prescribing a comparison count.
The project overlap case rejects a context borrowed from the sorted range.
