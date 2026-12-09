<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Required shared-view output slots

Run `make test-native/required-output-slots/cases.tsv` with the final compiler.
The stock native runner builds each positive root under strict optimized C and
AddressSanitizer/UndefinedBehaviorSanitizer, then checks its observable result.
Rejections retain one LF-framed JSON diagnostic, its code and exact authored
primary span through unique staged byte anchors.

The cases cover exact u8/u32 and imported nominal/generic payloads; forwarding
and access after child completion; writes in both branches; direct and returned
local rebinding; distinct outputs; lender declaration order; copied views;
self-source, copied exact-input descriptors and shared backing; and once-evaluated
descriptors when a later argument changes the lender. Replacement length is checked both successfully
and at the authored out-of-bounds index. A later exact-parameter call must
check the replacement length at runtime rather than reuse the old bound.
A native File borrow-return and a required output slot coexist in one graph,
retaining their separate native-owner and descriptor identities.

Separate negatives cover missing fallthrough/branch/early-return/zero-iteration
writes, reads before initialization, wrong lenders and forwarding, local escape,
local and formal slot aliasing, access during a pending child loan, old/new
backing mutation and retirement, and element-write permission. Admission controls
keep immutable or differently typed destinations, distinct nominal identities,
field/indexed slots, partial/unknown/conditional effects, literal/import-alias/
generic exact outer output counts, optional targets,
native signatures and function-reference effect erasure closed.

No assertions depend on generated type names, C text, byte counts or module
partitioning.
