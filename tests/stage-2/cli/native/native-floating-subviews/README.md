<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Canonical native scalar subviews

The shared/mutable subview programs retain the same canonical native element and existing descriptor/lender paths as the whole-view control. Strict native observers compare original addresses, check unchanged counts and surrounding sentinels, mutate the original cells and observe them after the call. Logical source/view bounds remain independent. Native float, double and long double use structured existing native facts; an already supported int64 alias protects the general storage rule. The bundled math double_t alias exercises the same path as an equivalent user bridge.

One compiled double case owns distinct shared native-count, mutable native-count and source-range overflow refusals with exact authored runtime spans. Static cases preserve same-C-spelling nominal mismatch for whole/subviews, readonly access, source liveness and existing owning/scoped/borrowed exclusions. Ownership failure keeps its use-after-move reason, original binding and transfer coordinates. No alias erasure, array copy, field-layout rewrite or ownership workaround is involved.
