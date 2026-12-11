<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numbered value layouts, callable signatures and owner ABI

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined eight
unambiguous cases at indices 13, 14, 15, 20, 21, 22, 23 and 24 in
`tests/stage-2/numbered_units/cases.jsonc` on actual master
`6facfe59c7e736262bc518ba5059de3222a1e603`.

## Retained behavior

| Cases | Contract |
| --- | --- |
| 13 | Nested owning fixed-array slots, zero extents, caller-visible mutation and tracked cleanup across serial/split layouts. |
| 14–15 | Aliases and colliding structural layouts preserve by-value array/record ABI, results and owned backing through file permutation and an earlier unrelated layout. |
| 20–21 | Equal and distinct callable signatures, zero-argument calls and forwarding retain result42 across file permutation and an earlier signature. The public native entry has one owner. |
| 22–24 | Generic records/enums transfer real owned payloads and preserve variant/field behavior across file permutation, an earlier variant and same-spelling types from distinct canonical modules. |

Keep every original Wove source byte, file order, entry, mode, target context,
scratch/output budget, native flag, execution argument, result and stream.
Keep the native fixed-array, structural-layout and nested-enum consumers and
their allocation-tracked runtime. The two callable target contexts remain
macos/aarch64 and linux/aarch64; native execution is on the Darwin arm64 host,
not a claim of execution on Linux.

Keep all 12 requested layouts, actual separate-object ABI boundaries, complete
framed deterministic replay, serial payload equality, exact-fit controls and
original one-byte-short Source16 packets. Their old case labels retain the
fixture history; numeric ranks and generated payload-member spellings are no
longer asserted. Native typed calls, actual values and cleanup exercise the
underlying layout/member behavior.

## Replace incidental physical expectations

Use the existing checked-name fixture and numbered runner route to resolve
unique authored functions. Each has one real native definition across the
actual emitted objects. Preserve each requested layout's complete original
import-target union: every required callee needs a real undefined reference
and a unique definition owner. The replacement sets are independently equal
to the original native definition/import sets for every selected layout.

Retire C-part filenames/order, encoded symbol spellings, per-part owner maps
and consumer-part assignments. Unique function selectors require no arbitrary
structural first provider, decoded key, ordinal or new provenance capability.
These eight cases contain no explicit data/worker expectations or binary
assets. Their implicit prohibition on generated private data is incidental;
other consumers' explicit data/worker contracts remain unchanged.

All 17 unselected raw case blocks remain byte-exact, including the corrected
three imported-callee assertions in the earlier owning-record cleanup case.
No runner, helper, compiler, Make recipe, language capability or native
consumer changes. No C/header payload is interpreted and no bridge declaration
is revalidated.

## Validation and costs

Run the whole 25-case numbered manifest before and after through the existing
runner under the exact stock `test-stage-2-source` toolchain, flags and both
runtime products. This does not claim to rerun that aggregate target's other
unit producers. The same genuine final, probe, name fixture and runtime
products are used in both phases. Every retained ordered process category and
status is identical; only eight additional checked-name queries are added.

| Observation | Before | After |
| --- | ---: | ---: |
| SourceProbe invocations | 107 | 107 |
| Checked-name invocations | 2 | 10 |
| Native Clang invocations | 97 | 97 |
| Native object `nm` invocations | 61 | 61 |
| Native executions | 36 | 36 |
| Wall seconds | 22.21 | 15.20 |
| User plus system CPU seconds | 8.85 | 8.75 |

This is one sequential pair with normal host caches and no speed claim.
Both phases retain `-O1 -fno-inline-functions`, original per-case flags and
isolated mutable fixture state. Setup is outside the pair. Reuse the qualified
products already built for the preceding actual-master carry: there is no
compiler, parent, probe or fixture build and no version restamp.

A focused control outside the pair renames C parts and reverses the complete
packet order while retaining every opaque payload byte. All 24 complete
packet replays and 12 original native executions pass. Removing each required
undefined reference from the actual object tables, or all such references,
fails: 19 rejecting import controls pass.

Reuse genuine producer `89feac449507487d5537bba8fcd09293a188cb40`, actual
`wovec 0.0.261211.0545-89feac4`, final SHA256
`252264d707011252e02e9f7ee1cb453c2211a4b3e3b71c7223598d69f652d8e3`,
with its original frozen normal/C3/version/source inventory packet. All
compiler, runtime, bundled providers and relevant recipes match this parent;
intervening changes are reviewed test/audit updates and seed fixtures.
SourceProbe `d075da27`, name fixture `a61373d5`, ordinary runtime `16fdde01`
and tracked runtime `98b519fb` retain full hashes in the product receipts.
The later separate seed prerequisite's product and feature-branch references
are not substituted for this completed comparison.

Evidence is under `build/numbered-value-ownership/delivery-6facfe59c/`.
Fifteen general numbered cases, seven worker cases and the remaining CLI and
four purpose-sensitive graph rows stay in the retained inventory for later.
The wider audit is incomplete; this cohort does not claim all-tests completion.
