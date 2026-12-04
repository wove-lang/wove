<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Graph ownership evidence contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `diagnostics/evidence.tsv` consumer on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`, reusing the completed shared
[emission framing reader](graph-emission-framing.md).

Keep all six distinct rejecting contracts: entry-source move evidence, the
imported defining file, original UTF-8 generic-clone spans, named shared/exclusive
loans and unfilled allocation evidence. Every error, related span, typed context,
binding and evidence row stays exact. Keep both successful native proofs that a
temporary call loan ends before mutation and a named loan ends with its block.
Both still compile, link and execute with their original flags and exit 42.

Their generated C sizes 922 and 897 are incidental. Replace only those two
header records with `expect-emitted FILE START END`. Preserve all three authored
source-coordinate fields while validating the complete opaque byte extent.
Source files, modes, environments, native vectors, runtime and every rejecting
packet remain unchanged. No C syntax or compatibility is interpreted, and no
native proof is removed or added.

The full original-record and final-record groups pass through the same shared
reader. This is a separate eight-case group, not another measurement of the
unresolved-call group. No compiler or fixture is built: reuse the existing
source probe from genuine producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, retaining candidate attribution.
Both sides use Apple Clang 21.0.0, `-O1 -fno-inline-functions`, the same native
observer, ordinary runtime and fresh native directories. CPU includes the
runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Source-probe invocations | 8 | 8 |
| Native compiler/link invocations | 2 | 2 |
| Native executions / native directory setups | 2 / 2 | 2 / 2 |
| Wall seconds | 3.93 | 1.60 |
| User + system CPU seconds | 0.88 | 0.91 |

This removes width goldens without reducing launches or claiming a speedup.
The timings are one observed pair. These were the last two fixed success-width
headers found in the inspected 45-manifest diagnostic catalogue; wider graph
families remain queued.
