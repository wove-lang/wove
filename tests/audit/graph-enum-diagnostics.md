<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Supplied-graph enum diagnostic contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
payload-arity, duplicate-case and missing-case graph-language manifests on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`.

These are source-probe graph checks, distinct from installed CLI diagnostics.
Keep both phases. Within the graph phase, the duplicate/missing suites repeat
24 complete contracts: identical supplied file identities, virtual paths, source
bytes, mode/options, environment and full expected output. Physical fixture
paths differ, but each supplies the same bytes under the same graph identity.
No Wove or C syntax is parsed to infer equivalence.

Keep one owner per contract. The two primary duplicate cases and five
ownership/resolution/malformed/binder precedence cases stay in the duplicate
suite. The missing-match and remaining shared controls stay in the missing
suite. All imported, specialization, diagnostic-context and distinct precedence
cases remain. Every authored code, primary span, context, binding, evidence and
count row stays exact. Matching numbers alone never authorize removal: full
source and diagnostic contracts must match. Generic/ownership/unknown-name and
malformed-source failures retain one complete proof each.

All 119 original cases map to 95 retained contracts, whose complete materialized
hashes are reverified after filtering. Every surviving manifest block is
unchanged. No native execution, compiler implementation, shared consumer or
framework changes. The payload-arity manifest remains unchanged and is retained
as an independent complete group.

All six full original/final group runs pass. Reuse the existing final-built
source probe from genuine producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, preserving its candidate-source
attribution and original feature context. No compiler or fixture is rebuilt.
Both sides use the same probe, native observer and environment; the stock
consumer creates no host temporary directories for these rejecting graphs.
CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Payload-arity probe calls | 31 | 31 |
| Duplicate-case probe calls | 43 | 26 |
| Missing-case probe calls | 45 | 38 |
| Total probe calls | 119 | 95 |
| Real Clang target observations | 119 | 95 |
| Syntax / object / link / native execution / host setups | 0 | 0 |
| Wall seconds | 17.37 | 14.34 |
| User + system CPU seconds | 10.83 | 8.72 |

These totals sum one observed pair per group, without a statistical speedup
claim. The unchanged arity group is slower in its final observation
(4.91 → 5.97 seconds); that observation remains in the total. The benefit is 24
fewer duplicate source-probe processes and Clang target observations while
preserving every distinct graph
contract and the separate installed-CLI coverage.
