<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compiler-needed owning unsigned type codes

`facts.wove` exercises inspect's retained field-type storage: an owning `[]u32`
field beside Boolean seen/conflict fields, a constructor returning the complete
owner, short shared/mutable field loans, zero initialization, indexed reads and
writes, confirmation and conflict detection. Values `4294967295u32` and
`2147483648u32` preserve the unsigned high bit through both normal and early
returns. The existing allocation ledger observes all six original descriptor and
backing pairs, exact native element widths/counts, stored values and flags, and
reverse field cleanup before process return.

`make test-seed-owned-u32` uses the real seed; `make test-native-owned-u32` uses
the normal final compiler with the same fixture and ledger. This seed extension
admits only `u32` alongside the existing owned element kinds. It reuses allocation,
views, access and cleanup lowering without changing arithmetic or admitting other
primitive owners.
