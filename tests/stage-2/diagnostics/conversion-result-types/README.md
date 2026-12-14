<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Conversion result type evidence

The existing failed conversion-result comparison already knows its destination
and receiving type. Capture only known unequal builtin names and reuse the
established argument, return, initializer and other receiving explanations.
The shared strict result factory and role projection also retain their existing
array length/getter behavior.

Exact JSON and human snapshots cover explicit, qualified, destination-qualified
and receiver integer conversions, float/bit conversions and integer byte
decoders. Arity and target checks keep their original precedence. A failed result
still precedes value-operand evaluation, including unresolved or wrongly typed
values. Missing/extra operands, unsupported targets, earlier arguments,
native/nominal expected or result types and byte-encoder results retain their
original errors. A native input may still have a known builtin conversion result.

Whole expressions and exact receiver operation intervals remain unchanged. The
narrow-primary wrapper first delegates the original whole/getter predicate.
Its separate conversion alternative requires the original parser-owned head,
checked separator, positive resolved scalar-family conversion fact and restored
source type; the existing operation catalog must confirm the captured result.
Computed receivers retain a separate unchanged pending seed, original receiver
and expected type after child completion. Return-first order and genuine call
adapters remain intact. No receiver is resolved again and no seed is rewritten.

The packet aggregate adds 30 distinct primary, dispatch and seed controls;
existing strict-factory, array transport and named-type controls remain shared.
Four graph snapshots cover chain/computed primaries, callable-target preparation
and imported UTF-8/physical-CRLF evidence. Failed check/build/format preserve
inputs, prior output/cache files and open descriptors. Matching integer forms
build together and return 42; matching computed forms also remain accepted.

Run `make test-native-conversion-result-type-diagnostics` and
`make test-graph/diagnostics/conversion-result-types/cases.tsv`.
