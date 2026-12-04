<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native CLI bounds consumer reuse and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Prioritize
avoidable Native CLI public builds independently of compiler/codegen work.
This pass examines the six bounds-program rows in
`cli/native/fixed-field-read/cases.tsv` on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`. The two unrelated O1/release reads
and structured IR-query rows remain byte-identical and outside this cost pair.
Their wider contract audit remains queued.

All six rows materialize the same input filename/bytes and complete build argv,
job limit, flags, target, retained inventory and compile expectations. Only
runtime argv/status/streams differ. Authored `bounds.wove` uses process-local
records/arrays and argv length, with no filesystem or persistent external state.
Keep one public build and use the existing `runs` phases for all six original
vectors. Keep their labels, exact statuses, canonical/path trap byte spans,
empty streams and original `-O1 -fno-inline-functions -Wall -Wextra -Werror`
flags. No sanitizer flag is removed.

The published image and full module artifacts still undergo the original stock
checks. The first/last reads and canonical/path upper/negative bounds failures
all execute in separate processes against the same genuinely identical consumer.
No test framework, compiler, harness or Wove source changes. The five removed
invocations repeated setup without adding a distinct runtime contract.

Both complete original and shared-consumer bounds runs pass. Reuse the genuine
existing final compiler from producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, preserving its candidate-source
attribution. No compiler is built. Both runs use Apple Clang 21.0.0, unchanged
public flags/jobs, the same native observer and fresh isolated projects. CPU
includes the runner and waited children. Counts are actual launches and setup
operations, independent of buffered progress output.

| Work | Before | After |
| --- | ---: | ---: |
| Public compiler builds / project setups | 6 | 1 |
| Installed compiler copies | 1 | 1 |
| Clang target observations | 6 | 1 |
| Native object compiles / links | 6 / 6 | 1 / 1 |
| Native executions | 6 | 6 |
| Wall seconds | 6.43 | 0.98 |
| User + system CPU seconds | 3.52 | 0.61 |

These are one observed pair, without a statistical speedup claim or a claim to
resolve the full Native CLI regression. An initial setup assertion accidentally
included row labels, so it stopped before mutation; an unguarded following run
repeated unchanged originals. That run is retained separately and excluded from
the pair. The final candidate compares every setup column except the label and
runtime vector, and all six vectors match exactly.
