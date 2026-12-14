<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generic constant read type evidence

An already rejected read of a generic `bool`, `u32`, or `i32` constant retains
its known unequal builtin expected/actual types. Existing role projectors
explain the failure; the producer does not choose a cause or infer a callee,
argument, binding, or declaration.

The native recipe keeps exact public JSON and human output for direct,
indirect and inline calls, returns, operators, conditions, allocation counts,
and assignments. It also checks native builtin contracts, second-argument
identity, and imported UTF-8/CRLF locations. Rejected check/build/format
commands preserve staged sources, previous outputs, cache bytes and open
descriptors. A matching specialization builds and returns 42.

Controls preserve resolution, arity, specialization, earlier operand and result
failures, lexical shadowing, ordinary literal explanations, and native/nominal
fallback. The packet aggregate's focused factory unit checks missing/equal
facts and absence of invented provenance or resolved-type fallback. The graph
manifest checks direct and imported file identities, primary spans, binding
spans and parameter evidence through the original source probe.

Run `make test-native-generic-constant-type-diagnostics` and
`make test-graph/diagnostics/generic-constant-types/cases.tsv`.
