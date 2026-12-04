<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Source-backed imported production spans

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). In int256's
`decimal-requires-c23` and `decimal-c23-capability` rows, compact array spelling
in imported production `decimal_256.wove` moved an unchanged offending token
from 1081..1087 to 1080..1086. PR #1977 repaired those two numeric expectations
on `a69b5ad55e6f749727d0104cc7c080821536b2f8`. This follow-up keeps the exact
diagnostic contract while removing dependence on unrelated preceding text.

Only the imported record's primary `location.start/end` become explicit byte
anchors. Reuse the existing `json_assertions.resolve` vocabulary against staged
input bytes, before launching the compiler. Each declared needle must be
nonempty and occur exactly once, including overlapping matches. Missing or
ambiguous anchors fail as fixture errors before compiler/native work. Other
packet fields remain exact. The
complete ordered comparison and exact diagnostic count are unchanged.

`10u256` occurs twice. Select the quotient/division context, rather than taking
an arbitrary occurrence: the start is the end of `(let quotient (remaining.div `
and the end is the end of `(let quotient (remaining.div 10u256`. Both use the
staged `decimal_256.wove`. No production byte offset or token width is frozen.
Keep the exact file, capability code 89, message and packet order. The first
record's fixture-local `decimal.wove` span stays literal at 4871..4942; no other
row, command, standard, native proof or preservation guard changes.

Expected JSON is decoded once before launch and passed to the existing complete
comparison. Legacy callers may still pass its JSON string. Only explicit
primary bounds invoke the existing resolver; messages, related locations and
all ordinary numbers retain their literal values. No source grammar or new
snapshot framework is added, and expected bounds never come from actual
compiler output.

The focused original/revised C11 stock case passes. An unrelated UTF-8 module
documentation edit adds 21 bytes before the token: the imported span becomes
1101..1107 while the fixture-local packet remains exact. Eight real negative
controls reject wrong start, end, file, code, message, record order, selection
of the second token, and the fixture-local span. Missing/ambiguous controls
reject before any compiler or native launch, including an overlapping-match
ambiguity that ordinary nonoverlapping byte counting would miss. Three existing
real static
source-error, argv-error and warning controls pass.

A read-only check on the final source preserves all 5,831 eligible static
diagnostic expectation values as complete JSON values; this is not execution
of those cases. Both newly anchored rows resolve to their complete reviewed #1977
packets, including order and all fields. The final C11 manifest row is exactly
the row used in the real focused qualification. All unrelated manifest lines
remain unchanged.

Reuse Extra's retained complete original `make -j2 test-native-int256` success
at reviewed `82463a8fa9cdfe6f5d88e9422b244d2339d92145`, before this harness
change. Do not repeat that whole target merely for attribution. New-harness
qualification is the focused case, real controls and complete expected-packet
equivalence above; the conditional C23 packet is not claimed as a new native
execution.

All focused checks use the genuine existing final producer
`a078dacf26eae889773730f4c67159b3d9bb7d46`, version
`wovec 0.0.261204.1850-a078dac`, SHA-256
`0be4921bffaa9c1605edd19c9cea3533f612e2e2a9dc92c396a43d1c713eb930`.
Its source tree equals `3e32f00a8e0e6350fa0d2219fb7004309e2cc15e`; the two
#1977 test-only changes leave compiler implementation and embedded providers
unchanged. No compiler is built or relabelled.

| Focused C11 case work | Literal bounds | Anchored bounds |
| --- | ---: | ---: |
| Compiler invocations / isolated projects | 1 / 1 | 1 / 1 |
| Installed compiler copies | 1 | 1 |
| Clang target observations | 1 | 1 |
| Native program executions | 0 | 0 |
| Wall seconds | 0.765 | 0.526 |
| Runner + waited-child CPU seconds | 0.106 | 0.098 |

Both sides use identical public flags, toolchain and observer with fresh
projects. These are single observations without a speedup claim. The change
protects exact source diagnostics across unrelated production text changes;
it does not weaken fixture-local authored spans or complete the wider int256
or repository audit.
