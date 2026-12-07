<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Shared array-view fields

`cases.tsv` uses the ordinary installed-compiler runner. The four native cases
retain the suite's `-O3`, strict warnings, ASan and UBSan flags and return 42.

`values.wove` observes bool, u32 and nominal record elements through compact and
canonical fields, copied holders, helper arguments and a source-derived result.
`generic.wove` checks imported defining identities, concrete and generic holders
of specialized record elements, nested holders, replacement and the previous
copied value. Its replacement uses the existing named-result storage contract.

The failure cases retain exact authored diagnostic locations for element and
nominal mismatches, readonly access through a mutable holder, lender movement and
mutation, a replacement loan surviving its inner scope, local escape and a false
`from` origin. Mutable view fields retain their existing type rejection.

The two metadata cases preserve the existing public invariant report: direct
fixed-backed bool views satisfy length bounds, while an inapplicable numeric
bound stays informational. They add no named-view extent propagation; that
separate proof improvement is tracked in #2282.

`owner-elements.wove` retains an entire owning row as the element of both a
local generic holder and an imported generic alias. Its nested reads sum the
stored values; copying a holder preserves the same lender. The paired flat-view
rejection protects the original element contract, and `owner-source-write.wove`
rejects mutation of a lender retained by the nested descriptor. `element-keys.wove`
checks adjacent fixed-row and callable element identities through the same
imported generic holder. The encoder rejects a missing canonical row key.
