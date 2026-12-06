<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Standalone SQLite handle-out frame

The existing standalone `tests/stage-2/native_handle_out/sqlite.tsv` is a manual
fixture: it has no suite tag or registered Make target. This batch does not add
registration or claim CI executes SQLite. It validates the existing host fixture
and repairs only its stale generated-byte oracle.

The original stock run fails before native work: expected `ok 9456 0 0 3097`,
actual `ok 8010 0 0 3097`. The helper succeeds with a complete nonempty frame;
there is no Wove/Clang diagnostic to discard. Preserve that failed gate and its
raw observations. Validate the retained frame with the existing reader, then
invoke the original stock native endpoint once with unchanged `-lsqlite3` flags
and native vector. That baseline native control compiles and returns 42.

Replace only the stale width with existing `expect-emitted 0 0 3097`. The full
after manifest passes. Exact source coordinates, 8,192 resolution rows,
65,536-byte generation budget, linked library, fixture bytes and exit 42 remain.
The original Wove checks still cover failed open with returned database ownership,
in-memory open, failed prepare leaving an empty statement, successful prepare,
step/column values, explicit statement finalization, and empty/successful statement
ownership returned from the helper. The program uses an in-memory database and
an existing-directory failure path, with no persistent database path.

Both observations use the same retained SourceProbe
`3a84074c5b258154c9d1d35dbd6875ecf58c8ef8859b075894fd022dd746e2c5`
and runtime
`b7cb6144ee341ff7b5d778a836bd901aaeb58249e14df5da396fc63ecdff2dfc`.
Actual producing source remains `f161b86420985c74c8015847ed05ca75806c543e`
via d31. The parent complete opaque source/blob/mode proof matches f309 except
one repaired inspection fixture. Changes to this batch's e70ad8f base are only
`driver/check_graph.wove` and `driver/disk_files.wove`; complete current SourceProbe
root queries prove both absent. This is scoped helper-input equivalence, not a
claim that the old creator compiler is a current installed compiler. No helper
version, new compiler/helper build, product copy, source-archive extraction or
foreign-source interpretation is needed.

The initial failed gate uses one probe and no native work. Its retained-frame
native control adds one compilation/execution without another probe. The after
pass uses one probe/compilation/execution. Both captured graph/native status and
full-stream pairs match, as does compiler status. Compiler streams are inherited,
not captured; SourceProbe internal native observations are not separately traced.
The original native stderr oracle is unspecified and unchanged; captured streams
are empty. Thirteen no-native-work negative frame/result controls, a retained-frame
positive control and stock graph-consumer controls pass.

No full before timing was captured because the original runner stopped. The
after pass measures 0.218 seconds wall and 0.152 seconds waited child CPU; the
native-only baseline control is recorded separately and is not compared as an
equivalent phase. No speedup is claimed. Part of
[#1911](https://github.com/wove-lang/wove/issues/1911).


## Selected conflict repair qualification

The selected repair uses actual master
`a7b496e9d102e363b435a3639dac77a173c714c0`. Retain the complete master ledger,
including diagnostic, collision and compositional sections, plus exactly the
original SQLite section. All focused input bytes match the reviewed original:
the frame `0:0..3097`, capacities, `-lsqlite3`, native vector and failed-open,
in-memory database, statement and returned-owner checks stay exact.

Reuse qualified actual `f161b86420985c74c8015847ed05ca75806c543e` SourceProbe
`3a84074c5b258154c9d1d35dbd6875ecf58c8ef8859b075894fd022dd746e2c5`
and normal runtime
`b7cb6144ee341ff7b5d778a836bd901aaeb58249e14df5da396fc63ecdff2dfc`.
Current graph/source proof excludes helper implementation changes. The unchanged
explicit SQLite bridge and selectors require the same native facts; real Clang
compilation, library linking and execution validate them. New signal/file-time/file-lock and signal-text/message
provider APIs are not selected. No global current compiler/provider relabel,
helper/compiler build or C payload parsing is added.

The current stock pass completes one graph probe, one native compilation and
one native execution. Both graph/native status/full streams and compile status
match the retained revised result; inherited compiler-stream equality is not
claimed. Existing consumer controls pass again; original 13 rejecting and one
accepting no-process controls retain their original scope, without a new
execution claim. The original stale-width failure and separate native-only
control remain historical evidence, not a successful before manifest or a new
before campaign. Registration remains manual/unmodified; no broad CI execution
claim is added. Current evidence is sealed under `build/carry-2129-a7b4/`.
