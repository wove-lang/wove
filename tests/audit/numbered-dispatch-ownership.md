<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numbered test-dispatch source identities and ABI

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
three complete `numbered_units/test_dispatch.jsonc` cases on actual master
`22695818fcfec6cce2a7c6f40342f33d05459371`.

## Retained behavior

Keep all three graphs, six requested layouts and 27 native execution vectors.
The mixed graph preserves exact public discovery/list order, each selected
child result and the original source trap span, invalid-selection status and
ordinary-main isolation. Empty inventories retain their index/list behavior,
both without bodies and with ordinary helper bodies. Every original source
byte, mode, scratch/output budget, execution argument, complete stream,
rejection record, native flag and runtime choice is unchanged.

Retain exact deterministic replay of complete framed packets, the one-unit
payload's byte equality with serial output, the empty-body serial clamp,
actual split-object ABI checks, measured exact fit and the original one-byte
short Source16 packet. SourceProbe's existing canary/publication checks stay
on their normal path.

## Replace incidental physical expectations

The old manifest froze C-part names/order, a designated entry unit and per-unit
encoded function/import sets. Resolve its seven authored function identities
through the existing supplied-graph checked-name fixture. Each has one native
definition across the actual emitted objects. Preserve each requested
layout's original imported-callee identity set, requiring an actual undefined
reference and one definition owner. The public native `main` has exactly one
owner. No owner filename, encoded module key or arbitrary body count is fixed.

The old import maps could repeat the same callee for several physical parts.
Retain that callee's identity and real cross-object use; the individual
consumer-part assignments are grouping details. All original native definition
and import-target sets are independently mapped to the new source selectors.

Extract the established checked-name reader and unique-selector projection
from the numbered-library consumer into a shared helper. The library still
uses those same operations. A graph's absent target remains absent, matching
the source probe's selected context. Ambiguous source keys reject rather than
selecting an arbitrary provider. These three graphs contain no binary assets;
the new route rejects unsupported asset use instead of dropping it.

Compile every framed C part after staging the complete packet. Validate local
`.c` or `.h` names; the native compiler and `nm` supply the real object facts.
Local function visibility is allowed while preserving unique definitions and
the required external references. The 25 general and seven worker consumers
retain their original explicit contracts through the existing runner.
No C/header syntax or foreign compatibility is inspected or reconstructed,
and no compiler checker, framework, language or product feature is added.

The stock inventory target supplies the existing name-fact fixture through the
runner's optional `--names` argument. Other callers keep their original argv.

## Validation and costs

Both full stock `test-stage-2-inventory` and `test-native-library-units` targets
pass before and after. The existing library's public ABI, independent native
consumers and three rejecting graphs remain unchanged. The five graph-based
child-inventory cases and their native vectors are unchanged as well.

A focused control renames only complete C parts and reverses the complete
packet order without changing any opaque payload byte. All three original
dispatch cases, 12 complete packet replays and all 27 native vectors pass,
including serial equality, exact/short checks and the original trap/error
packets. A separate control runs the unchanged original manifest through the
current runner's legacy route: all three cases and 27 executions pass.
Both controls are outside the comparable pair.

Use the same qualified final, source probe, name-fact fixture, ordinary
runtime, Apple Clang, `-j1`, default `-O1 -fno-inline-functions`, native flags
and fresh isolated fixture directories in both phases. Every retained ordered
native status sequence is identical.

| Direct observation | Before | After |
| --- | ---: | ---: |
| Compiler invocations | 1 | 1 |
| Source-probe invocations | 34 | 34 |
| Checked-name fixture invocations | 1 | 4 |
| Direct native Clang invocations | 33 | 33 |
| Whole-target Clang invocations | 44 | 44 |
| Native object `nm` invocations | 17 | 17 |
| Native executions | 48 | 48 |
| Wall seconds | 8.83 | 9.51 |
| User plus system CPU seconds | 5.74 | 5.94 |

Three extra name-fact calls associate the dispatch graphs with their actual
native declarations. There are no extra native compiler or execution calls.
Timings are one sequential observation with normal host caches and no speed
claim; setup is outside the pair. The existing name-fact fixture is built once
beforehand. The Makefile change triggers the normal stock probe/name-fixture
prerequisite recipes before the after run; both images remain byte-identical.
No setup build occurs inside either measured phase.

Reuse genuine producer `854b91b58d5c14748375ff56aeeb1a2c8c020118`, actual
`wovec 0.0.261211.0205-854b91b`, SHA256
`cad1bea65f076467a74bb18527cd34c3de74a42fe8d9021fe487b382ee5c84c8`.
Its original version asset, recipe, complete source inventories and clean
carry correspondences are frozen. Only reviewed test/audit paths intervene;
implementation, runtime and embedded providers match this parent. Reuse
the qualified probe and runtime, with the ordinary name-fixture setup above.
There is no compiler/parent build, version restamp or new three-image claim.

Evidence is under `build/numbered-dispatch-ownership/delivery-d25336d50/`.
The larger numbered ownership/data/worker cohorts, remaining CLI expectations
and four purpose-sensitive graph rows remain separately audited. This is not
an all-tests completion claim.
