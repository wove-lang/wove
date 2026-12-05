<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Control-flow graph consumer contracts

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
five complete manifests below on
`860f647e88fc28293869371859bb7d0619622d0b`.

Eighteen successful graphs freeze generated C byte counts beside their native
behavior checks. Replace those incidental widths with the existing
[emission-frame record](graph-emission-framing.md): preserve all three original
file/span coordinates and require a complete nonempty payload whose actual byte
extent agrees with its frame. No C source is inspected. Keep all 55 cases in
order, all 24 native executions, their flags and exact output, and all 37
rejection blocks byte-for-byte, including related locations and authored spans.
No fixture, compiler, runner, capacity, native vector or feature condition changes.

The retained native contracts cover:

- Range bounds captured once in order, half-open/empty/reversed ranges, continue
  advancement, relative iterator positions and early loan release.
- Shared and exclusive views, named mutable windows, record/fixed-array item
  storage and reborrows, scalar consumption and the exact unfilled-row trap.
- Consuming batch order and cleanup on continue, break, early return and moved
  return values, through the unchanged tracked native consumer.
- Nested loop exits and condition restart, a match break targeting its loop,
  and a live native owner on the break path versus consumption on return.
- Selected value-if and match arms, exact nominal/enum/payload identity, fresh
  owner transfer, mutually exclusive native moves, nested record/array reads,
  opcode dispatch and the signed minimum.

Keep the two exact slice-bounds traps and every alternate argv path. Negative
cases retain borrow conflicts, moved-source/use provenance, immutable bindings,
scope, exact widths, duplicate names/patterns, required fallbacks and arm result
types. Complete materialized contracts are distinct; no cases are removed or
shared. Exact C lengths do not establish any of these contracts.

Both full passes succeed. Every actual probe/native status and stream hash is
identical across the pair. All 48 within-run native workspace snapshots are
unchanged, and all 62 explicit fixture/support input hashes are retained. The
shared graph runner is byte-identical to the already qualified framing consumer;
its existing transport-control receipt is reused without repeating that campaign.

Reuse the existing stock `source_scan`, SHA-256
`6728ffe2644488704a2f9b817c14b39870a54ab03a56a2a3aac51eae5a0705b4`,
from #2018 checks. Its genuine producer is
`wovec 0.0.261205.0045-53b1b91`, actual source
`53b1b91d917db481f0eb26d8e67491460bc5826d`, SHA-256
`1f61db2ffbd01efe0d57291a337b698ed7ded9caeac9df96745fb5eae36c1ce9`.
The retained original complete attempt at 5db and later selected run at
`ecb421ae2998718e8d71a3d629690601f282d0d0` have identical compiled production,
runtime and support inputs to that qualified source. Silent stock Make did not
retain a separate inner-helper argv/version receipt. This is the existing helper
from those checks, not a newly rebuilt current or original-53b-chain executable.

Current differences in those source families are documentation and the three
address provider families unused by these explicit supplied graphs. Selected Wove
inputs, stdio provider, runtime, tracked cleanup probe and read-only data are
unchanged. The prior independently verified complete archive/tree equality to
merged b9 supplies the source comparison. The original 6ea runtime objects
retain their producer/flags. No compiler, helper or runtime is built for this batch.

Both passes use the same Apple Clang, `-O1 -fno-inline-functions`, immutable
products, stock assertions, one serial driver and fresh native workspaces.
Ordinary language consumers use the ordinary runtime; the consuming cleanup
consumer uses the tracked runtime. CPU includes waited children.

| Complete consumer | Cases | Native runs per pass | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: |
| `for/cases.tsv` | 24 | 10 | 7.78 → 5.77 | 3.65 → 3.56 |
| `for/consuming/tracked.tsv` | 1 | 1 | 0.73 → 0.43 | 0.31 → 0.31 |
| `while/exits.tsv` | 9 | 3 | 2.24 → 1.86 | 1.22 → 1.16 |
| `value_if/cases.tsv` | 8 | 6 | 3.88 → 2.05 | 1.56 → 1.42 |
| `matches/cases.tsv` | 13 | 4 | 3.60 → 2.10 | 1.71 → 1.63 |
| Total | 55 | 24 | 18.22 → 12.21 | 8.46 → 8.09 |

Each pass retains 55 probes, 55 target observations, 18 native compile/links,
24 native executions and 18 native workspaces. These are observed costs, not
new launch-count assertions. No launch reduction or statistical speedup is
claimed; adjacent local runs include cache and scheduling variability. Native
execution is Darwin arm64 only. The repository audit remains ongoing, and the
separate generic-consumer delivery is outside this batch.
