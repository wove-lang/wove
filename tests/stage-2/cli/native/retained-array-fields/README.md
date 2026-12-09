<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Retained readonly array fields

The public native CLI cases construct and move `Envelope { rows: []Window }`
where each `Window` retains a shared view. Controls cover declaration order,
imported generic aliases at two distinct integer widths, nested cleanup owners,
fixed-array contents, recursive owning types, helper reads and selected or whole
readonly results after local container cleanup. Every successful case runs at
strict O3 with ASan/UBSan and returns 42 with empty streams.

The negative cases keep exact authored primary spans for backing mutation,
owner-slot loans, moved-source reuse, implicit owner copying, nominal element
mismatch, local or owned backing escape, and a result naming the wrong formal.
The recursive by-value layout diagnostic remains distinct from legal recursive
owned storage.

`tracked.tsv` uses the existing ownership runner and allocator ledger. Each
case checks every allocation and exactly-once release in its original identity
and order. Captured backing is independent of the array-owner storage; nested
owners and returned readonly values must preserve that separation.

`tests/stage-2/retention/closure.wove` tests classification separately: finite
cyclic closure, declaration-order independence, idempotence, exclusive-content
propagation, shared-reference boundaries, missing identities and an exact graph
domain. Those metadata facts supply no initialized payload or lifetime proof.

Partial owner-field takes and whole-owner replacement are separate #1357 gaps.
These tests do not turn their current failures into intended language rules.
