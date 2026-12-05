<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Borrowed-result and optional-owner consumers

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Four complete
manifests retain 17 cases, five native executions and twelve exact negative
packets, including the moved-owner evidence row. Five successful emitted-byte
counts become the existing complete emission frame with the same authored
file/start/end coordinates. No fixture, runtime diagnostic, capacity, native
flag, runtime choice or runner changes.

| Manifest | Cases | Native runs | Changed headers | Exact negative blocks |
| --- | ---: | ---: | ---: | ---: |
| `borrowed_results/cases.tsv` | 9 | 2 | 2 | 7 |
| `borrowed_results/tracked.tsv` | 1 | 1 | 1 | 0 |
| `optional_owners/cases.tsv` | 6 | 1 | 1 | 5 |
| `optional_owners/tracked.tsv` | 1 | 1 | 1 | 0 |

The returned mutable range keeps relative indices and updates the selected
record field while a disjoint sibling field stays writable. The static-view
case deliberately keeps its padding and colliding source/parameter row indices:
a module view must not acquire an unrelated scratch parameter's loan. The
tracked cursor case retains forwarding through reordered parameters, projected
record views, cursor progress, a shared tail, and later movement of the original
owner after the loan ends. Its native probe and allocation hooks stay intact.

Borrowing rejections retain complete packets for escaping a callee-owned
buffer, mixing a returned record's provenance, writes during an active loan,
exclusive-loan preservation, unknown provenance, mismatched descriptor access,
and a temporary borrowing call without the required lexical binding.

The optional-owner native case still traps at fixture file 0 bytes [271,295)
with exactly `runtime error: missing optional array`, exit 1, empty stdout and
the final newline. The tracked transfer case retains absent/present-empty
separation, forwarding, relay, unwrap and dropped owners. Both existing tracked
C probes remain opaque, byte-identical inputs compiled by the ordinary native
consumer. Scalar payload, implicit copy, use after move with its evidence,
active payload loan, and wrong optional-result type remain exact rejections.

All original budgets remain 65536; no exact-fit boundary is claimed. Native
entry renaming and both probe-source operands remain unchanged. The two tracked
manifests still select the tracked runtime, and the other two select the
ordinary runtime. All 24 explicit fixture/support input hashes remain equal.
Only authored Wove and manifest metadata were inspected; generated C and the
native probe bodies were not inspected.

Both complete original/revised passes succeed. All 22 actual probe/native
status and full-stream hash pairs match, and all five within-run native
workspace state pairs per pass are unchanged. Each pass still has 17 probes,
five driver-observed native compiles, five runs and five fresh workspaces.
Helper-internal native children are outside these counts.

| Single observation | Original | Revised |
| --- | ---: | ---: |
| Summed wall seconds | 2.154 | 1.585 |
| Runner + waited-child CPU seconds | 1.046 | 1.097 |

CPU increased in this observation. Host caches were not reset; no statistical
speedup or launch reduction is claimed. The benefit is removing incidental
output widths while retaining complete frames and behavioral/error oracles.

Reuse the existing ordinary SourceProbe
`80eb94092a44661cdfcb7f79431917841be8ba446592ae9651c47b204abf26d8`
and ordinary runtime
`b7cb6144ee341ff7b5d778a836bd901aaeb58249e14df5da396fc63ecdff2dfc`.
Their actual source is `a16aa1d7b901365b010f3e4b00fc98d12a154e7c`; implementation
and providers equal the audit base `a651c76d3e1d3df97f63264f3c4f70a30787e1a7`,
whose differences are policy/test/docs only. Original producer attribution is
retained. Build only the missing stock `runtime.tracked.o` once at that base,
SHA-256 `eed1e120192b3131d4df2a59e51c946c2071e5266731dd1e2ffe26eeee76499a`,
with the actual ordinary Make command echo retained. It uses O1, no-inline and
malloc/calloc/free remapping, with no explicit C standard flag. Reuse the same
three immutable products for both passes. No compiler or SourceProbe build is
needed. Native execution is Darwin arm64; the wider audit remains ongoing.
