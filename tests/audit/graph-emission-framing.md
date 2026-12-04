<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Graph emission framing contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Completes the
unresolved-call consumer's remaining accepted-output pass after the overlap
cleanup recorded in [graph-binding-diagnostics.md](graph-binding-diagnostics.md).

Seven success controls freeze generated C byte widths. Their intended contract
is accepted lowering with exact authored source coordinates: known functions,
local callables, self-initializer function resolution, builtins, generic
operations, nested callable shadowing and selected aliases. Keep all seven and
their original inputs, flags, modes, environments and file/start/end values.
All rejecting packets remain byte-identical.

The existing graph consumer gains an `expect-emitted` record containing those
three source-coordinate fields. Its shared emission reader validates the full
existing `ok BYTE_COUNT FILE START END` frame and requires BYTE_COUNT to equal
the complete UTF-8 payload extent. The configured emission record also requires
a nonempty payload, preserving the old requirement for an emitted payload.
It compares all three authored coordinates
exactly. The native compilation path reuses that same byte-frame reader.
The conditional `expect-emitted-on PLATFORM FILE START END` form preserves
authored host guards; other reader outputs and runtime consumer functions stay
unchanged. No C syntax, declaration or compatibility is interpreted, and no new framework,
compiler checker or product feature is added.

The complete 26-case group passes. One existing arithmetic order case verifies
that the shared reader still feeds real native compilation/linking and its
expected exit-42 execution. Four mutations of its real opaque packet reject a
wrong reported width, truncated payload, extra payload and missing origin field.
A self-consistent changed payload width is accepted with unchanged coordinates.
A separate packet-consumer control rejects a consistently empty frame under
`expect-emitted`, while the generic reader retains valid empty-frame support.
These focused controls are retained evidence, not additional permanent cases or
part of the measured group costs.

Reuse the immediately preceding old-framing group's genuine observed run as
the before cost; its exact manifest hash matches the original records at
`ea74ba38c7b3992f30443640dc0c04e04a5a2b5a`. No historical group is rerun solely
for accounting. The final group uses the same existing source probe from actual
producer `6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, native observer, flags,
environment and source inputs. This retains candidate-source attribution; no
compiler or fixture is built. CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Source-probe invocations | 26 | 26 |
| Object / link / native execution / host setups | 0 | 0 |
| Wall seconds | 2.38 | 4.11 |
| User + system CPU seconds | 2.15 | 2.34 |

The final native log contains 26 Clang target observations; the manifest's
command argv and probe invocation count are unchanged. This pass removes
incidental width goldens and strengthens complete-frame validation. It does not
reduce launches or claim a speedup. An earlier passing candidate was retained
separately before the explicit nonempty guard; final affected groups were
qualified again on the frozen final consumer. These costs describe the step after the
overlap pass and must not be added as another independent group to its totals.
