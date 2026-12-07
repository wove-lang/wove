<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Retained runtime allocation count types

Issue [#1838](https://github.com/wove-lang/wove/issues/1838) adds reason50,
`array.allocation_count_type_mismatch`, only at an existing Source24 mismatch
on the exact count retained by a checked alloc/try-alloc row. The original
primary and precheck u32 seed must agree with the captured closed builtin
mismatch. Shape, element resolution/layout/ownership and result compatibility
succeed before the allocator publishes this count link. No accepted syntax,
type, ownership, lowering or lifetime rule changes.

The shared two-type facts use index zero and no parameter identity. Neither
presentation invents an ordinal, declaration, native/nominal type, cast or
repair. The checked parent's first link identifies the count without a
resolver, recursive walk or successful-path work. Fixed repeat extents and
initializers, fixed-list values, range bounds, growth lengths and standalone
Type.alloc retain their distinct roles even when they also require u32.

Forty-five programs retain independent JSON/human observations: fifteen
exact-span/code improvements, twenty-seven byte-exact rejecting controls
and three accepted controls. Cover both allocators, local/formal reads,
specialized/imported bodies, return and owning-field contexts, optional
elements, metadata, physical UTF-8/CRLF, integer/bool/float actual types,
result-before-count and type-before-magnitude order. An active call-argument
loan with valid u32 count retains its loan error; a wrong i32 count retains
its earlier type priority. An earlier unsupported named scalar loan is a
separate exact control, not an allocation-count failure. Native aliases,
nominals and operator/call results without retained proof remain generic.

Both authored manifests have standard suite tags. The native manifest has
103 rows:90 paired views, nine production check/cc/bin publication controls,
one default JSON view and three admitted native programs returning42. The
graph manifest has42 independently captured rejecting pairs. The shared
packet unit checks17 contexts, copied snapshots, unavailable excerpts,
malformed/equal/unknown facts and rejected identities, wrong codes, warnings,
argv, stale provenance, exact/short writer capacities and short stacks.
Strict warnings and ASan/UBSan are required validation. Both shared unit and
diagnostics prerequisites include this packet.

A source-only audit of122 allocation-containing generic CLI records and202
corresponding graph errors uses the existing Wove tree transport and fixture
schema. Only record-options/heap-element needs a JSON adoption, preserving
Source24 and bytes287..291. Four preexisting count graph failures keep their
original exact output, since their protocol does not request context rows.
Two old case descriptions are corrected from i32 to their existing u32
requirement; executable records are unchanged. Other receiver, ownership,
result, malformed and retired-syntax failures keep their contracts.

The range control adopts the separately landed reason 49 on current master;
its endpoint remains a range bound and never becomes an allocation count.

## Selected call results

Issue [#2295](https://github.com/wove-lang/wove/issues/2295) retains reason 50
for an ordinary direct or checked callable result at the exact count of an
already checked alloc/try-alloc operation. The existing projector requires
its original call span, closed u32 mismatch and retained count link after
shape, element/layout, ownership and result compatibility checks. Both
existing deferred failure exits publish the same proof without completing
or resolving the parent again.

The selected-call fixtures cover canonical/array-type spellings, stored and
inline targets, floating results, argument/arity order, native/nominal and
unrelated element/result/store exclusions, plus physical UTF-8/CRLF spans.
The accepted combined program checks all eight allocation/reservation
spellings with u32 calls. Matching-result argument/arity failures remain
unchanged. Existing literal-count controls are reused. The old call-result
JSON/human pair and graph deliberately adopt reason 50 at bytes 275..287;
other retained expectations stay exact. Native-result exclusions use the
public compiler's real header context rather than an unavailable graph
provider. No type admission, ownership, syntax or diagnostic reason changes.
