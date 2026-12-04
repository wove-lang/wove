<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Preparation conflict contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined
`tests/stage-2/generation/preparation/cases.jsonc` at
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

The fixture wrote artificial bytes to a guessed published `unit-0.c` and then
checked that one file survived a preparation failure. Remove that write and
spelling assumption. The existing opaque-generation snapshot observer now
validates and records the complete actual baseline publication before and after
the failure, including C/header/object bytes and file/directory identities.
It does not interpret native source.

The conflict tool selects an actual source name from the baseline manifest,
with a flat-filename guard, and creates its occupied directory only in this
fixture's reserved private stage. The Wove verifier obtains the expected source
identity from the separately recorded before-manifest and checks the actual
created path. It no longer guesses the same filename as the tool.

Keep the original single admitted-conflict scenario, program flags, terminal
code 69 packet and argv span, one successful query/one created conflict, absence
of native compile/link work, original image and input preservation, and stage
cleanup. No production code, shared runner, framework or permanent cases change.

Both complete original and revised stock consumers pass on Darwin. Two focused
controls reuse the existing native verifier: disarming the conflict lets the
real build succeed and is rejected with verifier exit 2; replacing the recorded
expected source identity leaves the real failure intact and is rejected with
exit 4. The intended failure cause and source association remain necessary.

Measured with the same genuine `wovec 0.0.261204.0956-22e5c0a`, Apple Clang
21.0.0, shared observer, original flags/jobs and fresh isolated projects without
reused caches. The actual producer is
`22e5c0ae2ab7e5232a0b5986c6f149089a427273`, whose Stage 1/Stage 2/runtime input
trees match the examined f479 baseline. Measurements are not attributed to a
later publication base. CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Scenarios | 1 | 1 |
| Compiler invocations | 3 | 3 |
| Clang invocations | 8 | 8 |
| Native verifier executions | 1 | 1 |
| Complete-generation snapshot processes | 0 | 2 |
| Group setup directories | 1 | 1 |
| Wall seconds | 3.75 | 4.89 |
| User + system CPU seconds | 2.80 | 3.25 |

This removes a brittle sentinel and strengthens complete-publication
preservation. It adds two existing observer processes and claims no speedup.
These timings are one observed pair.
