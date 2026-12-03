<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Expression-kind allocations

`kinds.wove` owns the ordinary, deferred and nonemitting identity codes stored
in `ScalarExpression.kind`. Import the authoritative names when constructing or
decoding those rows. Existing zero-argument kind helpers retain their APIs by
returning the same authoritative constants. Values remain stable.

Add a singleton as a named `u32` literal. A computed family declares matching
`NAME_base` and `NAME_limit` constants for its half-open reserved interval. New
singletons must avoid the entire interval, including unused decoder slots.
Touching family endpoints are intentional; endpoints are not additional tags.

| Computed family | Reserved values |
| --- | --- |
| f32 / f64 | 118–128 / 129–139 |
| f16 / f80 / f128 | 512–522 / 523–533 / 534–544 |
| Integer comparison | 1024–3071 |
| Integer arithmetic | 3072–3583 |
| Integer division | 3584–3711 |
| Integer word | 3712–4223 |
| Integer count | 4224–4479 |

Conversions 140–142 and integer checks 188–193 are singleton operations. The
registry also reserves post-analysis environment bytes (281), module-name
identity rows (733–735), and pending receiver/argument states (204/205).
Supported payload categories may share one established operation; they do not
allocate another tag.

Source-node heads, statement-only kinds, type and expectation codes, and
negative record-layout names use separate domains. For example, synthetic
source heads 122/126 overlap float operations, a field-read opcode and a type
expectation both use 52, and optional descriptor layout names use -6. Do not
include those unrelated fields in the expression-kind uniqueness check.

Run `make test-expression-kinds` independently, including before any compiler
has been built. It uses the existing seed Wove reader and literal admission to
check every declaration and reserved interval. Its deliberate fault controls
reproduce the old ordinary/deferred 609 collision and computed-range overlaps.
It is not a mandatory bootstrap hook or an installed-compiler validation pass.

`make test-expression-kind-operations` uses the final `TEST_COMPILER` to check
real constructors/decoders against stable representative encodings and retained
native recoverable-allocation, conditional/indirect-call and optional-place
controls. Their original source bytes, compiler flags and outcomes are preserved.
