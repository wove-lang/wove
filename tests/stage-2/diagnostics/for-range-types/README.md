<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Unsupported checked range types

Issue [#2302](https://github.com/wove-lang/wove/issues/2302) adds reason 70,
`control.range_type_unsupported`, at the existing post-lower width rejection.
Only after the entire lower expression and its call arguments have checked does
this boundary admit i32, u32 or u64, then check the upper bound. It now retains
the established canonical builtin actual, with the original code 24 and span.
JSON exposes `allowed_types: ["i32", "u32", "u64"]` and `actual_type`; there is
no single expected scalar, argument identity or declaration evidence. Both
presentations use one owned message and guidance to choose a supported type
that can represent both bounds. No narrowing conversion is prescribed.

Five exact explanations cover literals, a binding, a direct call, a supported
inline fn-ref call and physical UTF-8/CRLF coordinates. Eleven retained failures
protect earlier direct/indirect argument and arity checks, unknown/overflow/
Boolean/floating inference, native and nominal identities, and upper mismatch.
A strict sanitizer native42 program exercises negative i32, u32 and near-maximum
u64 ranges. The existing for graph suite retains evaluation order, iteration,
ownership and supported widths without adopting any of its expectations.
The real public-header native alias remains check-only; its source-only graph
is intentionally omitted because it has no native provider.

The actual-only payload reuses existing optional type transport with expected
and index zero. Packet tests reject missing/unknown/supported names, invented
expected types, ordinals, parameters, wrong namespace, warnings, argv and empty
primaries. Unrelated binding/evidence/counts are cleared. Owned escaped paths
and sources survive their inputs being overwritten; exact and short writer
capacities retain their boundary behavior. Upper reason 69 is independent.


### Combined range diagnostic controls

The upper-bound and unsupported-lower-type diagnostics compose without changing
checking order, admission, or primary spans. Two previous generic exclusion
controls now exercise the other completed diagnostic: `lower-unsupported-before-upper`
retains code 24 at 212..216 with reason `control.range_type_unsupported` and actual
`i64`; `upper-width` retains code 24 at 231..235 with reason
`control.range_bound_type_mismatch`, expected `i32`, actual `u64`, and the lower
expression at 226..230. Both paired public expectations were adopted from the
independently built original diagnostic implementations on those unchanged inputs.
The upper fixture graph adopts context 70 with no binding or related evidence;
the existing width graph already retains context 69. All other authored oracles
remain unchanged. Earlier individual receipts describe their original producers
and exclusions; these two interactions are the explicit composed exceptions.
