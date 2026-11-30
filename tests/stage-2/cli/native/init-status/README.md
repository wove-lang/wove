<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These project-provider fixtures exercise [fresh initializer result
statuses](../../../../../stage-2/c/initializers.md) through the installed
compiler. The native fixture explicitly promises valid owned vectors on
its complete and partial statuses; no libc implementation behavior is
assumed.

The cases preserve the original native result and errno, retire all native
allocations after complete and partial calls, leave other fresh failures
inactive, and retry an inactive owner. Empty and multiple partial owners,
all native allocation boundaries, moved owners, explicit consumption and
live vector loans use the existing ownership machinery. An exit observer
proves that a second initialization of an active complete or partial owner
does not enter the producer. Opaque pointer-out, macro and variadic
initialization retain their existing scope.

Source diagnostics cover malformed fields and literals. Native diagnostics
cover absent, floating, pointer, nonconstant and oversized statuses and an
incompatible producer result. The manifest checks selected C modes and
feature settings, later-declaration source spans, inactive and unused
declarations, and preservation of existing products after native rejection.
Selected positive cases run under ASan/UBSan.

Recorder cases compare 24 ordinary initializers with their unchanged
zero-only counterparts in C11, C17 and C23, for both commands. Finite
status validation contributes one shared syntax-only Clang observation,
independent of declaration count. The zero-only baseline contributes none.
Context-sensitive status macros are captured once beside their type/value
checks; separate call sites reuse the same finite set. Multiple output
owners share one capture for their common authored list. The counter regression
explicitly allows the C2y extension warning for its deliberate `__COUNTER__`
use when compiled as C11, C17 or C23; other strict warnings remain enabled.

Run `make test-native/init-status/cases.tsv`.
