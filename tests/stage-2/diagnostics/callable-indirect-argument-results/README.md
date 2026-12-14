<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Callable results in indirect arguments

[#1809](https://github.com/wove-lang/wove/issues/1809), under #826, explains a
resolved indirect inner call's known unequal closed scalar result at the actual
argument root of an already checked indirect outer call. It reuses internal
reason 45, `call.indirect_argument_type_mismatch`, expected/actual type facts,
the existing argument ordinal and an actually written outer target name when
available. Source 24 and the authored inner-call primary span remain unchanged.
Inline or projected outer targets do not acquire an invented binding, formal or
signature provider from an interned callable layout.

The existing failed result check captures only the original call and copied
unvisited/pending seed, expectation and target identity. Its immediate outer
row must already be an indirect call, published after outer target, result and
fixed-arity success. The existing `indirect_argument_type_context` establishes
actual argument membership and ordinal once on failure. Two inline forwarding
sites validate the exact captured pending inner call inside the current
expression interval and reuse that same context. No target/type resolver,
successful-path pass, duplicate ordinal traversal, acceptance or schema changes
are added.

Earlier outer target/result/arity and argument failures retain precedence. An
inner result mismatch still precedes later inner missing/extra/bad/unresolved
arguments. Matching results preserve the existing inner arity/argument error.
Ordinary direct inner calls and ordinary outer calls retain their prior reason
45 and reason 12 paths. Native/worker results, nominal/owning signatures,
borrowed-result callers, other consumer roles and unrelated deferred joins retain their existing paths.

The authored programs cover explained roots, rejecting controls and accepted
programs. Bare, alias, formal,
stored, inline and conditional targets, first/second arguments, structural
interning, scalar bool/float/wide types, imports, attached metadata and
UTF-8/physical CRLF are represented. The 123 CLI rows pair JSON/human output,
check default JSON, preserve prior artifacts across twelve failing production
cc/bin commands and run all four accepted programs with strict sanitizer flags.
The graph manifest covers all forty-nine rejecting programs; accepted programs
also receive independent opaque generated-C and native-runtime comparisons.

A source audit considered 1,658 existing generic Source 24 native-CLI JSON
expectations and selected 56 programs containing authored callable types or
references. Focused before/after checks found exactly three existing roots to
explain: indirect-argument-results `inner-indirect` and `inner-inline`, and
callable-argument-results `indirect-outer`. Their paired JSON/human and graph
contexts adopt only the proven reason-45 facts. Inputs, flags, status, primary
spans and publication rules stay unchanged. The own operator-root control retains the actual #1805 base reason-35 output;
the own assignment-root control retains the actual #1808 base reason-44
output.

The deferred-field row now receives existing builtin type facts from the
[ordinary field-read producer](../field-read-types/README.md). Its original
primary and earlier failures are preserved; callable-result forwarding remains
separate and does not infer a field or callable declaration.
