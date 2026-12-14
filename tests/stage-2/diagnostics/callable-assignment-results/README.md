<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Callable results in ordinary local assignments

[#1807](https://github.com/wove-lang/wove/issues/1807), under #826, explains a
resolved callable result rejected at the actual RHS root of an already selected
ordinary lexical `let-mut` assignment. It reuses internal reason 44,
`binding.assignment_type_mismatch`, with the existing expected/actual type facts
and selected local declaration's optional name. Code 24 and the authored RHS
span remain unchanged. No callable declaration or signature provider is inferred
from an interned callable layout.

The existing failed result check retains closed unequal scalar facts only when
the original call, copied expectation, direct statement parent and selected
local declaration agree. The existing statement/local capability travels through
the existing deferred-call functions. Two failure-only inline forwarders require
the exact original pending root, span, expected type and target seed before using
`local_assignment_type_context`. No binding or type lookup, new successful-path
pass, schema or acceptance change is added. Bare `set` and receiver `.set` use
the same selected binding identity.

Earlier target and ownership failures retain precedence. Result mismatch still
precedes later inner arity, argument and unresolved-name failures. Matching-result
calls retain their arity and argument diagnostics. Mutable formals, field/array
and owning destinations, declarations, nested operators/arguments, return roots,
borrowed-result callers and unrelated deferred joins/projections retain their
existing paths. Owning callable signatures rejected while forming `fn-ref` are
explicit earlier-rejection controls, not evidence about later moved arguments.

The authored programs cover explained roots, rejecting controls and accepted
programs. They include aliases,
callable formals and stored targets, inline and conditional targets, scalar
bool/float/wide families, shadowing and structural interning, imported and generic
bodies, attached metadata, UTF-8/physical CRLF and result-before-inner-failure
precedence. The 123 CLI rows pair JSON/human presentations, preserve poisoned
artifacts across twelve production cc/bin failures, check default JSON output,
and run all four accepted programs under strict sanitizer flags. Accepted output
also has independent opaque generated-C and native-runtime comparisons. The
supplied graph manifest covers all forty-nine rejecting programs.

A source audit considered 1,646 existing generic Source 24 native-CLI JSON
expectations and identified 51 programs containing authored callable types or
references. Focused before/after checks found exactly three newly explained
assignment roots: the existing local-assignment `indirect-result`, indirect-return
`nonreturn-assignment`, and indirect-argument-result `outer-result-assignment`.
The current #1799 base adds its `assignment-root` as a fourth existing case.
These JSON/human presentations and graph contexts adopt only reason 44 and its
proven facts; inputs, invocation flags, primary spans, status and publication
rules stay unchanged. The own nested-argument control retains the incoming #1799 reason-12 output
byte-for-byte; the #1805 base adds its `assignment-root` as a fifth existing case, and the
own nested-operator control retains its incoming reason-35 output.

The existing field-store and array-store exclusion pairs and graphs are
subsequently adopted by #2276 as reasons38/37 using their checked nonlocal
write-value contracts. The local44 helper and all actual local assignment
observations remain unchanged. Deferred conditional projections and other non-call or unproved consumers
retain their original fallback.

The deferred-field row now receives existing builtin type facts from the
[ordinary field-read producer](../field-read-types/README.md). Its original
primary and earlier failures are preserved; callable-result forwarding remains
separate and does not infer a field or callable declaration.
