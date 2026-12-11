<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numbered owning-record cleanup and one-body clamp

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined two
unambiguous cases in `tests/stage-2/numbered_units/cases.jsonc` on actual
master `60523da21c16700dfed9345fc0ffd416244153af`.

Keep the owning-record ABI and cleanup graph's original two native layouts,
allocation-tracked runtime, `-Dmain=wove_test_main` flag, cleanup consumer and
exit42/empty streams. Keep every authored function's unique native definition
and the three original cross-object imported-callee identities. The split
layout must still compile separate real objects; source-to-native identity
comes from the existing checked Wove name fixture.

Keep the second graph's requested8 one-body fallback with its original tiny
scratch budget, complete serial byte equality, public native entry, actual
execution and exit42/empty streams. This case deliberately checks the serial
clamp, so requiring one complete part remains meaningful.

## Replace incidental physical details

Retire fixed C-part filenames/order, encoded function spellings and per-part
owner assignments in these two cases. Native `nm` facts verify each authored
function has one real definition across all actual objects. The requested
imported callees require actual undefined references and unique definition
owners. All original definition/import target sets map exactly to unique
authored names. Private function visibility and valid grouping may change.

These cases have no explicit data/worker expectations or binary assets.
Their old implicit prohibition on generated private data is an implementation
detail; actual execution, ownership cleanup, native ABI and unique function
ownership remain the behavioral controls. Other data/worker consumers keep
their existing contracts. No ambiguous function, structural first provider,
encoded-key decoding or numeric ordinal is used as provenance.

Reuse the existing checked-name runner route without modifying any helper.
The stock source target supplies its normal name-fact fixture through the
optional `--names` argument. All 23 unselected case blocks remain byte-exact,
including diagnostics, short-buffer controls and real native effects.
Complete framed deterministic replay, serial equality, bounds and original
rejections stay on the existing runner. No native C/header text is interpreted,
bridge declaration rechecked, or compiler/language/test framework added.

## Review correction

The submitted split layout initially omitted its three replacement import
selectors. Restore `transfer`, `write_first` and `read_first` on requested2.
The original timing packet is retained as history; its import-reference
retention claim is superseded by the corrected receipt. That receipt compares
each actual replacement import-target set with its original per-layout union.

The corrected complete25-case numbered run passes (17.48 wall/8.74 CPU
seconds), with all ordered launch statuses and counts unchanged. The opaque
packet control again passes six replays and three real native executions.
Using its actual native object tables, removing each of the three required
undefined references, or all such references, is rejected. No baseline is
replayed, compiler/fixture built, or new tracked test added for this correction.

## Validation and costs

Run the complete 25-case general numbered manifest through its existing
runner before/after with the exact stock toolchain, flags and both runtime
products resolved by `test-stage-2-source`. This is the whole numbered
manifest, not a claim to have rerun that larger aggregate target's unrelated
unit producers. The genuine current final, SourceProbe and name fixture are
the same in both phases. Every retained ordered status sequence matches.

| Observation | Before | After |
| --- | ---: | ---: |
| SourceProbe invocations | 107 | 107 |
| Checked-name invocations | 0 | 2 |
| Native Clang invocations | 97 | 97 |
| Native object `nm` invocations | 61 | 61 |
| Native executions | 36 | 36 |
| Wall seconds | 21.81 | 17.41 |
| User plus system CPU seconds | 8.85 | 8.77 |

Timings are one sequential pair with normal host caches and no speed claim.
The two extra checked-name calls resolve the migrated graphs; no native
compiler or execution call is added. Both phases use `-O1
-fno-inline-functions`, original per-case flags and isolated fixture state.

Setup stays outside timing. Before: the normal stock recipe builds the tracked
runtime and refreshes SourceProbe (17.51 wall/17.38 CPU seconds); ordinary
runtime and the existing name fixture are reused. After the Makefile change,
honor the normal SourceProbe/name-fixture prerequisite recipes (32.22/32.16
seconds). All five final/probe/name/ordinary/tracked runtime hashes are equal
across phases. No compiler/parent build or version restamp occurs.

A focused control outside the pair renames C parts and reverses complete
packet order without changing any opaque payload byte. All six complete
packet replays and three actual native executions pass, retaining the tracked
cleanup consumer, flags, serial equality and one-body clamp.

Reuse genuine producer `eb4676360b24c553d892066b31f88a538cf231ec`, actual
`wovec 0.0.261211.0346-eb46763`, SHA256
`19d8e8edbb036adbb96c51447502151ed004c0581500081c32f4c7f42ef8922e`,
with its frozen original normal/C3/version/source receipts. Only reviewed
test/audit changes and prior inventory-test wiring in Makefile intervene to
this parent; production compiler/providers/runtime and compiler/runtime
recipes match. SourceProbe `c49918f7`, name fixture `73f3e8a3`, ordinary
runtime `16fdde01` and stock tracked runtime `98b519fb` retain full hashes in
the product receipts.

Evidence is under `build/numbered-cleanup-ownership/delivery-60523da/`.
Other generic/provider/data ambiguity, worker consumers, CLI failure groups
and four purpose-sensitive graph rows remain separately audited. The wider
audit remains active; this is not all-tests completion.
