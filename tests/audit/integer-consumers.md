<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Integer graph consumer contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete integer bits, recoverable checks, comparisons and conversions graph
manifests on `1e6f3e4619352babdeab7d9339dc7f7c9519e610`.

Replace 29 fixed generated-width records across 28 accepted cases with the
existing complete-frame contract. Keep exact authored file/start/end values,
actual nonempty emission and complete UTF-8 byte extents. The 16-bit native
signature case has separate Darwin/Linux records; `expect-emitted-on` retains
both original host guards and their exact coordinates while deriving each
active payload width. All other record parsing and runtime consumer functions
remain unchanged. No C syntax or compatibility is reconstructed.

The narrow bit-count test-mode case also froze an include line. Keep that
existing case and replace the spelling oracle with the stock `native-compile`
path using `-fsyntax-only -Qunused-arguments -I stage-2/test`. Real Clang checks
that the emitted test-mode unit has its required runtime declarations, without
an added execution. A private empty shadow runtime header makes the same unit
fail real Clang checking, confirming that the declaration dependency is observed.
No generated payload is parsed or edited for this control.

Keep all 61 cases, 27 original executable proofs and 82 execution vectors:
bit operations/counts/shifts/rotations and invalid counts, narrow/full-width
boundaries, single evaluation and ordering, signed-mask/record-prefix modes,
recoverable destination preservation, loan conflicts, typed fits, comparisons
and native aliases, endian/inside-view decoding, range traps and receiver spans,
16/64-bit C signatures, decimal output and literal limits. Every native flag,
source, mode, execution result, runtime trap span and rejecting packet remains.
No tests are deleted or added.

All original and revised groups pass. The first three revised groups have
identical complete parsed contracts and byte-identical runtime consumer
functions across the small conditional-record carry. The conversion group is
rechecked after preserving both host guards. Darwin native execution is
observed; both authored host projections are checked through the manifest
reader. This does not claim Linux execution.

Reuse the genuine source probe from actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, retaining candidate attribution.
No compiler or fixture is built. Both sides use Apple Clang 21.0.0,
`-O1 -fno-inline-functions`, original per-case flags, the stock consumer's
default ordinary C runtime source, the same native observer and fresh native
directories. CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Source-probe invocations | 61 | 61 |
| Real Clang target observations | 60 | 60 |
| Native compiler/link invocations | 27 | 27 |
| Positive native syntax checks | 0 | 1 |
| Total Clang invocations | 87 | 88 |
| Native execution vectors | 82 | 82 |
| Native directory setups | 27 | 28 |
| Wall seconds | 27.01 | 31.65 |
| User + system CPU seconds | 16.93 | 17.47 |

These totals sum one original/final observation per group and claim no speedup.
The added syntax check preserves the useful declaration contract of one
existing case while removing an include-spelling oracle. An initial migration
accounting assertion missed the platform-specific records after applying base
records. That passing candidate is retained separately; the final migration
preserves both guards and the conversion group's final observation replaces
its earlier candidate in the totals. No historical measurements or compiler
builds are repeated for attribution.
