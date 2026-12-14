<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Optional result type evidence

At an existing failed optional result comparison, retain only the known unequal
builtin receiving and result types. Supported qualified and receiver unwrap,
none? and some? forms keep their original code 24 and whole-expression primary.
Existing argument, return, initializer and operator explanations provide the
receiving contract and its original declaration evidence.

The some? result uses only the parser's exact unary OptionalPresenceNegation
around its corresponding OptionalAbsence form, with the already selected bool
result. Ordinary Boolean operator result failures keep their generic fallback.
An original pending optional read separately proves its operation, unary receiver,
expected seed, planning interval and exact primary before forwarding existing
receiving roles in return-first order. No callable adapter, source locator,
resolver, expression seed or acceptance check changes.

Exact JSON and human snapshots cover lexical and field/index storage, deferred
return/initializer/operator/indirect and callable-target preparation, nullable
output presence and imported UTF-8/physical-CRLF locations. Matching forms build
and return 42. A matching explicit absence still checks successfully and retains
its runtime absence guard. Earlier argument, moved-owner, null, malformed arity,
unsupported fresh/conditional receivers and unknown operations keep their original
precedence. Native and nominal payload/expected types remain generic; inspecting
presence still has a known bool result even when the optional payload is nominal.
Failed check/build/format preserve authored input, prior output/cache files and
open descriptors. The packet unit independently tests seed, parser relation and
primary admission boundaries. Existing selected reader expectations remain exact.

Run `make test-native-optional-result-type-diagnostics` and
`make test-graph/diagnostics/optional-result-types/cases.tsv`.
