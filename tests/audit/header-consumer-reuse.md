<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Header probe consumer reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). A source-only
expansion of the existing header planner found no complete duplicate contracts.
Six families have matching builds with different runtime vectors. This pass
examines only the normal/early probes in `termios` and `termios-settings` on
`6b23ae54ac1021952b74f31807bbb476ffdf1ba0`; their wider fixture audits remain
queued.

Each family preserves 24 independent build contexts: bundled/project origins,
C11/C17/C23 and ISO/POSIX/XOPEN/extensions flags. Its automatic normal probe
and explicit early vector have identical staged inputs and compilation settings.
Authored Wove tests distinct owned-terminal cleanup paths, and its native
fixture checks drop/restoration counts before the program returns. Keep every
normal and early execution in a separate process.

The existing profile `runs` list can now declare mode `base`, attaching extra
vectors to that context's automatic probe. Its original default exit-42 run is
always retained first. No additional compiler, runner or source grammar is
introduced. The only fixture edits append `base` to the 32 existing early rows;
all their runtime data and all other cells remain byte-identical.

The automatic probe's broader platform coverage remains intact. A context
without an explicit extension uses its previous default run, including an
unmapped-platform source projection. Standard restrictions remain effective.
The runner rejects changed source/flags/selection/diagnostic parameters,
missing automatic probes, duplicate contexts and invalid run/standard data.
Optional SDK availability queries and other phases are preserved.

Source projections compare every complete diagnostic/non-runtime contract,
distinct build contract and runtime vector for both platforms and present/absent
controls. Twelve projections include the unmapped-platform defaults. The
existing source-only shard checker passes across 66 header groups, 47,496
planned cases/outcomes and 3,228 query keys, preserving all four shards.
These are planner observations, not actual SDK queries or native execution.
A disarmed extension control detects the missing 24 early vectors; eight
invalid-configuration controls reject their intended causes.

All four original/revised selected native consumers pass on Darwin. All 192
runtime workspace snapshots preserve entry identities, modes and opaque bytes.
No C/header source is parsed. The original C flags, job settings, standards,
native ABI controls, lifetimes, error streams and early-return behavior remain.
Genuine Wove/cfg/import and Clang-error expectations outside these probes are
unchanged; no numeric diagnostic class is treated as blanket success.

| Selected normal/early probes | Compiler calls / projects | Clang calls | Program executions | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: | ---: |
| termios | 48 → 24 | 360 → 180 | 48 → 48 | 66.43 → 46.30 | 53.95 → 25.61 |
| termios-settings | 48 → 24 | 384 → 192 | 48 → 48 | 58.68 → 28.29 | 52.85 → 26.43 |

Combined compiler calls/projects fall from 96 to 48. Target observations fall
96 → 48, syntax/AST calls 48 → 24, object compiles 504 → 252 and links 96 → 48.
The 96 program executions and two installed compiler copies remain. Total wall
time is 125.11 → 74.59 seconds and runner plus waited-child CPU is
106.80 → 52.04 seconds. Both sides use identical public flags, toolchain and
observer with fresh projects. These are single comparable observations,
without a statistical speedup estimate or a measurement of the entire header
job. Optional native queries and unrelated profile cases are outside this pair.

Reuse genuine existing final producer
`a078dacf26eae889773730f4c67159b3d9bb7d46`, SHA-256
`0be4921bffaa9c1605edd19c9cea3533f612e2e2a9dc92c396a43d1c713eb930`,
with its actual version/source attribution. No current-master equivalence,
compiler build or broad CI retry is claimed. Spawn's conditional availability
and the other matching families remain separate follow-ups. Urgent resource
and wordexp interposition contexts are outside this change.

A separate bounded final control uses preserved normal final
`131a47c2267b05e8f50ebd385d8cc6a7051c3ea9`, version
`wovec 0.0.261204.2045-131a47c`, verified SHA-256
`4ab1f9899fedad1111e658fb0bcb81faabaf1c7016dc4a33c2217c8867339a2e`.
Its compiler/build inputs match the landed per-module include implementation;
the producer's test-only resource/wordexp differences are recorded separately.
Four C11 ISO builds across both origins and both families pass all eight
normal/early executions, with all eight workspace states unchanged. This
control retains the new include behavior without restamping or repeating the
historical pair. No compiler is built.
