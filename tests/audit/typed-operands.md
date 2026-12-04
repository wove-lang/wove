<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Typed operand and store diagnostics

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined these
five native CLI groups at `f479bc1ee248eed03be681a484aa4d899f28ba35`.
Remove 31 rows left identical to retained cases by the command migration.
The complete inputs, argv, status, expected diagnostics, native result and
preservation fields match; only their labels differ. All 393 surviving rows
are byte-identical. No compiler, fixture program or shared runner changed.

Retain the distinct operand/type/origin cases, JSON/human/default rendering,
authored spans and related evidence, imported/generic origins, ownership and
resolution precedence, check/build rejection, and prior input/publication
preservation. All 15 accepted native exit-42 proofs remain: one scalar-operator,
two boolean, two index, four array-store and six field-store programs.

## Cost observations

Use the same genuine final release `0.0.261204.0956-22e5c0a` and Apple Clang
21.0.0 for one full stock-consumer run per group before and after. Its Stage 1,
Stage 2 and runtime input trees match the original examined f479 baseline;
no equivalence with a later master is implied. Both sides use the same shared
Clang observer, unchanged authored flags/jobs and fresh per-case directories
without reused project cache. CPU includes the runner and waited children.

| Group | Compiler calls | Clang calls | Wall seconds | User + system CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| Scalar operator operands | 53 → 48 | 55 → 50 | 7.98 → 10.09 | 6.10 → 6.25 |
| Boolean operands | 91 → 86 | 95 → 90 | 16.83 → 19.14 | 12.33 → 12.29 |
| Array indices | 88 → 81 | 94 → 87 | 15.51 → 16.71 | 11.04 → 10.49 |
| Array stores | 88 → 81 | 100 → 93 | 19.25 → 18.98 | 12.35 → 12.51 |
| Struct field stores | 104 → 97 | 120 → 113 | 27.13 → 24.81 | 15.54 → 14.67 |
| Total | 424 → 393 | 464 → 433 | 86.70 → 89.73 | 57.37 → 56.21 |

All ten full group runs passed. Isolated case setups fall from 424 to 393;
installed compiler copies remain one per group. Native program runs, object
compiles and links remain 15 each, and syntax/AST observations remain ten.
The deterministic benefit is 31 fewer compiler launches, native target
observations and isolated setups. This pair does not show a wall-time
improvement; no wall-time speedup is claimed.
