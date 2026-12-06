<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native handle-out emission frames

The seven registered cases in `tests/stage-2/native_handle_out/cases.tsv` retain
native ownership, ABI and diagnostic behavior. Replace only four incidental
emission counts (3,524; 768; 408; 1,488 bytes) with the existing complete,
nonempty frame assertion. Exact root/source spans, 8,192 resolution-row capacity,
65,536-byte generation budgets, native flags and every fixture byte remain.

| Case contract | Retained authority |
| --- | --- |
| Null failure, partially initialized failure, retry and transfer | Original Wove checks preserve statuses -7/8/0, transferred read 42, four opens, two drops and zero live owners. Native execution still returns 42. Frame span remains `0:0..1885`. |
| Already-live output owner rejects before the next argument | Original executable and exact complete diagnostic remain status 1, empty stdout, `file 0 bytes [479,491): runtime error: C handle is already initialized` plus one newline. Frame span remains `0:0..517`. |
| Declared pointer-out conversion to void storage | Preserve the distinct compile-only native ABI acceptance check. It still invokes Clang and is not converted into a runtime success case. Frame span remains `0:0..599`. |
| Output loans with native string vectors and null | Original vector construction, output status and borrowed read remain native exit 42. Frame span remains `0:0..1031`. |
| Mutable native-owner formal required | Full packet `error 23 0 342 352 8 20` remains exact. |
| Writable owner binding required | Full packet `error 24 0 348 360 9 31` remains exact. |
| Later overlapping borrow excluded | Full packet `error 24 0 363 372 9 44` remains exact. |

The native header is retained and compiled opaquely; no C payload/header is
interpreted to replace these oracles. The sibling `sqlite.tsv` has no suite tag
or registered Make target and stays a separate inventory item, with no execution,
availability or registration claim in this cohort.

The old 7ee helper was rejected for this new base: master changed scalar constant
modules that are present SourceProbe inputs. Both actual passes use the same
retained current helper SHA-256
`3a84074c5b258154c9d1d35dbd6875ecf58c8ef8859b075894fd022dd746e2c5`
and runtime SHA-256
`b7cb6144ee341ff7b5d778a836bd901aaeb58249e14df5da396fc63ecdff2dfc`.
Actual producing source remains `f161b86420985c74c8015847ed05ca75806c543e`,
via genuine d31 (`wovec 0.0.261205.1653-f161b86`). The helper has no version claim.
An independent opaque archive/blob/mode comparison against base
`f309a02446d157fdac1d931d9b2846ecae195be7` differs only in the repaired inspection
fixture; all compiled helper/constant/runtime/Make inputs match. The captured
creation Make gate passes (36.07 seconds). Child argv is recipe-derived, not
separately traced; runtime uses its stock recipe with no explicit `-std`.
No compiler/helper build, history restoration or source-archive copy is needed.

Each stock pass performs seven outer graph probes, four native compilations and
three executions. Native observations inside SourceProbe are not separately
traced or claimed. All ten captured graph/native status and full-stream pairs
match, including the three error packets and exact runtime trap; four compiler
statuses match. The stock compiler endpoint inherits its streams, so no captured
compiler-stream equality is claimed.

Forty-nine no-native-work negative controls reject malformed frames, wrong
coordinates for all four emitting cases, every field of the three diagnostic
packets, altered literal trap status/streams/span/message/framing, wrong native
results and a swallowed compile-only ABI failure. A retained-results positive
control and stock graph-consumer controls pass without additional probe, Clang
or native execution.

Single observed wall time is 1.641 → 1.293 seconds; waited child CPU is
0.719 → 0.676 seconds. No statistical speedup is claimed. Part of
[#1911](https://github.com/wove-lang/wove/issues/1911).


## Selected conflict repair qualification

The selected repair uses actual master
`4a3ee810a2b9e1d74097dca7bf245b5e64b3ebe1`. The only conflict was the audit
ledger: retain every landed section, then append exactly the original handle-out
section. Current Make and shared scopes remain byte-exact to that master. All
seven selected cases, four emission frames, source coordinates, capacities,
native flags, opaque fixture/header bytes, ownership vectors, three rejection
packets and the literal initialized-owner trap remain unchanged. The ABI case
stays compile-only. Preserve the separately landed SQLite manifest; this cohort
does not execute that sibling.

Reachable emitter/scalar inputs have changed, so the historical f161 SourceProbe
cannot be relabelled as current. Build the genuinely needed current helper with
its normal Make recipe and fixed flags. The new helper SHA-256 is
`a6bf10370daeb560e9f705599a572795324a804ec1363cc09cd2aa72360b724a`.
Its source context has actual-master production/helper inputs and only this PR's
three test/document differences. The explicitly identified creation tool was the
already-built Python-seed-produced Stage2 compiler from actual source
`a568cc6e4e2bf9cda1b08b74a6fa8d1bf00708a3`, SHA-256
`e1c3367669795dc6a546be0328fe217fe527cef59e2c7f6b29a4481c2cf22d27`,
reporting `wovec 0.0.261206.0631-a568cc6`. This records its actual identity, not a
claim that it is the current final compiler. No parent/history build is added.

Reuse normal runtime
`b7cb6144ee341ff7b5d778a836bd901aaeb58249e14df5da396fc63ecdff2dfc`;
its runtime sources, recipe and flags are unchanged. Authored native imports
select unchanged custom `./fixture.h` bridges. Real Clang compilation checks
the selected facts; unselected signal/time/file-lock APIs are not inferred from
Wove-file absence or asserted compatible. No foreign-source parsing is added.

The current stock pass completes seven probes, four native compilations and
three executions. All ten captured graph/native status/full-stream pairs and
four compile statuses match the reviewed result. Existing consumer controls
pass again. Original 49 rejecting and one accepting no-process controls retain
their original scope, without a new execution claim. Compiler streams are
inherited, so their equality is not claimed. No before campaign or timing
comparison is added. Current evidence is sealed under `build/carry-2126-4a3e/`.
