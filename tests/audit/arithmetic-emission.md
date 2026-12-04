<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Arithmetic emission contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `integer_arithmetic/cases.tsv` group on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`, using the existing shared
[emission framing record](graph-emission-framing.md).

Six successful headers freeze generated C lengths. Replace only those headers
with `expect-emitted FILE START END`, retaining all three authored source
coordinates, requiring actual emitted bytes and validating the complete payload
extent. C source is opaque. No implementation spelling, declaration or
compatibility is reconstructed.

Keep all twelve cases and six native programs: wrapping/checked boundaries for
eight integer widths, left-to-right single evaluation, all 24 overflow heads,
imported defining-file/head-token reporting, unary step boundaries and operand
single evaluation without replacing the original value. All thirty native
execution vectors, exact overflow statuses/messages/byte spans, wrong operand,
width, result and arity packets remain. Sources, modes, flags and runtime are
unchanged. No proofs are removed or added.

Both complete original and final groups pass. Reuse the existing final-built
source probe from genuine producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, preserving candidate attribution.
No compiler or fixture is built. Both runs use Apple Clang 21.0.0,
`-O1 -fno-inline-functions`, the same native observer and fresh native directories.
CPU includes the runner and waited children.

The shared emission record also preserves the old positive headers' nonempty
payload guarantee. A consistently empty frame is accepted by the generic wire
reader and rejected by the configured emission record. Final unresolved-call,
ownership-evidence and arithmetic groups were qualified on the frozen consumer
with that guard. Earlier passing candidates are retained separately; their
costs are not substituted for the final observations.

| Work | Before | After |
| --- | ---: | ---: |
| Source-probe invocations | 12 | 12 |
| Real Clang target observations | 12 | 12 |
| Native compiler/link invocations | 6 | 6 |
| Native execution vectors | 30 | 30 |
| Native directory setups | 6 | 6 |
| Wall seconds | 6.96 | 5.49 |
| User + system CPU seconds | 3.84 | 3.64 |

This removes width goldens without reducing launches or claiming a speedup.
The timings are one observed pair.
