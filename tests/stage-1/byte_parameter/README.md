<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These fixtures exercise the seed's compiler-needed `([] u8)` value parameters.
`repro.wove` retains the original seed rejection/native exit-42 example.

`transfer` and `empty` pass a fresh byte owner through ordinary parameters,
forward it into a result record, and transfer that record through the existing
record API. A counter verifies left-to-right, single evaluation. A caller-owned
guard remains live. The native observer compares original address bits and
extents while each owner is live; it neither retains nor dereferences a pointer.

`cleanup` checks both selected arguments, each unselected parameter's cleanup,
unmoved normal/early returns and an unused empty parameter. The unchanged
allocation ledger checks original descriptors/backings, exact reverse cleanup
and no extra allocation or drop. Both seed and general final-compiler tests use
that ledger. Source negatives retain explicit move and exact element boundaries.

The seed admits only builtin byte owners here. Other unbounded array parameter
elements and taking fields from owning records remain separate language slices.
