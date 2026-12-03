<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Direct element stores borrow the original owned-array field through its
writable record place. The cases compare receiver, slash-path, canonical
field-get, and explicit-loan forms for primitive and record elements, local
and mutable-reference roots, nested paths, nominal imports, and generic
whole-field types. Owning elements retain replacement cleanup.
The shared `replace` path returns the previous scalar or owner intact and
leaves the incoming value in the original field slot.

Native order probes require exactly one index evaluation followed by one
value evaluation, including before bounds failure. Negative JSON/human rows
retain immutable/shared/temporary and moved-place rejection, named and
later-operand loan conflicts, and exact index/value diagnostic spans.
The independent ledgers check normal and early cleanup. Inspect checks the
original root binding, member ordinal, writability, and mutable-loan role.

The generic fixture specializes a complete owned-array field type. Using a
generic element parameter directly inside an owned-array field declaration
is a separate source-admission boundary; these tests do not claim that
declaration shape is supported.
