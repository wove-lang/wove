<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The authored `abs` probe protects local native function-reference admission.
The translation-local native target verifies its actual callback address across
C-header aliases, indirect calls and a function value returned from another
Wove module. The native compiler owns the fixture and its pointer types.

Paired controls keep ordinary direct macro, variadic, fixed-operand, string
and snapshot behavior while rejecting references whose contracts
the current scalar callable model cannot retain. The wrong-argument case keeps
the exact authored indirect-call signature and diagnostic.

Native scalar callable aliases are covered by the adjacent
`native-scalar-callables` suite, including indirect calls and exact identity.

A separate native compile failure leaves Clang responsible for an incompatible
function pointer. Valid direct scalar conversions do not erase the function
value's authored signature or replace the original native target.
