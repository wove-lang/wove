<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Fixed-array generic arguments

Concrete and generic helpers retain the same complete fixed-array type through
parameters, returned values, forwarding and generic fields. Runtime controls
distinguish element types and extents, preserve independent copies, add a nested
fixed layer and a zero extent, and retain imported nominal identity beside a
same-spelled local type. Exact negative observations cover element, extent and
nominal mismatches, use after move and a named child loan blocking its parent's
transfer.

The owning maintenance variation lives beside the existing mixed-storage
allocator probe in `generic-owned-fields/fixed-arguments.wove`. Its ordinary
native case and the existing exact ledger runner retain the original mixed
container's backing, allocation and recursive destruction contract. All positive
cases use O3, strict warnings, ASan and UBSan.

Run `make test-native/generic-fixed-arguments/cases.tsv
test-native/generic-owned-fields/cases.tsv
test-native-generic-owned-fields-ledgers`.

These controls resolve the fixed-array argument gap in #2002. The broader
composition audit #1357 remains open; its existing enum, optional, callable,
native and provenance catalogs supply their own behavioral and lifetime rules.
