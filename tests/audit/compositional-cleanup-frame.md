<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compositional-view tracked cleanup frame

The single tracked case in `tests/stage-2/compositional_types/tracked.tsv`
checks compositional views retaining the original owner's cleanup. Replace only
its incidental 2,625-byte emission count with the existing complete, nonempty
frame assertion. Preserve exact fixture coordinates `0:0..1022`, the 8,192
resolution-row capacity, 65,536-byte output budget and native exit 42.

`views.wove` is unchanged: an owning byte array moves into Header; mutable
Header/scalar/fixed-array views pass through fill; shared Header/fixed-array
views pass through read. The exact fixed extent, nested loan metadata, count,
scalar result and element check remain. The opaque `views.probe.c` cleanup
verifier and `-Dmain=wove_test_main` macro remain byte-for-byte unchanged, as do
all conservatively inventoried shared support C/header inputs. No C payload or
fixture is interpreted to construct an oracle.

Keep the normal tracked group instrumentation. Both passes use the same existing
SourceProbe SHA-256
`7ee06cbb00acd07c2a6688675456291b0da88cc066593ad0ad68775af86e6266`
and existing stock tracked-runtime object SHA-256
`eed1e120192b3131d4df2a59e51c946c2071e5266731dd1e2ffe26eeee76499a`.
The tracked object was retained in a current active delivery before this request;
a matching historical hash is not restored history. Actual source context remains
`2cc2fd236628a2b9d411ee8aa91fd5708bcb12d2`. SourceProbe was built by genuine e82;
the runtime uses its ordinary Clang recipe, with `-O1 -fno-inline-functions`,
`-Dmalloc=tracked_malloc -Dcalloc=tracked_calloc -Dfree=tracked_free`, and no
explicit `-std`. Child creation argv is recipe-derived, not separately traced.
The captured original aggregate gate's unrelated inspection-ordinal failure
remains exit 2, alongside later successful twenty-group/eight-graph reuse.

The parent opaque archive/blob/mode proof matches compiled inputs at base 48ce1b3;
its sole change to this batch's repaired base
`20b5bce2b2872a0288e9c048d5c450d2a7e2a4a4` is an unrelated inspection fixture.
Current Python consumers are used. No compiler/helper/runtime build, ordinary
runtime substitution, source-archive copy or historical-product restoration is
needed. The shared SourceProbe and one verified current tracked-object copy stay
held until their active deliveries close.

Each stock pass performs one emission, compilation and execution. Both captured
graph/native status and full-stream pairs match; compiler statuses also match.
The stock compiler endpoint inherits its streams, so no captured compiler-stream
equality is claimed. Native stdout/stderr are empty; the existing unspecified
stderr oracle is unchanged. Thirteen no-process negative frame/result controls,
a retained-frame positive control and stock graph-consumer controls pass.

Observed wall time increases 0.387 → 0.588 seconds; waited child CPU is
0.164 → 0.152 seconds. These single local observations claim no speedup. Runtime
flags, launch counts and all ownership/tracking contracts are retained. Part of
[#1911](https://github.com/wove-lang/wove/issues/1911).


## Selected conflict repair qualification

The selected repair uses actual master
`e8aa65a9e0d4b1b6cd9d2e62a1ed4a45a650411c`. Retain the complete master audit
ledger followed by exactly the original compositional section. The manifest,
Wove owner/fixed-view assertions, opaque native verifier, main-renaming flag,
`0:0..1022` source coordinates and 8192/65536 budgets remain byte-identical to
the reviewed original.

Use the qualified SourceProbe from actual producing source
`f161b86420985c74c8015847ed05ca75806c543e`, SHA-256
`3a84074c5b258154c9d1d35dbd6875ecf58c8ef8859b075894fd022dd746e2c5`,
for the newer scalar-constant implementation. Preserve the existing genuine
tracked runtime `eed1e120192b3131d4df2a59e51c946c2071e5266731dd1e2ffe26eeee76499a`
from actual source context `2cc2fd236628a2b9d411ee8aa91fd5708bcb12d2`.
The normal runtime is not substituted. Original creation records and their
limitations remain retained, including the runtime recipe's lack of explicit
`-std`; no helper/runtime/compiler build or history restoration is performed.

The retained full source correspondence and current graph proof exclude the
all eight changed existing nonprovider Wove paths from helper implementation inputs. The one
explicit unchanged Wove fixture has no C-header use/bridge or selected signal
native fact, so the new signal-mask and file-time APIs are outside this consumer. No native
provider exclusion is inferred from Wove-file query absence, and no global
current compiler/provider or helper-version relabel is made.

The current stock pass completes one graph emission, one native compilation and
one native execution using the tracked object. Its ownership/cleanup assertions
pass with native status/full streams equal to the retained reviewed result.
Existing consumer controls pass again; original thirteen rejecting and one
accepting no-process controls retain their original scope, without a new
execution claim. Compiler streams are inherited, so only compile status is
compared. No before campaign, C payload interpretation or timing comparison is
added. Current evidence is sealed under `build/carry-2124-e8aa/`.
