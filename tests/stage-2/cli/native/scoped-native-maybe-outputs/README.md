<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The existing native output cases retain their separate-input always/maybe
contracts and all original diagnostics. The `inout-*` cases use explicit native
self-source declarations on initialized named scoped pointer slots.

The original native control and Wove executions observe actual advancement,
null publication, null-slot absence, stored-null values, error/no-write paths,
old pointer copies, fixed subview address/guards, and operation/write counts.
Maybe and always declarations use distinct native functions with honest write
guarantees. Native state is defined once in `inout.c`, linked through the public
project profile, independently of generated translation-unit grouping.

A rebound cursor returns only its actual current source while an old copy keeps
its original lender. A scoped helper permits source mutation and retirement after
its local cursors end. Separate rejections protect uninitialized, immutable,
wrong-nominal, raw and missing-origin values; opaque and ordinary self-source
roles; overlapping slots and later read/rebind/source-write operands; lender
mutation, retirement and replacement; old-copy obligations; and conservative
history after native null observation. Each rejection retains exact authored
primary anchors and its meaningful ownership reason/name where applicable.
