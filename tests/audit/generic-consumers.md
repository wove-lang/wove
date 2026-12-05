<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generic graph compilation contracts

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
four complete manifests below plus the unchanged generic-operation rejection
consumer on `5dc5e2d6dbb662a0e477187d216ff42369926b79`.

Thirteen successful graphs already compile and run their emitted C, but also
freeze written widths and 91 opaque C-prefix records containing private names,
declaration ordering and layout. Remove those incidental oracles. Use the existing
[emission-frame record](graph-emission-framing.md), retaining all three original
file/span coordinates and requiring a complete nonempty payload with consistent
byte extent. Every original native result remains 42. No runner, source,
compiler, flags, feature gate or native vector changes; no C is parsed.

Keep all 44 cases and their order. All 31 rejecting blocks remain byte-identical,
including exact error codes and authored byte spans/line/column. Native proofs
keep fixed-width/typed results, equal arguments and distinct specializations,
caller/provider namespaces, imported aliases, reordered file identities,
transitive applications, the signed minimum, closed/nested fixed fields,
Boolean forwarding and enum variant identity. Negative cases preserve nominal
type distinctions, constant kinds, exact generic/runtime arguments, immutable
bindings and name-resolution precedence. Physical C definition counts and encoded
spellings are not public identity contracts. No replacement checker is added.

The seven generic-operation cases are already distinct exact rejection contracts
and have no emitted-C goldens. Retain them unchanged: same-layout wrong argument,
wrong comparator result, foreign declarations, using a compile-time operation as
a value, unapplied templates and substituted-operation shadowing. Their complete
stock consumer passes once, with seven probes/target observations, no native
program or setup, 1.12 seconds wall and 0.64 seconds CPU. This is a separate
unchanged-group observation, not another before/after pair.

All four complete original/revised consumers pass. Their full materialized graph,
virtual identities/order, native contracts, assets and environments are exact;
no remaining complete contract duplicates are found. Every actual probe/native
status and output hash matches its original counterpart. Record 49 fixture/helper
hashes. The shared consumer is byte-identical to the already qualified framing
controls from merged #1969; no duplicate control campaign is run for these
data-only changes. All 13 original native programs still compile and execute.

Reuse source probe SHA-256
`c6b863be113b99c7a4dc73f96bd95b94b128409bb0ee0eeb421700ff520a5329`,
actual helper source `7b1e1407705866c5f255107e8d8d291f89096139` with compiler,
provider and helper Wove sources equal to actual
`c0d121c89912e04a461f85f742f74d4961a13f81`. Its genuine producer remains shared
`wovec 0.0.261204.2310-c0d121c` with SHA-256
`12b490570faca4b5e16bce5ef458b42cb31d1514e736f65e1ccdc0e819b8f986`.
This preserves actual candidate attribution, without a newer 5dc compiler-input
equivalence claim. The examined fixture/provider/runtime sources are unchanged;
the original 6ea runtime object retains its actual producer and flags. No compiler,
probe or runtime setup is built. Both passes use the same Apple Clang,
`-O1 -fno-inline-functions`, stock native assertions and fresh workspaces.
CPU includes waited children.

| Complete changed consumer | Cases | Native programs per pass | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: |
| `generics/cases.tsv` | 18 | 6 | 5.21 → 4.59 | 2.80 → 2.74 |
| `generic_functions/cases.tsv` | 11 | 5 | 3.75 → 3.72 | 1.95 → 1.88 |
| `generic_booleans/cases.tsv` | 7 | 1 | 0.98 → 1.56 | 0.74 → 0.81 |
| `generic_enums/cases.tsv` | 8 | 1 | 1.09 → 1.71 | 0.80 → 0.89 |
| Total | 44 | 13 | 11.03 → 11.58 | 6.29 → 6.32 |

Each pass retains 44 probes, 44 target observations, 13 native compile/links,
13 native executions and 13 native workspaces. These are observed costs, not
new launch-count assertions. Slower Boolean/enum observations remain in the
pair; no saving or statistical speedup is claimed. Execution is Darwin arm64
only. Broader graphs, native consumers and the repository audit remain ongoing.
