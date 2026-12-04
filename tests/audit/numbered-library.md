<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numbered library contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `numbered_units/library.jsonc` consumer on
`e6120613580a6440307314f7f235dade3567cc9c`.

The fixture's public ABI is intentional: five exact exported names, the serial
public header, exact dynamic allowlists, and two independent C consumer sources
must work with both serial and numbered libraries. Retain all of these checks,
all three rejecting graphs, native flags, deterministic replay, exact single-unit
compatibility and dynamically derived exact/short capacity checks.

Remove the unrelated fixed numbered filenames and designated export unit.
Instead, each public name has exactly one native definition across the actual
objects. Keep each of the three authored private declaration selectors, already
resolved through the existing checked Wove name-fact transport. Each must have
one native definition and an actual undefined reference in another object.
This preserves the function, imported function and shared data ABI proofs while
allowing unit identities and assignment order to change. Native object facts
come from `nm`; no C syntax or compatibility is inferred.

Stage the complete validated packet before compiling any C source. The old
interleaved write/compile loop accidentally required headers to precede their
consumers in the packet. Retain local `.c`/`.h` filename validation and compile
every emitted C part once. The existing serial linker allowlist and both real
external executions remain unchanged.

The complete original and final groups pass. A focused control relabels only
C filenames, reverses packet order, and preserves every opaque payload byte.
Both native library consumers and all rejections still pass. Its first run
exposed the old incremental header staging assumption; the final consumer fixes
that issue. Keep that failed control and the passing first candidate separately
from the final paired measurements.

Reuse the genuine final compiler and source probe from actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`. Build the existing supplied-name
fixture once with its stock final-compiler settings and reuse it on both sides.
No compiler is rebuilt or relabelled as a merged-master build. The same Apple
Clang 21.0.0, `-O1 -fno-inline-functions`, native observer, original library
flags and fresh isolated directories are used for each run. Setup of the name
fixture is outside the paired costs; CPU includes the runner and waited children.

| Work | Before | After |
| --- | ---: | ---: |
| Final compiler / source-probe / name-fact calls | 1 / 12 / 1 | 1 / 12 / 1 |
| Clang invocations | 21 | 21 |
| Target / syntax observations | 2 / 1 | 2 / 1 |
| Object compiles / links | 14 / 4 | 14 / 4 |
| nm calls / external executions | 5 / 2 | 5 / 2 |
| Library / asset directory setups | 1 / 12 | 1 / 12 |
| Wall seconds | 6.95 | 6.34 |
| User + system CPU seconds | 3.78 | 3.83 |

This removes incidental oracles without reducing launches or claiming a speedup.
The timings are one observed pair; the separate filename/order control is not
included in those costs.
