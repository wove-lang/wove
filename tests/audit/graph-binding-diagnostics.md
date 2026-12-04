<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Supplied-graph binding diagnostic overlap and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined graph
assignment-ownership, function-reference, local-assignment-type, non-callable,
unresolved and unresolved-call manifests on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`. The first five rejecting-only groups
have no remaining exact aliases. The unresolved-call overlap pass is complete;
its seven accepted generated-C width headers were queued at that step. The
separate [framing pass](graph-emission-framing.md) completes them while keeping
all seven success controls.

A read-only structural inventory of 45 graph diagnostic manifests, after the
enum cleanup, covers 1507 cases and finds nine further full-contract overlaps.
That inventory is not a complete audit or execution qualification of all 45
groups. The focused cleanup below covers only the six named groups.

Two local-assignment precedence cases repeat complete ownership contracts;
retain their owner in assignment-ownership. One non-callable case repeats an
unresolved function-reference contract; retain its owner in function-references.
Six unresolved-call controls repeat reference/type/field/name/worker/variant
resolution contracts; retain their owner in unresolved. All 178 originals map
to 169 retained cases with identical virtual file identities, source bytes,
options/mode, environment and complete expected packets. Every surviving block
is byte-identical. No C or Wove syntax is parsed to infer equivalence.

Keep all distinct typed reasons, exact primary and related spans, binding and
evidence rows, argument counts, unresolved target/type/ownership precedence,
imported/generic contexts and successful controls. Numeric codes alone never
authorize equivalence or reinterpretation. Graph transport remains separate from
installed CLI diagnostics and its native/build/publication proofs.

All twelve full original/final group runs pass. Reuse the existing final-built
source probe from genuine producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, preserving its candidate-source
attribution and original feature context. No compiler or fixture is rebuilt.
Both sides use the same probe, native observer and environment; the stock
consumer creates no host temporary directories for these cases. CPU includes
the runner and waited children. No shared runner or framework changes.

| Work | Before | After |
| --- | ---: | ---: |
| Assignment-ownership / function-reference calls | 23 / 28 | 23 / 28 |
| Local-assignment / non-callable calls | 49 / 26 | 47 / 25 |
| Unresolved / unresolved-call calls | 20 / 32 | 20 / 26 |
| Total probe calls / Clang target observations | 178 | 169 |
| Syntax / object / link / native execution / host setups | 0 | 0 |
| Wall seconds | 21.83 | 19.63 |
| User + system CPU seconds | 15.54 | 14.94 |

These totals sum one observed pair per group, without a statistical speedup
claim. Individual observations can be slower, including the unchanged
unresolved group (1.94 → 2.98 seconds); all observations remain in the total.
The benefit is nine fewer duplicate probe processes and Clang observations,
while every distinct contract and all seven existing success controls remain.
