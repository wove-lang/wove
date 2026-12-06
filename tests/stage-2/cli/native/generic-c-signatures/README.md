<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generic native signatures

The project bridge proves same-type primitive and native-alias returns, explicit
native names, aliases, a generic Wove forwarding caller, fixed-function scalar
loans and single evaluation of an argument used twice by a native macro. The
real C23 `stdckdint.h` proof uses independent result/operand types for signed and
unsigned arithmetic, narrowing overflow, subtraction and multiplication.

The shared-owner macro reads the original allocation directly, independently of
translation-unit-local fixture registry state. Shared scalar macro loans remain
rejected under the existing fixed-function rule.

The existing native-owner fixture records original live objects and exact drops.
Generic native creation, shared/exclusive pointer and storage loans, explicit
consumption and automatic cleanup must leave no live objects and exactly the
expected releases. Its header is shared with the existing ownership suite.

Distinct failures retain specialization arity, call arity, argument and result
types, nominal alias identity, readonly access, overlapping loans, unknown type
arguments, duplicate type parameters, borrowed-owner consumption and access after
consumption. Expectations name authored Wove spans rather than generated names.
