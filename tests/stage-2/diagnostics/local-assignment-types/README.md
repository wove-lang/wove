<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Writable local assignment type diagnostics

[#1753](https://github.com/wove-lang/wove/issues/1753) explains an existing closed
scalar mismatch at the actual RHS of an ordinary writable local assignment.
Source 24 and the authored RHS primary stay unchanged. Internal reason 44,
`local_assignment_type_mismatch`, renders as `binding.assignment_type_mismatch`
with the existing expected/actual type fields and safe guidance to supply the
binding's declared type. It has no argument ordinal, parameter or field role.
The already selected declaration's original name may remain binding evidence;
missing optional text never discards the proven type mismatch.

The statement checker transports only its already selected lexical `let-mut`
declaration identity. The failure-only projector checks the original RHS root,
span, copied seed, selected declaration type and unequal closed scalar facts.
It performs no binding or type lookup. Earlier target, ownership, operand,
call, field and shape failures keep their original order and diagnostics.
Mutable scalar formals, native/global stores and other assignment categories
have no ordinary-local capability. Nominal, owning and unproven type facts
remain outside this slice.

At the existing failed ordinary call-result check, the same selected local
identity can retain a plain Wove callee's already known closed result. The
untouched pending seed, original call span and immediate statement parent must
agree. Existing return, argument and operator proofs retain precedence. No
second resolver, type lookup or assignment-role scan runs. Native, indirect,
provenance-bearing, owning and nonplain specialized result contracts keep their
existing paths. Result incompatibility still precedes later missing arguments
or unresolved operands; matching-result arity and ownership errors retain their
original meaning.

The shared owned packet supplies both JSON and human output. Twenty-three unit
contexts cover optional binding snapshots and paths, empty/reversed/out-of-range
coordinates, closed bool/float/wide types, stale unrelated facts, invalid types,
ordinals, parameter identity, source/argv namespace, numeric code and warning
guards. Source strings deliberately do not describe an assignment. The unit
mutates all input snapshots and context after preparation, then checks exact,
short and zero writer capacities, short traversal stacks and repeated output.

Fifty-two authored programs contain twenty-two explained mismatches, twenty-six
unchanged rejection controls and four accepted programs. They cover literal,
local and formal values, reverse types, bool/float/integer families, attached
metadata, UTF-8/physical CRLF, imported and generic bodies, lexical shadowing,
and plain ordinary call results. Genuine malformed metadata and unsuffixed
integer failures remain negative controls. The 121 CLI rows include paired
JSON/human and default JSON output, twelve production cc/bin failures preserving
previous artifacts, and four strict sanitizer native executions returning 42.
The accepted programs also retain opaque C byte equality and runtime behavior
against the independent baseline.

The supplied graph manifest has 49 cases: all 48 authored rejecting programs
plus the existing mutable wrong-value case. All original error headers remain
identical. An audit of 442 existing generic Source 24 native-CLI JSON rows found
eight direct bare `set` RHS candidates. Four improve, with three existing human
counterparts and three existing graphs adopting exactly their checked local
role. The existing mutable wrong-value row also gains a supplied graph. The
other four candidates stay unchanged. None of the 912 generic Source 24
header/profile records has that authored RHS shape; 315 valid JSON/JSONC
manifests contain no further generic Source 24 object. Only Wove token ancestry
and schema-qualified diagnostic records are inspected; C is never parsed and
expectations are not regenerated wholesale.
