<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Resolution and binding diagnostic groups

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined these
six native CLI groups at `f479bc1ee248eed03be681a484aa4d899f28ba35`.
Remove 35 rows left identical to retained cases by the command migration.
Complete inputs, argv, status, diagnostics, native result and preservation
fields match; only labels differ. All 485 surviving rows are byte-identical.
No compiler, fixture program or shared runner changed.

Retain bare/receiver/inline/stored references, selected aliases and shadowing,
unresolved and non-callable targets, assignment/initializer value checks,
resolution/type/ownership precedence, imported/generic origins, Unicode/CRLF
source spans, JSON/human/default rendering and check/build rejection.
All prior input/publication snapshots and 19 native exit-42 proofs remain.

## Cost observations

Use the same genuine final release `0.0.261204.0956-22e5c0a` and Apple Clang
21.0.0 for one full stock-consumer run per group before and after. Its Stage 1,
Stage 2 and runtime input trees match the examined f479 baseline; no equivalence
with a later master is implied. Both sides use the same shared Clang observer,
unchanged authored flags/jobs and fresh per-case directories without reused
project cache. CPU includes the runner and waited children.

| Group | Compiler calls | Clang calls | Wall seconds | User + system CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| Function references | 78 → 72 | 95 → 89 | 18.80 → 20.82 | 13.66 → 13.45 |
| Unresolved calls | 79 → 73 | 85 → 79 | 17.32 → 15.17 | 10.43 → 9.93 |
| Non-callable bindings | 68 → 62 | 75 → 69 | 13.41 → 15.72 | 10.14 → 9.89 |
| Assignment targets | 92 → 86 | 104 → 98 | 20.65 → 23.15 | 15.17 → 15.16 |
| Local assignment types | 121 → 115 | 136 → 130 | 25.59 → 28.05 | 18.80 → 18.43 |
| Field initializer values | 82 → 77 | 86 → 81 | 18.20 → 15.65 | 10.68 → 9.59 |
| Total | 520 → 485 | 581 → 546 | 113.99 → 118.56 | 78.89 → 76.45 |

All twelve full group runs passed. Isolated case setups fall from 520 to 485;
installed compiler copies remain one per group. The 19 native program runs,
42 object compiles and 19 links are unchanged. The deterministic benefit is
35 fewer compiler launches, native target observations and isolated setups.
This pair does not show a wall-time improvement; no wall-time speedup is claimed.
