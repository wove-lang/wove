<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Array length result type evidence

The existing failed length-result comparison already knows its result is u32.
Retain only known unequal builtin names and reuse the established consumer's
argument, return, initializer, assignment, condition or operator explanation.
Keep the combined length/store condition and its original execution order:
the failed canonical result precedes later operand grammar and receiver lookup.
Missing receivers and receiver-form resolution retain their earlier boundaries.

Exact public JSON and human cases cover canonical and receiver forms, fixed and
dynamic arrays, second and indirect arguments, imported UTF-8/physical CRLF and
receiving declaration evidence. Check/build/format failures preserve prior
inputs, output/cache files and open descriptors. A matching inferred/explicit
u32 length result builds and returns 42.

Store-context, native and nominal expected types retain the original generic
fallback. Matching-result extra operands, missing receivers and earlier arguments
retain their original errors. The packet aggregate checks missing/equal builtin
facts and absence of invented reason, identity or declaration evidence. Existing
renderer/capacity tests remain shared. Getter-result and bracket-primary transport
are outside this contract; index/range and unknown-operation diagnostics already
have separate dedicated suites.

Run `make test-native-array-length-type-diagnostics` and
`make test-graph/diagnostics/array-length-types/cases.tsv`.
