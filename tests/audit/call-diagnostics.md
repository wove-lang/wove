<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Call diagnostic contracts and costs

Continues [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
eight `tests/stage-2/cli/native` manifests below on
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

Remove 48 complete duplicate rows created by command migration: 12 actual
`check` invocations and 36 actual `build` invocations. Classify by argv and the
complete expectations, not legacy `cc`/`bin` labels. Each removed row has a
retained row with identical inputs, argv, status, streams, diagnostic and
preservation expectations. Every distinct build-path rejection remains.

Also remove ten quiet successful checks whose retained JSON counterparts have
identical inputs and expectations, including exact empty streams, and differ
only by the human/no-human rendering flag. Keep explicit quiet human coverage
in each group and every rejecting human diagnostic. No replacement cases are
added.

All 761 survivors are byte-identical. They retain direct and already-resolved
indirect call contracts, missing/extra counts, binding and inline targets,
argument/result/operator contexts, native aliases, imported/generic origins,
Unicode/CRLF spans, declaration evidence, type/ownership/resolution precedence,
neighboring generic errors and input/publication preservation. All 20 native
execution proofs remain unchanged. No compiler, fixture program, runner or
framework changes.

All eight full stock consumers pass before and after with the same genuine
`wovec 0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0, shared observer, original
flags/jobs and fresh per-case temporary directories without reused project
caches. Actual compiler producer `22e5c0ae2ab7e5232a0b5986c6f149089a427273`
has Stage 1/Stage 2/runtime input trees matching the examined f479 baseline.
Measurements are not attributed to a later publication base.

CPU includes user and system time of the runner and waited children. Each group
has one observed pair; native execution counts are unchanged:

| Diagnostic group | Cases before → after | Native runs | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| argument-type | 129 → 123 | 1 | 18.07 → 19.56 | 14.18 → 13.59 |
| direct-call-return-type | 108 → 98 | 2 | 20.69 → 16.03 | 12.33 → 11.20 |
| direct-call-operator-result | 106 → 101 | 2 | 19.21 → 15.45 | 12.05 → 11.79 |
| direct-call-argument-result | 90 → 85 | 2 | 15.72 → 12.60 | 10.23 → 9.72 |
| indirect-arity | 110 → 102 | 4 | 19.36 → 21.06 | 13.27 → 13.71 |
| indirect-argument-type | 92 → 84 | 3 | 18.48 → 24.99 | 13.51 → 14.94 |
| indirect-return-type | 86 → 78 | 3 | 19.00 → 25.24 | 13.40 → 13.09 |
| indirect-argument-result | 98 → 90 | 3 | 17.75 → 21.13 | 14.12 → 13.82 |
| Total | 819 → 761 | 20 | 148.29 → 156.06 | 103.10 → 101.85 |

Compiler invocations and isolated case setups fall from 819 to
761; Clang invocations fall from 882 to 824.
Object compiles remain 39, links and native runs remain 20 each, and syntax/AST
observations remain four. Installed compiler copies remain eight, one per full
manifest run. This pair does not show a wall-time improvement; no timing speedup
is claimed. It removes 58 duplicate compiler launches, target observations and
isolated setups with all distinct call contracts retained.
