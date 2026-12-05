<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Source compilation behavior and opaque emission

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete 162-case `tests/stage-2/source_compilations.tsv` consumer on
`b2f0ef05b0eeeeb222f14a8848a260d5d20125cf`.

Fifty-nine successful cases compare complete generated C hex and fixed written
counts before compiling and executing those same bytes. Remove those incidental
code-generation goldens. Each success instead requires a complete six-field
transport header, exact original source span/error/line/column, a nonempty payload
and a written count matching its actual byte extent. Clang still compiles every
payload and every original native result remains exact. Native source stays
opaque; no spelling, name, layout or compatibility is reconstructed.

Keep all 162 labels in order, raw source bytes, checked subranges, modes and
native expectations. All 103 rejection packets, related locations and exact
source coordinates remain. Other stream/token/tree/metadata/module/caller
consumers and the native compilation/execution body are byte-identical.
The original cases cover scalar limits, call binding and distinct functions,
control flow and single evaluation, byte/record views, exact traps, by-value
records, owning arrays and allocation/cleanup accounting. Stable private C
encoding is not a public contract; linkage and results still prove that the
functions remain distinct and resolve correctly.

Retain the dedicated zero-capacity rejection. Two one-byte-short controls now
use the actual successful opaque emission extent minus one. The helper-module
case reuses its preceding native-positive twin's measured extent. The standalone
case adds one successful sizing query with a fixture-owned 4096-byte guard.
That guard must succeed with a nonempty, consistently framed payload before the
short-buffer rejection runs. Both original exact error-16 packets remain,
including the unchanged-destination contract. No native build or execution is
added for sizing; ordinary case capacity inputs stay unchanged.

Both complete original and revised consumers pass. All 162 original probe
packet status/stdout/stderr hashes match the final corresponding invocations;
all 59 native result packets also match. Fourteen focused controls exercise the
actual existing consumer: twelve reject malformed extents/coordinates/status,
empty successes or bad sizing guards before native work. A real complete packet
and consistently changed opaque bytes reach its native compiler boundary. Those
controlled packets launch no native tool and make no compatibility claim;
the complete real suite supplies all native proofs. One real probe captures the
transport control packet outside the measured pairs.

Reuse the normal shared source probe SHA-256
`c6b863be113b99c7a4dc73f96bd95b94b128409bb0ee0eeb421700ff520a5329`,
actual helper source `7b1e1407705866c5f255107e8d8d291f89096139` with compiler,
provider and helper Wove sources equal to actual
`c0d121c89912e04a461f85f742f74d4961a13f81`. Its genuine producer is shared
`wovec 0.0.261204.2310-c0d121c`, SHA-256
`12b490570faca4b5e16bce5ef458b42cb31d1514e736f65e1ccdc0e819b8f986`.
The original ordinary/tracked runtime objects retain their actual 6ea producer;
their runtime C/header inputs and original flags are unchanged. No compiler,
probe or runtime setup is built. Keep the same Apple Clang, normal
`-O1 -fno-inline-functions` flags and fresh native workspace, with CPU including
waited children. Record 134 explicit fixture/support-header input hashes.

| Work | Before | After |
| --- | ---: | ---: |
| Original cases | 162 | 162 |
| Source-probe invocations | 162 | 163 |
| Native Clang calls | 68 | 68 |
| Links / tracked object compiles | 59 / 9 | 59 / 9 |
| Native executions | 59 | 59 |
| Native workspaces | 1 | 1 |
| Wall seconds | 35.24 | 27.10 |
| User + system CPU seconds | 14.51 | 13.73 |

These are one observed pair without a speedup claim. The change removes invalid
snapshot oracles and adds one guarded sizing query; it does not save native
launches. Qualification is Darwin arm64 only. Broader stream/source consumers
and the repository audit remain ongoing.
