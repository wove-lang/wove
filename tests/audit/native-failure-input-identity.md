<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Controlled native-failure input identity

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
four complete native CLI manifests `bin.tsv`, `profile-inputs/cases.tsv`,
`standard.tsv` and `library/cross-target.tsv` on actual master
`60523da21c16700dfed9345fc0ffd416244153af`.

Five failure rows froze `unit-0.c` in whole stderr alternatives. Their useful
contract is the selected tool's failure, exact status/code/primary argv
location and diagnostic count, plus preserved inputs, complete publication,
previous executable behavior and the declared native tool arguments.

## Retained checks

All original rows, staged source/assets, modes, profiles, targets, compiler
argv, flags, native executions and expected results remain. Retain the
standard-rejection case, Linux/Darwin target/frontend argument contracts, the
two-entry preparation failure with two ordered diagnostics, and the previous
executable's exit17. Every unselected manifest row is byte-identical.
The original complete argument checks and bounded call inventories remain;
their remaining layout assumptions are a separate audit concern.

Only five rows opt into completed-failure evidence. The existing native
proxy writes each controlled nonzero result after it has created its original
partial native output. The receipt contains the complete actual argv and
selected status. The existing runner matches every receipt to exactly one
recorded object command, checks the declared nonzero status, and groups
actual input names by prepared entry in journal order.

Each diagnostic keeps exact SourceArgv code68, native status, argv index0,
one LF-framed JSON record per declared failed entry, no extra record fields
and empty compiler stdout. A unit suffix must name an actual completed failed
input in that entry. A single-input entry also accepts the existing unsuffixed
form. No physical unit name is chosen in advance or accepted merely because
it matches a regex. Failed-entry cardinality is a public diagnostic contract,
not a module count.

Observer receipts are checked before being excluded from no-publication
snapshots, like the existing argument journal. The new observer option is
absent for all other cases. No native source/header text is inspected, no
foreign compatibility is reconstructed, and no product, language feature,
compiler checker or test framework is added.

## Validation and costs

Both complete stock four-manifest groups pass before and after with the same
genuine final compiler, ordinary runtime, native toolchain, `-j1`, default
`-O1 -fno-inline-functions`, original flags and fresh isolated fixture state.

| Observation | Before | After |
| --- | ---: | ---: |
| Compiler invocations | 48 | 48 |
| Whole-target native Clang invocations | 203 | 203 |
| Native executions | 34 | 34 |
| Wall seconds | 44.43 | 41.46 |
| User plus system CPU seconds | 32.13 | 31.36 |

All ordered executable/status sequences match. Timings are one sequential
pair under normal host caches, with no speed claim. Completion receipts add
small fixture-local I/O without adding compiler/native launches. The benefit
is removing five incidental filename snapshots while preserving the failed
command's identity and cause.

Outside that pair, replay all five existing failed fixtures through the same
runner and capture their actual argv/completion packets. Renaming recorded
input/object paths and diagnostic suffixes consistently is accepted. Reject
an unrelated input, code72, wrong argv coordinate, extra diagnostic, missing
final LF, successful child, unrecorded child and missing completion. The
two-entry case additionally rejects a diagnostic attributed to the other
entry. These controls reuse the existing runner and actual fixture captures;
no tracked implementation-mirroring test cases are added.

Reuse genuine producer `eb4676360b24c553d892066b31f88a538cf231ec`, actual
`wovec 0.0.261211.0346-eb46763`, SHA256
`19d8e8edbb036adbb96c51447502151ed004c0581500081c32f4c7f42ef8922e`.
Its original normal three-image/C3 receipts, literal version asset and complete
source inventories are frozen. Only reviewed test/audit paths and the prior
inventory test target adaptation in Makefile intervene to this parent.
Production compiler, embedded providers, runtime, compiler/runtime build
recipes and flags match; the whole Makefile blob differs only in that test
target prerequisite and name-fixture argument.
Reuse ordinary runtime SHA256
`16fdde01b3e91198b88d32e1f633fc09ce57a5e6994c9cb18b31af433dd66f90`.
No setup build, compiler/parent build or version restamp occurs.

Evidence is under `build/native-failure-input-identity/delivery-60523da/`.
Post-real-success parent mutations, real SDK/time absence, remaining numbered
ownership/data/worker cohorts and four purpose-sensitive graph rows stay
separate. The wider audit remains active; this is not all-tests completion.
