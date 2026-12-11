<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Indexing, division and receiver consumers

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined
`bracket_indexing/cases.tsv`, `integer_division/cases.tsv`,
`receiver_edits.tsv` and `receivers/cases.tsv` under `tests/stage-2/`
on actual master `eb424436fb845efd31b32742989de95ddf7c800e`.

Fourteen native-backed successes freeze emitted-C widths. Use the existing
complete opaque frames and retain authored file/start/end coordinates.
All 41 records remain. All 24 Source rejection blocks and all three other
receiver-edit contracts are byte-identical. No authored Wove source edit
serialization or exact diagnostic coordinate is weakened.

Keep every native program, flag, source identity, mode, capacity, argv, stream
and result. Indexed expressions retain field/operation composition, source
evaluation order, owned-row parity, occupancy and both levels of bounds.
Signed/unsigned division and remainder retain extrema at every supported
width, single operand evaluation, zero/overflow traps and the multiline
cross-file primary span. The exact arithmetic and bounds vectors remain.

Receiver and explicit-call programs retain their distinct authored forms
and shared evaluation/typing/mutation behavior. Keep lexical/canonical lookup,
ownership, specialization, unary forms, floating/encoding/writeback/worker
operations, chained type resolution, short-circuiting and inferred field
array results. The native consumers execute all fourteen complete programs.
No private C size or symbol spelling supplies their behavior oracle.

All four whole stock graph targets and the consumer control pass before and
after with the same qualified current final, SourceProbe, ordinary runtime,
toolchain, `-j1` and `-O1 -fno-inline-functions`. Both passes observe
41 probe calls, 55 total Clang calls, 14 native builds and 37 executions,
with identical per-manifest probe/native status sequences.
Wall/CPU are 8.40/5.41 seconds before and 8.04/5.84 seconds after, single
observations with normal host caches and no speed claim. Shared setup is
reused; no parent compiler or probe build is needed.

Genuine final source `573bb06dc418d5c8d61eeb98d22b2b9eaa5346d6`,
literal `wovec 0.0.261210.1930-573bb06`, SHA256
`561ac8cd7b8157e1e82ac1593f52a8713f0b6b53a700db6d25223d49ce2f576e`.
Only test manifests/audit metadata differ between producer and parent.
The current SourceProbe was built at `122c3cea`, whose complete source
tree equals this parent. Compiler, runtime, providers, probe and fixture
inputs are unchanged. No runner/Make or fixture-source changes, foreign
source/generated-payload inspection or broad test campaign.
