<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compiler-needed owning Boolean arrays

`claims.wove` exercises the Boolean suppression predicate used by inspect's
binding-use table. It returns an owning Boolean-array field from a constructor,
checks every zero-initialized value, stores true and false through mutable views,
and observes the same original slots through shared views and record references.
It uses both normal and early returns.

`make test-seed-owned-bool` uses the real seed, generated native execution and the
shared allocation ledger. `make test-native-owned-bool` uses the normal final
compiler and the same Wove fixture/ledger. The ledger requires two allocations
of four native Boolean elements and both original backing/descriptor pairs to
be freed, once each, before the next allocation and process return. It neither
reconstructs storage nor treats exit status as cleanup proof.

The focused seed extension admits only `bool` beside its existing owned-element
types. Allocation, checked access, views, field ownership and cleanup retain the
existing lowering. This does not broaden seed scalar support or add validation.
