<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generation planner contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
policy/layout consumer `tests/stage-2/generation/check.py` on
`f479bc1ee248eed03be681a484aa4d899f28ba35`. The separate failure and preparation
cleanups are recorded in [generation-failures.md](generation-failures.md) and
[preparation-conflict.md](preparation-conflict.md). Execution/capture work remains
queued.

The layout fixture encoded exact function-to-unit assignments as `00010` and
`01021`. These strings rejected valid unit renumbering. Replace their character
comparisons with the intended properties of this small three-module fixture:
every body has a valid unit, bodies belonging to a module stay together, every
selected unit is used, and module counts differ by at most one. Keep the existing
policy-selected width, untouched foreign prototype and single-unit sentinel
checks across the original CPU/worker-width inputs. No generated C is inspected.

The production planner is still used by both native-plan construction and graph
emission. This cleanup does not treat it as dead or replace it with a second
planner. The fixture checks its returned table without computing an expected
assignment order. All production code and the stock consumer are unchanged.

Retain the independent host-budget, full-u32 width, command-capability and
original-context role assertions in `plan.wove`. Its explicit native-versus-seed
comparison is intentional stage coverage and remains unchanged. Both complete
policy/layout consumer runs pass, including all three native executable results.

Three focused fixture-owned Wove table mutations confirm the new boundary:
permuting valid unit identities still exits 42, splitting a module is rejected
with the fixture's exit 5, and an out-of-range unit is rejected with exit 4.
These are retained audit evidence, not additional permanent cases or a framework.

Measured before/after with the same genuine final compiler
`wovec 0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0, shared native observer,
original flags/jobs and a fresh stock-consumer temporary output directory per
run. No project cache is reused. The actual compiler producer is
`22e5c0ae2ab7e5232a0b5986c6f149089a427273`; its Stage 1/Stage 2/runtime input
trees match the examined f479 baseline. A publication carry does not change this
measurement attribution.

| Work | Before | After |
| --- | ---: | ---: |
| Final compiler invocations | 2 | 2 |
| Explicit seed emission | 1 | 1 |
| Clang invocations | 8 | 8 |
| Object compiles | 2 | 2 |
| Links / executable runs | 3 | 3 |
| Group temporary directories | 1 | 1 |
| Wall seconds | 13.24 | 14.03 |
| User + system CPU seconds | 11.64 | 12.32 |

This change removes an incidental layout oracle; it does not reduce launches or
claim a speedup. The timings are one observed pair. An initial candidate failed
Wove's loan check before native compilation; the corrected candidate separates
the read from the table update, and the complete consumer then passed.
