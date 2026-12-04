<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Expression and callable diagnostic contracts and costs

Continues [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
nine native CLI diagnostic manifests below on
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

Remove 59 complete migration aliases: 47 actual `check` and 12 actual `build`
invocations. Compare the entire row body, including argv, rather than legacy
command labels. Each removed alias has an identical retained case.

Also remove 25 quiet successful checks covered by retained JSON checks with
identical inputs, flags, status and preservation contracts. Only the rendering
flag differs. Both require empty streams, including the stock runner's explicit
default-empty behavior. Keep one quiet human anchor in each group and every
rejecting human diagnostic. No replacement cases are added.

All 884 surviving rows are byte-identical. They preserve constructor, condition,
field, ownership and return contracts plus callable argument, assignment,
operator and nested indirect-result contexts. Keep named/inline/imported/generic
origins, native types, exact authored spans and declaration evidence,
resolution/type/ownership precedence, neighboring generic errors, distinct
check/build paths and input/publication preservation. All 34 native execution
proofs remain unchanged. No compiler, fixture program, runner or framework changes.

All nine full stock consumers pass before and after with the same genuine
`wovec 0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0, shared observer, original
flags/jobs and fresh isolated case directories without reused project caches.
The actual producer `22e5c0ae2ab7e5232a0b5986c6f149089a427273` has Stage 1,
Stage 2 and runtime input trees matching the examined f479 baseline.
Measurements are not attributed to a later publication base.

CPU includes user and system time of the runner and waited children. Each group
has one observed pair; native execution counts are unchanged:

| Diagnostic group | Cases before → after | Native runs | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| constructor-type | 97 → 89 | 3 | 17.62 → 15.23 | 11.36 → 10.35 |
| condition-type | 110 → 98 | 6 | 22.51 → 23.60 | 14.21 → 13.96 |
| field | 111 → 101 | 3 | 21.42 → 18.68 | 12.86 → 11.79 |
| assignment-ownership | 76 → 65 | 6 | 17.15 → 17.39 | 10.52 → 10.04 |
| return-type | 92 → 83 | 2 | 14.40 → 14.48 | 10.08 → 9.51 |
| callable-indirect-argument-result | 123 → 114 | 4 | 26.47 → 24.83 | 17.60 → 16.73 |
| callable-argument-result | 110 → 102 | 3 | 21.18 → 19.97 | 14.60 → 13.91 |
| callable-assignment-result | 123 → 114 | 4 | 26.16 → 24.24 | 17.47 → 16.50 |
| callable-operator-result | 126 → 118 | 3 | 23.65 → 21.62 | 16.35 → 15.44 |
| Total | 968 → 884 | 34 | 190.56 → 180.04 | 125.03 → 118.24 |

Compiler invocations and isolated setups fall from 968 to 884; Clang invocations
fall from 1071 to 987. Object compiles remain 65, links and native executions
remain 34 each, and syntax/AST observations remain four. Installed compiler
copies remain nine, one per full manifest run. These observations show 84
redundant launches/target observations/setups removed; they are not a statistical
speedup estimate.
