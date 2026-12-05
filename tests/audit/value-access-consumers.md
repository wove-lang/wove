<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Value construction and access consumers

Part of [#1911](https://github.com/wove-lang/wove/issues/1911) and
[#1727](https://github.com/wove-lang/wove/issues/1727). Examined the three complete
consumers below on `bf474cae16c561a471e320cadd7fac6b9dbb0a2d`.

Seven successful rows pin incidental generated-C byte lengths. Use the existing
complete emission frame instead, retaining each authored file/start/end tuple.
The stock reader validates the complete opaque byte extent before the unchanged
native consumer compiles and runs it. No generated-C payload is inspected,
parsed or reconstructed.

Keep all 20 cases, seven native executions and 13 complete Wove rejection blocks.
Every fixture byte, file identity, mode, scratch/output capacity, compiler flag,
native vector, exact stream and authored diagnostic span remains. The runner and
its frame/native/asset transport are unchanged; no new oracle or framework is
introduced.

| Consumer | Retained observable behavior | Rejections preserved |
| --- | --- | --- |
| `constructors/cases.tsv` | Imported type identity despite a same-named value; empty constructor forms; authored initializer order; moving owned bytes into a record and reading them; native result 42 | Unavailable constructor type and unknown field, including exact source spans |
| `scalar_refs/cases.tsv` | Projected scalar writes, preservation of an earlier value argument across later mutation, queue state and values; octal output unchanged after invalid fields and updated after success; both native results 42 | Exact pointee type, immutable storage, explicit borrow, write type, later read and reborrow conflicts |
| `field_paths/cases.tsv` | Nested canonical reads and array borrows; projected assignment, ownership transfer/replacement and specialization; scalar and array receiver forms, evaluation count and short-circuiting; four native results 42 | Missing intermediate/final fields, receiver errors and invalid operation chaining |

Both complete passes succeed. All 27 probe/native status and full-stream hash
pairs match, all 14 within-run native publication snapshots are unchanged, and
all 25 explicit fixture/support hashes remain exact. Source/protocol assertions
and genuine diagnostic spans are retained; no case is removed.

Reuse current ordinary SourceProbe SHA-256
`df60ce34901e070a2a09a1cc017c8d36df00e861593e070d7a3002bc0559fca0`,
actual producing source `3e9a210af40c8a9c66402202dfc2fec3c8b01b9c`. Its complete
path/blob/mode tree equals the actual publication base independently. The normal
Make command echo retains public jobs 1, clear-cflags and explicit fixture C11,
O1, no-inline, GNU and Darwin flags. Its genuine builder is
`wovec 0.0.261205.1309-bc4ccfb`, actual source
`bc4ccfb74cc6d17d29e33f5d376e97e9ef7522ff`, SHA-256
`4ac2ed1049ce0550d884e142fc64defb84f9ee7a987bcdab1ddcb6e67afecfc1`.
The helper has no version-interface or embedded-version claim.

Reuse ordinary runtime SHA-256
`8be782ffce77ccd12d826b7cefceeebf4b963ca117214da351a17977f342b494`.
Its actual current recipe uses O1/no-inline with no explicit standard option or
Wall/Extra flags. This runtime context is separate from the helper's deliberate
fixture C11 flags. Both products are copied, verified and protected in assigned
build storage; no compiler/helper/runtime build or historical campaign is run.

Both passes use the same Apple Clang and immutable products, native consumer
`-std=c11 -O1 -fno-inline-functions`, unchanged fixture flags, serial stock driver
and fresh native workspaces. Native execution is Darwin arm64 only. Wall and CPU
are one observation each, including waited children and evidence collection;
normal host caches are not reset. No launch reduction or statistical speedup is
claimed.

| Complete consumer | Cases | Native runs per pass | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: |
| `constructors/cases.tsv` | 3 | 1 | 0.68 → 0.30 | 0.21 → 0.20 |
| `scalar_refs/cases.tsv` | 8 | 2 | 0.90 → 0.59 | 0.45 → 0.45 |
| `field_paths/cases.tsv` | 9 | 4 | 1.52 → 1.04 | 0.72 → 0.72 |
| Total | 20 | 7 | 3.11 → 1.93 | 1.38 → 1.36 |

Each pass retains 20 probes, seven driver-observed native compiles, seven native
runs and seven isolated native workspaces. Helper-internal toolchain children
are outside these driver counts. These counts describe the observations and are
not new expectations. Other cohorts and the repository audit remain ongoing.
