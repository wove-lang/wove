<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Array and aggregate consumer contracts

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the nine
complete consumers below on `860f647e88fc28293869371859bb7d0619622d0b`.

Thirty-six successful graphs pin generated C byte counts beside their native
checks. Four also retain opaque C prefixes. Replace these incidental snapshots
with the existing [emission frame](graph-emission-framing.md): preserve all three
authored file/span coordinates and require a complete nonempty payload with a
consistent byte extent. No foreign source is inspected. Keep all 83 cases in
order, all 48 native vectors and their flags/streams, and all 47 rejecting blocks
byte-for-byte, including related locations and exact authored spans. No fixture,
runner, capacity, compiler, native vector or feature condition changes.

The retained checks protect these distinct contracts:

- Standalone and array allocation defaults for imported nominal structs and both
  enum layouts; owning slot assignment, replacement and tracked cleanup.
- Whole-destination preservation after a failed copy, exact numeric prefixes,
  endpoint evaluation once in written order, disjoint sibling field loans and
  exact element/permission distinctions.
- Mutable field growth, spare capacity versus live bounds, ordered removal,
  recoverable reservation/append, returned owner transfer and vacant-row traps.
  Tracked native consumers preserve nested-row and conditional-return cleanup.
- Existing array prefix spellings through row ownership, views, fixed extents
  and value-parameter transfer. The four C-prefix snapshots do not establish
  those language behaviors; their existing native results remain.
- Boolean initialization, storage, typed loans, fallible allocation, growth and
  iteration; i32/f64/i64/f32 array ownership, stride and numeric conversions.
- Fixed record-array copies and indexed replacement, zero-extent initializer
  evaluation, nominal payload layout, nested shapes, scoped inline views and
  exact occupancy checks before later argument operands run.

Every alternate argv path and exact bounds/conversion/occupancy trap remains.
Negative cases retain nominal/extent/element distinctions, recursive-layout
rejection, immutable destinations, loan conflicts, moved ownership and syntax
errors. No complete materialized contracts are duplicates, so no cases are
removed or shared. The separate `module_arrays` consumer remains queued: its
large-repeat case has an explicit emission purpose and no native execution.
Establish that case's intended boundary before changing its oracle.

Both complete passes succeed. All 131 actual probe/native status and stream-hash
pairs match. All 96 within-run native workspace snapshots are unchanged, and 94
explicit fixture/support hashes remain exact. Reuse the existing qualified
emission-frame controls with the byte-identical shared graph runner; no duplicate
framing campaign or new checker is added.

Reuse stock helper SHA-256
`6728ffe2644488704a2f9b817c14b39870a54ab03a56a2a3aac51eae5a0705b4`,
from the original #2018 checks, with genuine producer
`wovec 0.0.261205.0045-53b1b91`, actual source
`53b1b91d917db481f0eb26d8e67491460bc5826d`, SHA-256
`1f61db2ffbd01efe0d57291a337b698ed7ded9caeac9df96745fb5eae36c1ce9`.
Retain the original complete attempt and later selected run at
`ecb421ae2998718e8d71a3d629690601f282d0d0`, whose compiled production/runtime/
support inputs equal that qualified source. Silent stock Make did not retain a
separate inner-helper argv/version receipt. This is the existing stock helper,
without a fresh-current or original-53b-normal-chain label.

All selected Wove fixtures and opaque native cleanup probes equal the previously
verified complete b9 merge-equivalent source tree. Current differences in the
compiled production/runtime/support families are documentation and three unused
address provider families. Original 6ea ordinary/tracked runtime objects retain
their producer and flags. No compiler, helper or runtime is rebuilt for this
batch, and no historical native campaign is repeated.

Both passes use the same Apple Clang, `-O1 -fno-inline-functions`, immutable
products, one serial driver, stock assertions and fresh native workspaces. The
owning-allocation and tracked-growth consumers use the tracked runtime; the
other seven consumers use the ordinary runtime. CPU includes waited children.

| Complete consumer | Cases | Native runs per pass | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: |
| `aggregate_alloc/cases.tsv` | 5 | 1 | 1.58 → 1.23 | 0.71 → 0.66 |
| `aggregate_alloc/owning.tsv` | 1 | 1 | 0.65 → 0.86 | 0.30 → 0.40 |
| `array_copy/cases.tsv` | 10 | 4 | 3.60 → 3.09 | 1.61 → 1.65 |
| `array_growth/cases.tsv` | 22 | 10 | 6.39 → 5.74 | 3.31 → 3.27 |
| `array_growth/tracked.tsv` | 4 | 4 | 3.23 → 2.45 | 1.36 → 1.25 |
| `array_prefix/cases.tsv` | 13 | 4 | 2.84 → 2.81 | 1.80 → 1.87 |
| `bool_arrays/cases.tsv` | 5 | 1 | 1.23 → 1.39 | 0.66 → 0.67 |
| `numeric_arrays/cases.tsv` | 7 | 10 | 3.32 → 2.57 | 1.52 → 1.41 |
| `fixed_record_arrays/cases.tsv` | 16 | 13 | 7.17 → 5.32 | 3.37 → 3.32 |
| Total | 83 | 48 | 30.00 → 25.47 | 14.66 → 14.50 |

Each pass retains 83 probes, 83 target observations, 36 native compile/links,
48 native executions and 36 native workspaces. These are observed costs, not
new launch-count assertions. Slower owning-allocation, Boolean and CPU
observations remain; no launch reduction or statistical speedup is claimed.
Native execution is Darwin arm64 only. Other array consumers and the repository
audit remain ongoing. Shared artifact-producer setup is outside this batch.
