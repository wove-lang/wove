<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Typed for-range upper bounds

Issue [#2301](https://github.com/wove-lang/wove/issues/2301) adds reason 69,
`control.range_bound_type_mismatch`, at the existing Source24 rejection of an
exact upper bound. The lower expression is checked first, including its call
arguments, then admitted only as i32, u32 or u64. The upper expression must
match that same exact type. No range is implicitly a u32 range.

The checker retains the original EntryRead builtin proof before BodyPlan
normalization. A failure-only projector requires the exact authored for/range
and upper-root links, original primary, copied expectation and completed lower
row. It does not assume a completed loop statement: that row is published only
after both bounds succeed. The lower expression's known original location is
related evidence; the owned packet supplies one explanation and repair to both
renderers. Selected ordinary/plain and checked-callable result failures retain
the same proof through both existing deferred exits. Specialized resolution,
parent completion, rechecking and source-spelling type inference are unchanged.

The fixtures preserve literal/binding/direct/callable/imported and deferred
upper failures, all three exact expectations, Boolean/floating actuals, lower
call evidence and physical UTF-8/CRLF spans. Nested argument/operator errors,
matching-result argument/arity failures, lower unknown/overflow/unsupported
widths, native/nominal identities and existing loop/iterator controls retain
their independent observations. Lower admission is separately queued in
[#2302](https://github.com/wove-lang/wove/issues/2302); reason 70 is not added here.

The existing width graph opts into context and adopts reason 69 while retaining
code 24 and bytes 231..235. Its lower evidence is bytes 226..230. Existing
immutable-binding and iterator-loan source fixtures are reused. The affected
for graph suite also preserves bound evaluation once left to right, continue,
empty/reversed ranges and supported signed/unsigned execution. A strict native
fixture checks negative i32, u32 and near-maximum u64 loops; a build-path failure
preserves previous output. No historical array suites are required for this slice.

The packet unit checks owned Unicode/escaped paths and source snapshots, exact
expected-type admission, absent/equal/unknown facts, wrong namespace/warning/
argv, stale evidence/counts, malformed optional lower notes and exact/short
writer capacities. Native alias exclusions use real public compiler header
facts; source-only graphs intentionally omit unavailable native providers.
