<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generic owned-array fields

Concrete and generic companions check the same values through a single owned
field, mixed fixed/owned fields, owning record elements, imported concrete
generic elements, and a type argument that is itself an array owner. Additional
controls substitute bool, u64, f64 and a native integer alias, preserve optional
array presence, grow storage, return owners through helpers and leave payloads
unextracted on early return.

`partial.wove` extracts a field, refills it, then transfers its parent. The
existing rule requiring all descendants before a whole-parent move is retained.
Mixed fixed-slot moves use mutable storage, following the ordinary fixed-array
rules. Rejections cover copies, moved values, live block-duration loans,
immutable fields, nominal element and specialization mismatches, argument kinds
and an infinite inline layout.

The exact ledgers pair each original descriptor with its backing and require
the declared recursive destruction order once each. Native execution and the
ledgers use O3, strict warnings, ASan and UBSan. No emitted C spelling is an
oracle. Existing `owned_records`, `optional-array-fields`, `owning-enum-storage`
and `generic-native-integers` catalogs retain their broader concrete contracts.

`fixed-arguments.wove` substitutes complete fixed-array types for the mixed
container's generic arguments, then forwards its owning fixed field through a
generic helper before extracting the same children. It reuses `mixed.probe.c`
and its exact original allocation/destruction contract.

Run `make test-native/generic-owned-fields/cases.tsv test-native-generic-owned-fields-ledgers`.
This focused support leaves the broader composition audit in #1357 open.
