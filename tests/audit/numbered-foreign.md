<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numbered foreign-unit contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `numbered_units/foreign/cases.jsonc` consumer on
`8d3e53b008f23ef206893d81ba38148d8bccf2f0`.

The fixture froze four generated filenames and exact initial C include text.
Those are unrelated to the native boundary being tested. Identify the unique
original-context object through its actual native wrapper definitions, and
classify all remaining emitted objects as bodies. Keep the authored wrapper
count, full imported-wrapper coverage and shared cross-object use count.
Keep exact native callee/assembly-alias ownership and absence from body objects.
All facts come from native `nm` records, without parsing C or reconstructing
foreign compatibility. Validate local `.c`/`.h` names before staging the opaque
parts, then compile every emitted source through the existing staged runner.

Retain serial/split executions, stateful calls, bundled scalar ABI, wide native
formal conversion, legacy-prototype warning, macro behavior, real Clang arity
failure in the selected original-context object and absence of a linked image
on that failure. The unsupported variadic dependency still reports its original
Wove declaration span and publishes no units. Every source, native flag,
expected result, diagnostic and meaningful symbol/use count is unchanged.

Both full original and final groups pass. A focused control renames the C parts
and reverses their order without changing any payload byte. All native
executions, callee ownership, warning, failed-object association, no-image check
and retained Wove-context rejection still pass. This control is separate from
the cost pair.

Reuse the genuine final compiler and source probe from actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`; build the existing staged-build
fixture once using its ordinary installed-final build command. No compiler is
rebuilt or relabelled as a merged-master build. Both measurements use Apple
Clang 21.0.0, the same native observer, original per-variant flags, four-worker
staged calls and fresh private directories. Fixture setup is outside the paired
costs; CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Source-probe / staged-runner calls | 5 / 11 | 5 / 11 |
| Clang invocations | 58 | 58 |
| Target observations | 5 | 5 |
| Object compiles / links | 43 / 10 | 43 / 10 |
| nm calls / native executions | 6 / 10 | 6 / 10 |
| Group directory setups | 2 | 2 |
| Wall seconds | 14.47 | 11.64 |
| User + system CPU seconds | 9.59 | 9.59 |

This removes incidental source/filename oracles without reducing launches or
claiming a speedup. The timings are one observed pair.
