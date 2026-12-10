<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native test-child output capacity

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined
`tests/stage-2/test_execution.tsv` through the full stock
`test-stage-2-inventory` target on actual master
`0ea40a580242ce40185167b836ae1fbe719a6bf8`.

The short-output row fixes a historical 1272-byte budget. Change its capacity
token to the existing `short 16384` protocol. The 16384-byte value is the
original complete twin's bounded reference, not an expected emitted size.
The manifest already contains that same mode-test graph, entry, scratch
budget and supplied Wove files in its first successful native case.

The stock runner validates that complete opaque frame, then retains it under
its exact ordered graph/source-byte/asset/environment key. Before attempting
one byte below the measured extent, the short protocol requires an exact-fit
run to reproduce the entire original frame. These checks cover exact fit
without adding another case. All five existing records remain.

The failing run retains `error 16 0 0 645 1 1`, including the original source
coordinates and complete error framing. SourceProbe's existing guarded
destination and unwritten-tail checks run before success or failure publication;
the partial-publication boundary is preserved. No runner, Make or guard changes.
No foreign source or generated payload is parsed or inspected.

All four native contract blocks remain byte-identical: child selection and
trap status with ordinary-main isolation; escaped inventory labels/order and
child stdout; the empty inventory entry; and ordinary native main result 97.
Keep all 19 child executions, original streams, argv, flags, source identities
and output budgets. Public escaped labels remain exact serialization.
The separate `numbered_units/test_dispatch.jsonc` consumer remains unchanged.

Both full stock-target passes succeed with the same current final, SourceProbe,
ordinary runtime, toolchain, `-j1` and `-O1 -fno-inline-functions`.
Direct graph probes increase from five to six: one exact-fit check is added
and the measured short run replaces the historical short run. Graph native
builds remain four and executions remain 19, with identical native statuses.
The toolchain observer counts 23 total Clang calls in each complete stock
target, including the unchanged numbered consumer: no additional Clang call.
The Python process observer covers graph launches only; no numbered probe
count is inferred. Wall/CPU are 5.55/3.28 seconds before and 4.57/3.18 seconds
after, single observations with normal host caches and no speed claim.

Reuse genuine final source `4c8662ad6142fdf470d2a3942a39ace6a90358c8`,
literal `wovec 0.0.261210.1907-4c8662a`, SHA256
`ac844059f0a2a4a2541d0c36562f87cf19b11a4bdde28d2c5099c0553951ea33`.
Only the merged variadic capacity manifests differ between that producer
and this parent. The current SourceProbe's producing tree exactly equals
the parent, and compiler/runtime/provider/probe/fixture inputs are unchanged.
No setup or parent compiler build is needed for either pass.
