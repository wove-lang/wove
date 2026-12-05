<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Callback adapter consumer contracts

Part of [#1911](https://github.com/wove-lang/wove/issues/1911) and
[#1727](https://github.com/wove-lang/wove/issues/1727). Examined the complete
`tests/stage-2/callback_names/cases.tsv` consumer on
`239fc6237e89475745a7c5a99fc1a457676c437f`.

Two successful emissions pin incidental byte lengths; 26 more rows pin opaque
generated-C prefixes and private adapter spellings. Use the existing complete
emission frame, retaining authored file/start/end coordinates and checking every
opaque payload byte against its reported extent. The unchanged native consumer
then compiles the complete output against the fixture header. No generated-C
payload or foreign header is inspected, parsed or reconstructed.

Keep both source graphs and all six native vectors. The Wove fixtures exercise
repeated callback sites, two specializations of the left dispatcher and the
right dispatcher, imported aliases and distinct callback targets in deliberately
colliding source identities. Native results distinguish the implementations and
specializations; Clang checks their real callback ABI. Repacking identical source
bytes under another file order preserves those behaviors. Four missing-callback-path
runs retain exact runtime status, stderr and authored callback spans, including
the changed right-provider file ID after repacking.

The second case label now describes callback-target and diagnostic behavior,
rather than claiming a literal private-C spelling contract. All other case
fields, mode, capacities, identities, native flags, argv and exact streams remain.
In particular the authored output budget 8703 remains; the old reported payload
was 4980, so no exact-fit capacity contract is removed. No case or runtime vector
is removed, no language or public ABI is changed, and the runner is unchanged.

Both complete passes succeed. All eight probe/native status and full-stream
hash pairs match, all twelve within-run native publication snapshots are
unchanged, and all eight explicit fixture/support hashes remain exact. The native
header is included by Clang and hashed opaquely; Wove source and the actual
stock checks supply the behavior evidence.

Reuse protected ordinary SourceProbe SHA-256
`df60ce34901e070a2a09a1cc017c8d36df00e861593e070d7a3002bc0559fca0`,
actual source `3e9a210af40c8a9c66402202dfc2fec3c8b01b9c`, whose whole source tree
matches actual `bf474cae16c561a471e320cadd7fac6b9dbb0a2d`. Its existing genuine
builder remains `wovec 0.0.261205.1309-bc4ccfb`, actual source
`bc4ccfb74cc6d17d29e33f5d376e97e9ef7522ff`, SHA-256
`4ac2ed1049ce0550d884e142fc64defb84f9ee7a987bcdab1ddcb6e67afecfc1`.
Runtime SHA-256 remains
`8be782ffce77ccd12d826b7cefceeebf4b963ca117214da351a17977f342b494`.
The original actual Make echoes and separate helper/runtime flags remain recorded;
the helper has no version-interface claim. No product is rebuilt or relabelled.

This is scoped operation correspondence, not whole-product equivalence to the
publication base. The only production changes from bf474 to 239fc are module
layout dependency/scratch preparation. Both cases use ordinary `--emit-graph`:
the source probe selects unit limit zero, passes no unit boundaries and reaches
the unchanged scalar preparation and serial writer. The changed module batch is
called from driver generation. This audit makes no coverage claim for that new
optimization and does not repeat cleared native campaigns.

Both passes use the same Apple Clang 21, immutable products, native consumer
`-std=c11 -O1 -fno-inline-functions`, unchanged fixture include flags and serial
stock driver. Each graph gets its existing isolated native workspace and fresh
processes for every vector. Native execution is Darwin arm64 only. Wall/CPU are
one observation with normal host caches, including waited children and evidence
collection; no launch reduction or statistical speedup is claimed.

| Complete consumer | Cases | Native runs per pass | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: |
| `callback_names/cases.tsv` | 2 | 6 | 0.72 → 0.50 | 0.32 → 0.32 |

Each pass has two probes, two driver-observed native compiles, six native runs
and two native workspaces. Helper-internal toolchain children are outside those
counts. Other cohorts and the repository audit remain ongoing.
