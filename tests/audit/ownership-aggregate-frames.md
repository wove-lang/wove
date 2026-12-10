<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Owning aggregate emission frames

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `owned_record_arrays/cases.tsv`, `owned_record_arrays/traps.tsv` and
`owning_enums/cases.tsv` consumers on actual master
`5817e10f586eed9f7ef757c2c883ea897c6ac98f`.

Replace eight incidental emitted-C byte widths with the existing complete opaque
frame and the original authored file/start/end coordinates. Keep all 21 cases,
all 13 complete Source rejection blocks and related move locations, every native
flag/vector/stream and all fixture sources. No generated C or foreign fixture is
parsed or interpreted, and no runner, compiler or capacity contract changes.

The native consumers retain returned array identity and cleanup, owning slot
replacement/removal/growth, nested fixed layouts and loans, active enum payload
moves/early returns/discards, nested owner release, and optional snapshot unwrap.
Six cleanup programs keep their stock tracked runtime and native result 42.
Two ordinary-runtime trap programs keep all five exact occupancy/bounds vectors.
The two runtimes are selected by the original suite tags; neither is substituted.

Both complete stock passes succeed using genuine final source
`983dfcaffb169f364089b236285e187ead739b9a`, literal
`wovec 0.0.261210.1808-983dfca`, SHA256
`5be281278d410e9fffd336f3907418d55b7850e9813859700a3e89efe2899f1d`.
The producer/base differences are seven test manifests only; compiler, provider,
runtime, SourceProbe and fixture sources are unchanged. Reuse the fresh current
SourceProbe and ordinary runtime. Prepare/reuse the stock tracked runtime target
once before timing; no compiler or SourceProbe build is needed for this batch.

Each pass uses Apple Clang 21, `-O1 -fno-inline-functions`, one serial stock
driver, the same immutable products and transparent process observers. Both
retain 21 probe calls, 29 total Clang calls, eight native fixture builds and
11 executions. Wall/CPU are 5.89/3.91 seconds before and 4.59/3.81 seconds after.
These are one observed pair with uncontrolled sequential cache effects, not a
speed claim. No cases or native executions are removed to meet a count target.

This completes only this cohort. Format's scalar/static-data/identity work and
remaining ownership/layout, numbered-unit and stage-specific purpose audits
remain separate; repository-wide completion is not claimed.
