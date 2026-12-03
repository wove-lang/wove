<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Resolved indirect argument types

These fixtures explain retained closed scalar mismatches at argument roots of
already resolved indirect calls. The original Source24 code and byte span stay
unchanged. The ordinal and expected/actual types come from the checked call and
its retained mismatch. A written target can supply its actual name; an inline
`fn-ref` supplies no binding name. Interned signatures supply no parameter name
or declaration provenance.

The 35 rejecting graphs and paired CLI presentations cover literal widths,
boolean and floating types, later ordinals, local/formal values, aliases,
shadowing, interned signatures, inline targets, metadata, generic/imported
bodies, and UTF-8 paths with CRLF source. Earlier target, result, arity,
resolution, nested-expression, and metadata failures keep their original
explanations. Direct-call diagnostics keep their separate contract.

The CLI manifest also preserves poisoned output on check-only and rejected
publication commands. Three accepted binding/inline/alias cases retain native
result 42 under strict optimization, warnings, and sanitizers. The separate
packet unit checks malformed facts, optional evidence, owned source snapshots,
and exact/short/zero-capacity serialization.
