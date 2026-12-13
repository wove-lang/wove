<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Optional readonly-view output slots

These stock native CLI cases exercise the qualified ordinary-helper role
`(optional (mut &[]T))`, represented as NULL or a descriptor pointer.

The native controls cover absent and present arguments; exactly-once lender
argument evaluation for None; descriptor copies and rebindings; exact formal
forwarding; checked None/Some and destination choices; prefix/postfix guarded
stores; a guard that traps before an effectful RHS; completed child writes in
a store RHS; known-None duplicate forwarding without slot loans; absent calls
without backing publication; written/absent joins followed by presence
refinement; readonly unwrap snapshots surviving a later slot rewrite; u32 and
imported generic nominal payloads; and shared native Owner coexistence.
They use strict optimized C and AddressSanitizer/UndefinedBehaviorSanitizer.

Rejections retain exact original primary spans and loan-conflict reasons for
aliased or pending slot loans and conservative old/possible backing histories.
Separate controls cover missing present writes, branch and zero-iteration
paths, read before write, wrong lenders, local and destination lifetime escapes,
nominal mismatches, readonly/field/indexed destinations, retained handles,
unwrapped actual addresses, bare optional stores, and literal/imported/generic
exact outer extents. Rejected fixtures retain their authored formatting.

The indexed shared-pointer-slot refusal stays at its original receiver boundary.
An invalid index control verifies this unsupported transport is rejected before
index planning; independent native/scalar indexed element addresses remain a
separate admitted category.
