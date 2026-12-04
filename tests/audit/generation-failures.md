<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generation failure contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
generation fault consumer and its shared preparation query helper at
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

Remove the baseline oracle that required particular native argv, numbered
source/object spellings and exactly one object launch per requested worker.
Baseline success remains proved by the real program's exit 42 and the existing
validated complete generation inventory. Remove the unused baseline native/link
expectation data, matcher branches, receipts and logging wrapper. The normal
baseline uses the same native tool directly, removing 28 Python wrapper launches
observed in the original receipts.

Keep all eight fault scenarios: header write, manifest write, manifest removal
and incomplete-unit discard at widths one and two. Every scenario still proves
the intended fault events, terminal code 69 packet, no native compile/link after
the failure, complete published bytes and file/directory identities, input
preservation and private-stage cleanup. These equalities protect preservation,
not an incidental generated layout.

For unit discard, the existing snapshot observer records one source identity
from its already validated baseline manifest. The interposer and event verifier
use that identity instead of guessing `unit-0.c`. Native source bytes remain
opaque. Injection still requires exclusive creation by the direct compiler child
inside this fixture's reserved project stage. The shared stage guard retains
that owned path boundary without fixing the random suffix's length or alphabet.
The shared matcher now handles query arguments only; its preparation caller is
carried and the complete preparation consumer passes unchanged expectations.

Both complete original and final fault consumers pass on Darwin. Two focused
controls confirm the guards: disarming the selected source makes the real build
succeed and the verifier reject the missing failure with exit 3; supplying an
incorrect expected event name leaves the real failure intact and the verifier
rejects it with exit 8. The controls reuse the existing native fixture tools and
stock runner, and add no permanent cases or framework.

Measurements use the same genuine `wovec 0.0.261204.0956-22e5c0a`, Apple Clang
21.0.0, shared observer, program flags/jobs, shared verifier/interposer setup and
fresh isolated case projects without reused caches. The actual producer is
`22e5c0ae2ab7e5232a0b5986c6f149089a427273`, whose Stage 1/Stage 2/runtime input
trees match the examined f479 baseline. A later publication base does not change
that attribution. CPU includes user and system time of waited children.

| Work | Faults before → after | Preparation before → after |
| --- | ---: | ---: |
| Scenarios | 8 → 8 | 1 → 1 |
| Compiler invocations | 17 → 17 | 3 → 3 |
| Clang invocations | 41 → 41 | 8 → 8 |
| Native executable runs | 16 → 16 | 1 → 1 |
| Baseline Python logging wrappers | 28 → 0 | 0 → 0 |
| Group setup directories | 1 → 1 | 1 → 1 |
| Wall seconds | 20.37 → 16.13 | 4.21 → 3.15 |
| User + system CPU seconds | 11.75 → 11.28 | 2.84 → 2.64 |

These are single observed pairs, not statistical speedup estimates. The fault
cleanup removes process/setup work without changing native work. Preparation
was checked for the shared helper carry. Its subsequent inventory-selected
conflict and complete-snapshot cleanup is recorded in
[preparation-conflict.md](preparation-conflict.md); the table here retains the
earlier helper-carry measurements. Execution/capture consumers remain queued.
