<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numbered emission capacity contracts and costs

Capacity pass for [#1911](https://github.com/wove-lang/wove/issues/1911) over
`numbered_units/cases.jsonc` and `numbered_units/test_dispatch.jsonc`, using
baseline `243e2636391ca8244b2a343f6701eb9a8b61f0ad`. This completes the capacity
pass only. Encoded private names and fixed unit assignments in these consumers,
worker cases, and the library/foreign consumers remain queued for separate
contract classification.

Seven exact-fit and one-byte-short checks froze generated C byte sizes. The
existing framed-output reader already validates each complete part and its
extent. Derive the capacity from those opaque bytes, use the existing second
emission at exactly that capacity, and retain byte-for-byte equality with the
first emission. Each short-buffer row uses the same successful packet's width
minus one. The existing probe still checks its output canaries; every authored
error code, span, context and complete rejection stream remains unchanged.
There is no C parsing or replacement compiler/emission logic.

The native-lvalue alias case repeated the same one-unit symbol, input, flag and
execution contract at capacities 1940, 1939 and 915. The first two capacities
are surplus room, rather than distinct observable behaviors. Retain one native
proof with generous first emission, dynamically exact second emission and a
one-byte-short rejection. All 28 cases, other native layouts, native warning
flags, ownership ledgers, exact symbol/import sets, test-discovery order, failure
spans and execution results remain. Single-unit equality with serial output and
deterministic emission are intentional contracts and stay exact.

Both full original groups and both full revised groups pass. Structural
comparison verifies every retained field except the explicitly replaced
capacity constants, and proves both removed native layouts identical to the
retained one after ignoring capacity. No additional permanent fixtures,
framework, product implementation or parallel checker is introduced.

Reuse the existing final-built source probe from actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, with its successful focused Make
receipt and original GNU/Darwin feature context. The source probe SHA256 is
`6a84d7a7a452cbaaa0eb79e0c81b1d56fe4b72dbae78f3418394606c949003ac`.
This remains candidate-source attribution, not a merged-master build. The
compiler was not rebuilt. The ordinary runtime object is reused; the stock
tracked runtime and separate test-runner archive are prepared once and reused
on both sides. Those setup operations are outside the paired group costs.

Measure with Apple Clang 21.0.0, `-O1 -fno-inline-functions`, the same native
observer and fresh temporary directories on both sides. Native subprocesses,
`nm` calls and existing asset/native directory setups are counted directly.
CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Source-probe invocations / asset setups | 127 | 123 |
| Clang invocations | 119 | 115 |
| Object compiles / nm calls | 75 | 73 |
| Links / native directory setups | 44 | 42 |
| Native executions | 65 | 63 |
| Wall seconds | 39.67 | 34.41 |
| User + system CPU seconds | 19.21 | 17.52 |

These are sums of one observed pair per group, without a statistical speedup
claim. The test-dispatch group retains all 16 probe calls, 18 Clang calls and
27 executions; the reductions come from the two proven duplicate native-lvalue
layouts. An initial test-dispatch attempt used the ordinary runtime and failed
to link before execution; it is retained as excluded setup evidence. An initial
probe build omitted stock feature flags and was not used; the correctly
attributed existing probe was reused instead. A missing required emitter option
also failed during setup before emission. Corrected complete runs supply the
reported costs.
