<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Callable results at checked operator operands

These cases preserve Source24 and the whole inner-call primary while explaining
a checked callable result mismatch with `operator.operand_type_mismatch`. Only
the existing completed Integer/Boolean operator whitelist supplies the operand,
result and arity contract. The existing error-only context performs its single
bounded ordinal walk; no callable provider or declaration evidence is invented.

The callable-result cases cover first/second/unary operands, comparisons whose result
is bool, checked arithmetic/division, all three Boolean operators, binding and
inline targets with/without arguments, conditional targets, aliases, formals,
fields, shadowing/interning, metadata, imported/generic bodies, UTF-8/CRLF and
result precedence before inner arity/argument/name errors. The rejection
controls retain earlier operand and operator-result/arity errors, matching-result
inner argument/arity failures, other consumer roles, excluded float/shift parents,
native/worker calls, caller provenance and unrelated deferred conditional
errors. Three matching Integer/Boolean programs retain strict native result42.

Inline forwarders require the exact pending indirect call, original failed
root/target and copied expected type. Return and existing argument contexts keep
their precedence. No new operator family, cast, successful-path traversal or
public packet field is introduced.

The CLI manifest checks exact JSON/human output, poisoned output preservation,
rejected publication to explicit output paths and strict accepted execution.
The 53 graph cases include a reused legacy Boolean result-before-arity control.
Existing operator packet units cover unchanged transport and presentation.


Issue [#2781](https://github.com/wove-lang/wove/issues/2781) subsequently adds the
existing checked floating family to this same parent reader and owned type
transport. The dedicated floating suite retains the former float fallback
primary while adopting reason35; all other exclusions and precedence controls
remain unchanged.

The deferred-field row now receives existing builtin type facts from the
[ordinary field-read producer](../field-read-types/README.md). Its original
primary and earlier failures are preserved; callable-result forwarding remains
separate and does not infer a field or callable declaration.
