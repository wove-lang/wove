<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Frontend diagnostic contracts and costs

Continues [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
lexical and generic-integer native CLI manifests at
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

Remove 18 complete duplicate aliases and 34 quiet successful human checks whose
retained JSON counterparts have identical inputs, flags, status and preservation
contracts. Both forms require empty streams: the stock consumer defaults missing
stdout/stderr expectations to empty, while JSON `[]` requires zero packets. Keep
an explicit quiet human success and successful/rejecting single-root JSON
anchors per group. Every rejecting human diagnostic remains unchanged.

Retain 415 logical cases in 309 invocations. Batch 143 independent default JSON
roots into 37 existing multi-source `check` commands, at most four roots each.
Each root keeps its authored source bytes and complete expected packet; only
explicit operand filenames change. Shared prior-output sentinels must agree,
and complete input/publication preservation is checked for accepted batches too.
No expectations are captured from compiler output.

Classify errors by actual namespace and phase. Lexical Source codes 1–10 have
`source.*` reasons and source locations; matching numbers in generic or other
namespaces do not qualify. Only independent single-source `source.*` and
`literal.*` packets with ordinary default flags are batched. The 272 unchanged
rows retain unrelated generic/semantic errors, extra inputs/imports, profiles,
other flags, Unicode/CRLF and declaration/provenance checks. All 47 non-check
rows, including format/test/build paths, and all seven native proofs are
byte-identical. No compiler, fixture program, runner or framework changes.

Before editing, eight stock-consumer controls passed: four original parser
errors (delimiter, malformed UTF-8, unterminated string and unclosed form), the
same four errors in one command, reversed error/file associations, an error in
the last operand after three valid roots, and four independent valid same-named
modules. These establish source-error continuation as well as file association.
Default/unlimited error-budget behavior is retained; no finite-budget feature is
assumed. All four full original/final group runs then passed.

Measurements use the same genuine `wovec 0.0.261204.0956-22e5c0a`, Apple Clang
21.0.0, shared observer, original program flags/jobs and fresh per-case temporary
directories without reused project caches. Actual producer
`22e5c0ae2ab7e5232a0b5986c6f149089a427273` has Stage 1/Stage 2/runtime input
trees matching the examined f479 baseline. Measurements are not attributed to a
later publication base. CPU includes user and system time of waited children.

| Diagnostic group | Invocations before → after | Logical cases retained | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| lexical | 200 → 137 | 182 | 29.32 → 27.70 | 20.45 → 17.82 |
| generic-integer | 267 → 172 | 233 | 46.85 → 37.60 | 30.12 → 25.35 |
| Total | 467 → 309 | 415 | 76.18 → 65.30 | 50.57 → 43.17 |

Compiler launches and isolated case setups fall from 467 to 309. Clang launches
fall from 480 to 428: removing duplicate checks saves 52 target observations,
while batching saves another 106 compiler launches without coalescing native
queries. Object compiles remain 16, links and native executions remain seven,
and compiler installations remain two. These are one observed pair per group,
not a statistical speedup estimate.
