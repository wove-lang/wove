<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Array diagnostic contracts and costs

Continues [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
seven `tests/stage-2/cli/native/array-*-type-diagnostics.tsv` groups below on
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

Remove 42 complete duplicate rows created by the CLI migration. Within each
manifest the removed `-check` and `-cc` rows have exactly the retained `-json`
row's inputs, argv, status, diagnostic and preservation expectations. Also remove
14 quiet successful human checks whose JSON counterparts use identical inputs
and expectations, including exact empty stdout/stderr, with only the rendering
flag differing. Keep an explicit quiet human success in each group and every
rejecting human diagnostic. No replacement cases are added.

All 883 surviving rows are byte-identical. They retain canonical and receiver
forms, scalar widths, nested expressions and places, selected/imported/generic
origins, Unicode/CRLF spans, type versus magnitude and ownership/loan precedence,
neighboring diagnostic reasons, distinct check/build paths and input/publication
preservation. All 21 native exit-42 proofs remain unchanged, including accepted
allocation, range, empty list/repeat, push/reserve and mutation behavior.

Both full stock-consumer runs passed for every group. They use the same genuine
final compiler `wovec 0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0, shared
native-tool observer, authored flags/jobs and fresh per-case temporary directories
without reused project caches. The actual compiler producer is
`22e5c0ae2ab7e5232a0b5986c6f149089a427273`; its Stage 1/Stage 2/runtime input
trees match the examined f479 baseline. Measurements are not attributed to a
later publication base.

Native runs are unchanged. CPU includes user and system time of the runner and
waited children. Each group has one observed before/after pair:

| Array diagnostic group | Cases before → after | Native runs | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| allocation-count | 103 → 95 | 3 | 26.76 → 21.87 | 13.76 → 12.01 |
| range-bound | 92 → 85 | 2 | 19.83 → 17.98 | 11.08 → 10.28 |
| list-element | 121 → 113 | 3 | 27.00 → 23.75 | 15.24 → 14.21 |
| repeat-value | 121 → 113 | 3 | 24.82 → 26.15 | 15.18 → 14.90 |
| push-value | 125 → 117 | 3 | 24.65 → 24.32 | 15.76 → 15.07 |
| reserve-capacity | 141 → 133 | 3 | 36.12 → 23.51 | 19.75 → 16.45 |
| mutation-operand | 236 → 227 | 4 | 50.27 → 41.49 | 29.84 → 27.86 |
| Total | 939 → 883 | 21 | 209.43 → 179.07 | 120.60 → 110.78 |

Compiler invocations and isolated case setups fall from 939 to
883; Clang invocations fall from 1003 to 947.
Object compiles remain 21, links remain 21, and native program
executions remain 21. Installed compiler copies remain seven, one per full
manifest run. These observations show the work removed; they are not a
statistical speedup estimate. No compiler, fixture program, runner or framework
changes are required.
