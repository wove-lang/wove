<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Integer diagnostic contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined
`tests/stage-2/cli/native/integer-diagnostics.tsv` at
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

Remove eight rows identical to retained checks and 51 quiet successful human
checks whose inputs and empty output are already covered by JSON checks. Keep
one explicit quiet human success and every distinct human rejection. Retain all
16 build rows unchanged, including eight native exit-42 proofs.

The remaining 317 logical cases use 209 isolated invocations. Batch 145 ordinary
JSON literal checks into 37 commands using the existing multi-source `check`
interface, with at most four roots per command. Leave 172 rows unchanged,
including explicit accepted and rejected single-root JSON/human anchors,
nonliteral and recovery checks, special flags, imports and build paths.

Each batched root has an explicit filename derived from its original case label.
Its source bytes are unchanged. Expected packets retain the authored reason,
message, type, bounds, spans and related evidence; only the source operand's
filename changes. Expectations are not captured from compiler output. Shared
prior-output sentinels must agree between members, and the stock consumer checks
complete input/publication preservation for every batch, including successful
ones. No compiler, runner, fixture program or framework changes are required.

Before batching, bounded controls exercised independent same-named modules,
multiple errors, an error in the last operand, reversed operand order and exact
file association. Human success and failure controls also passed. Default and
profile `max-errors=0` retain all diagnostics. A nonzero profile limit is currently
unsupported and fails preflight with code 3; the removed `--max-errors` option
fails with code 1. Those preflight controls establish the invocation boundary,
not successful checking of their source operands. No finite error-budget feature
is assumed.

Both full stock-consumer runs passed with the same genuine final compiler
`wovec 0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0, the same native-tool observer,
unchanged program flags/jobs, fresh per-case temporary directories and no reused
project cache. The only invocation change is the described batching. The compiler
was produced from `22e5c0ae2ab7e5232a0b5986c6f149089a427273`; its Stage 1,
Stage 2 and runtime inputs match the examined f479 baseline. This does not claim
that it was built from a later publication base.

| Work | Before | After |
| --- | ---: | ---: |
| Compiler invocations / isolated case setups | 376 | 209 |
| Clang invocations | 418 | 351 |
| Target observations | 376 | 317 |
| Syntax / AST observations | 18 | 10 |
| Object compiles | 16 | 16 |
| Links / native program executions | 8 | 8 |
| Installed compiler copies | 1 | 1 |
| Wall seconds | 87.37 | 67.72 |
| User + system CPU seconds | 50.05 | 41.71 |

Removing redundant checks saves 59 target observations and eight capability
observations. Batching saves another 108 compiler launches and case setups; it
does not coalesce the remaining native observations. Timings are one observed
pair, not a statistical speedup estimate. An earlier, unnecessarily restrictive
269-invocation candidate also passed; its separate observations were retained
outside the repository and are not the results reported here.
