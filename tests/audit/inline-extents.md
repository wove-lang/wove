<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Inline field and native extent consumer build reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete native `extents.tsv`, `inline-extents/cases.tsv`,
`inline-fields/cases.tsv` and `inline-fields/scalar.tsv` consumers at
`b59e36cf0a959c597f5e6ee22f740b2adfcdd56c`.

Five groups share identical materialized input bytes, compiler argv, output
target and build expectations. Keep each group's first run and move its remaining
vectors into the existing runner's `phases.runs` support:

| Retained publication | Additional runs |
| --- | --- |
| `inout-array-retry` | Negative, oversized and wide oversized array extents |
| `extent-maximum-read` | Inline extent store overrun |
| `inline-native-store-overrun` | Native character field negative load |
| `inline-byte-store-overrun` | Byte field negative load |
| `inline-scalar-default` | Scalar field negative read and store overrun |

The legacy retry row's omitted optional cells have the same defaults as the
explicit cells of its three trap rows. Qualify those effective settings rather
than treating the spelling difference as a separate build contract. Character
and byte groups retain their distinct provider inputs and native flags.

All 41 runtime contracts retain their original labels, argv, status, exact
streams and authored spans. The selected vectors keep their order within each
group. Scalar traps move next to the retained default scalar run; other rows keep
their relative order and bytes. Every vector still starts a fresh process.
Authored Wove uses local records/arrays and argument-count selectors, with no
persistent file path supplied to these shared vectors. All 82 observed runtime
workspace snapshots preserve path bytes, modes and identities. Native source was
not parsed to infer compatibility.

All unrelated rows remain byte-identical. This retains native exchange and
evaluation-order checks, retry/count restoration, surrounding record sentinels,
signed and unsigned character settings, scalar widths, private and cross-header
aliases, C11/C17/C23 distinctions, profiles, minimum/maximum capacity cases,
selected-dependency behavior, ownership/nominal/escape/overlap rejections and the
genuine native const-write failure. No fixture, runner, product or flag changes.

Both complete four-consumer passes succeeded on Darwin arm64 using the same
existing final compiler `wovec 0.0.261204.2109-ef43cca`, produced from
`ef43ccabfe5e3912f2b27f11ec6840e24e984d40`, with SHA-256
`5cbf2f0280b6e2bb60a4504552d8e796aff19ba68af1721ac5eb0eddf2379451`.
This genuine normal release product includes the reviewed native include repair;
its actual source/version/hash are retained. No parent compiler build or Linux
native execution is claimed.

Measurements use the same Apple Clang, transparent native-tool observer, stock
consumer, program flags and jobs, with fresh isolated projects and no reused
project cache between passes. Only the described runtime vectors share a
publication.

| Complete consumer | Compiler / project setups before → after | Program executions | Clang before → after | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| `extents.tsv` | 13 → 10 | 6 → 6 | 38 → 23 | 8.81 → 3.24 | 5.01 → 2.66 |
| `inline-extents/cases.tsv` | 21 → 20 | 13 → 13 | 75 → 70 | 15.55 → 14.04 | 12.08 → 11.13 |
| `inline-fields/cases.tsv` | 16 → 14 | 10 → 10 | 57 → 47 | 9.47 → 8.55 | 7.01 → 6.01 |
| `inline-fields/scalar.tsv` | 19 → 17 | 12 → 12 | 87 → 75 | 17.28 → 17.31 | 13.45 → 11.76 |
| Total | 69 → 61 | 41 → 41 | 257 → 215 | 51.11 → 43.14 | 37.54 → 31.56 |

Target observations fall from 69 to 61, syntax/AST observations from 23 to 18,
object compiles from 124 to 103 and links from 41 to 33. Installed compiler copies
remain four. Launch counts describe observed work rather than new assertions.
Timings are one observed pair; the slower scalar wall observation is retained.
This completes these four consumers, not the remaining native interop inventory
or repository audit.
