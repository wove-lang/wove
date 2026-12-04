<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native CLI duplicate builds and consumer reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). This pass
audits the complete `cli/native/profiles.tsv`, `conversion-warnings.tsv`,
`shared-borrow/cases.tsv` and `array-replace/cases.tsv` consumers on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`. It follows the earlier partial
fixed-field bounds audit; their measurements are separate.

The profile suite loses nine redundant invocations. Six pairs have identical
materialized input names/bytes, argv, target, artifact inventory, status and
execution expectations under old cc/bin labels. A seventh pair repeats the
same rejected multiple-source/output-target diagnostic and preservation check.
Two multiple-entry builds are covered by the retained builds, which check the
same two complete inventories and additionally execute the second executable.
Keep default, inherited, named, release, explicit override and inferred targets
distinct. Unicode paths, release flags, selected entries, preflight collisions,
invalid configuration and exact preservation expectations remain unchanged.

Conversion warnings lose one identical identity build; all diagnostic reasons,
human/JSON bytes, CRLF/quoted paths, conversion types, root multiplicity,
precedence, side-effect and narrowing checks remain. The two evaluates-once
builds keep their different written flag vectors. Shared borrow loses one
identical complex-index program under a complex-path label: both fixture files
have the same bytes and materialize as `main.wove`. Its retained program checks
the same repeated shared access. Distinct compact/long/short syntax, range,
field, type, native scalar, ownership and exclusion cases remain.

Array replacement shares one existing build across operand-order, index-trap
and receiver-trap. Existing `runs` phases retain all three argv vectors, labels,
statuses, exact output and trap spans. Authored Wove selects process-local
array operations by argv length. All ten original and revised executions in
this complete consumer leave their workspace entries, identities and bytes
unchanged. Each vector still executes in its own process. Other replacement,
move/loan, type, vacant-element and empty-slice contracts remain byte-identical.

All eight complete original/revised consumer runs pass using the unchanged
stock runner, fresh isolated projects, identical observer/toolchain/settings
and the genuine existing final compiler from producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48` (SHA-256
`9d1d17e5409a55506d4e3c83058c793273960244ef99608dc9ecaae1f7f6546e`).
No current-master equivalence or compiler rebuild is claimed. Native source
is opaque; no foreign-source parser, new framework or product change is added.

| Complete consumer | Compiler calls | Clang calls | Program executions | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: | ---: |
| Profiles | 27 → 18 | 87 → 47 | 19 → 11 | 28.69 → 9.66 | 15.63 → 8.20 |
| Conversion warnings | 59 → 58 | 88 → 84 | 5 → 4 | 15.24 → 13.09 | 9.88 → 9.21 |
| Shared borrow | 37 → 36 | 67 → 64 | 14 → 13 | 17.48 → 18.31 | 10.43 → 10.39 |
| Array replacement | 20 → 18 | 40 → 34 | 10 → 10 | 14.21 → 10.82 | 6.94 → 6.26 |

Combined compiler calls/project setups fall from 143 to 130, including public
build attempts from 53 to 40. Installed compiler copies remain four. Clang
target observations fall from 144 to 130, object compiles from 78 to 53 and
links from 50 to 36; ten syntax/AST calls remain. Ten program executions are
removed only with their complete duplicate contracts. Every distinct vector
remains. Total observed wall time is 75.62 → 51.89 seconds and waited-child plus
runner CPU is 42.89 → 34.05 seconds. The slower shared-borrow observation is
retained. These are single comparable observations, without a statistical
speedup claim or a claim to fix the whole Native CLI regression.
