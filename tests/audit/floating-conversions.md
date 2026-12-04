<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Floating conversion consumer build reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined
`half/supported.tsv`, `extended/supported.tsv`, `quad/supported.tsv` and
`int128/float-half.tsv` under `tests/stage-2/cli/native` at
`0f8a8ed36a799706819a2b8772c5fd994a9ec812`.

Each group repeatedly builds identical materialized inputs and flags for
different runtime arguments. Reuse its first publication through existing
`phases.runs`, retaining every original label, argv, exit and exact stream/span.
Keep both independent positive default/C17 controls for each scalar format and
all strict `-O3` native int128 flags. Every unrelated row stays byte-identical.
No product, runner, fixture-source, feature gate or flag changes.

Binary16's three overflow vectors share one trap program. The int128/binary16
value and signed/unsigned overflow vectors share one native program. Each run
remains a fresh process. Authored Wove uses argument counts, arithmetic and
scalar native calls without a persistent path. All 16 before/after runtime
workspace snapshots preserve observed bytes, modes and identities; the native
header remains opaque.

The extended and quad groups each share their five pure Wove arithmetic traps.
Those trap modules have no imports, bridges or user calls, and all their process
state starts afresh. Exact full-manifest runtime/build maps and ordering match
before and after. Their two positive controls remain separate. These formats
are unavailable on the execution host, so their qualification is source-only:
each manifest has seven original/revised runtime vectors, and no native timing
or launch saving is claimed for them.

The unchanged controllers use structured Clang numeric facts. This host reports
binary16 mantissa 11, int128 size 16, long-double mantissa 53 and float128 size 0.
Thus only the binary16 and int128/binary16 selections execute. Extended still
requires long-double mantissa 64; quad still requires mantissa 113 or a positive
float128 size. The ordinary C23 control links and runs, while the existing wide
probe fails to link because this target lacks 256-bit integers. Leave
`int256/float-half.tsv` unchanged and queued for native workspace-state evidence.
No target capability or native compatibility is inferred from foreign source.

Both complete active-consumer passes succeed with the same existing genuine
`wovec 0.0.261204.2212-77eef58`, actual source
`77eef582250fea35882a24c0034de763846dcc79`, SHA-256
`de7a2d723ee7a176cee87c4baf5cac95aa87ab0e05b2681dcc0dd35359fd3441`.
Its complete input tree equals merged a5b2ab982. This is actual producer
attribution, not a 0f compiler-input equivalence claim. Reuse the qualified
release without a parent build. Numeric facts and the existing C23 control/wide
gate are observed once outside the paired group costs.

Use the same Apple Clang, authored flags/jobs, stock consumer and transparent
native observer with fresh isolated projects and no reused project cache between
passes. Only the described runtime vectors share their publication.

| Complete active consumer | Compiler / project setups before → after | Program executions | Clang before → after | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| Binary16 supported | 5 → 3 | 5 → 5 | 25 → 15 | 5.03 → 3.87 | 3.72 → 2.26 |
| Int128/binary16 | 3 → 1 | 3 → 3 | 15 → 5 | 3.94 → 1.96 | 2.78 → 1.00 |
| Total | 8 → 4 | 8 → 8 | 40 → 20 | 8.97 → 5.84 | 6.49 → 3.26 |

Target and syntax/AST observations each fall from eight to four, objects from
sixteen to eight and links from eight to four. Installed compiler copies remain
two. Launch counts describe observed work, not new test assertions. Timings are
one observed pair on Darwin arm64. Linux native execution is not claimed.

Across all four changed manifests, 22 declared runtime vectors remain exact;
only eight execute here. The inactive pure-trap groups describe eight further
builds that supported hosts can reuse, without claiming their execution or
measured saving. Unavailable, unsupported, other cross-format and broader numeric
consumers remain unchanged and queued for their own audit.
