<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Enum diagnostic consumer contracts and costs

Later focused work for [#1911](https://github.com/wove-lang/wove/issues/1911).
Examined payload-arity, duplicate-case and missing-case native CLI manifests in
the frozen matching source `6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`.

The duplicate-case and missing-case suites repeat 69 complete contracts. Their
fixture path strings differ, but every materialized input filename and byte,
argv, status, diagnostic, stream and preservation expectation is identical.
Keep one canonical copy in the missing-case suite. This removes seven repeated
native executions as well as duplicate positive and rejecting checks; every
distinct native proof remains. No C or Wove source is parsed to infer equivalence.

Remove another eleven quiet successful human checks whose JSON counterparts
cover identical inputs/flags and exact empty streams. Keep an explicit quiet
human anchor in each group. All other human rejections, generic/precedence
controls, imports, profiles, Unicode paths and distinct build phases remain.

The 237 distinct logical contracts use 189 invocations. Batch 65 independent
JSON roots into 17 existing multi-source `check` commands, at most four roots
each, preserving the existing `--no-human` option. Only source-located payload
arity, duplicate-case and missing-case packets qualify. Keep successful and
rejecting single-root anchors. Complete source bytes and authored packets,
including related evidence, remain unchanged except explicit operand filenames.
Accepted batches also check complete input/publication preservation.

Before editing, eight stock-consumer controls passed for the two payload-arity
messages, duplicate/missing cases, combined and reversed file associations,
late failure and independent valid same-named modules. All six full original
and revised group runs then passed. Structural accounting follows every one of
the 317 original rows to a retained equivalent, including cross-suite and quiet
rendering chains. No compiler, fixture program, runner or framework changes.

Reuse the genuine final `wovec 0.0.261204.1321-6ea7d5f`, actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, based on
`11d520988e6bf31155d7d27777cbc6887fd31759`. Its SHA256 is
`9d1d17e5409a55506d4e3c83058c793273960244ef99608dc9ecaae1f7f6546e`.
The existing normal-build receipt and matching clean fixtures were verified;
no compiler was rebuilt or relabelled as a merged-master build. Keep these costs
separate from the earlier 22e5/f479 measurements.

Both sides use Apple Clang 21.0.0, the same native observer, original program
flags/jobs and fresh isolated projects without reused caches. The retained
native programs keep all release, warning-as-error and sanitizer flags. CPU
includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Compiler invocations / isolated setups | 317 | 189 |
| Clang invocations | 363 | 269 |
| Target observations | 317 | 237 |
| Native executions / object compiles / links | 21 | 14 |
| Syntax / AST observations | 4 | 4 |
| Wall seconds | 78.23 | 48.26 |
| User + system CPU seconds | 47.87 | 34.09 |

These are sums of one observed pair per group, not a statistical speedup
estimate. Seven native executions/object compiles/links are removed only because
their full contracts are byte-identical to retained native proofs. Batching
saves 48 additional compiler launches without coalescing native observations.
