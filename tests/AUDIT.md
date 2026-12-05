<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Test contract and cost audit

Track focused cleanups for [#1911](https://github.com/wove-lang/wove/issues/1911).
The contribution rules and examples are in [AGENTS.md](../AGENTS.md#test-expectations).
The [Make targets](../Makefile) and [CI matrix](../.github/workflows/ci.yml)
define the scheduling inventory. A queued family has not been audited yet.

| Family | Status |
| --- | --- |
| Bootstrap and explicit seed comparisons | Queued |
| Language, source and supplied graphs | Partial: supplied-graph, source-compilation, numbered capacity, control-flow, array/aggregate, emission/source, native ownership, value construction/access, callback adapter and borrowed-result/optional-owner consumers below; other language/source and private-name/partition checks queued |
| Utilities, diagnostics, configuration, inspect, hashing and JSON | Queued |
| Installed native CLI manifests and standalone recipes | Partial: 45 diagnostic manifests in merged #1913, three enum manifests, formatter recipes, fixed-field bounds reuse, four complete build/runtime consumers and selected root vectors, dependency recovery and selected root state cases below; other consumers queued |
| Bundled headers, feature profiles and header partitions | Partial: selected termios and termios-settings normal/early contexts below; wider header/profile consumers queued |
| Native C interop, numeric facts, libraries and ABI consumers | Partial: numbered library/foreign units, source-backed int256 spans and selected record, string, extent, guard and floating consumers below; other interop queued |
| Runtime, ownership, processes, workers and staged publication | Partial: generation/fault/preparation/staged consumers and selected native state, borrow and process consumers below; wider runtime queued |
| Self-host, version and incremental builds | Queued |
| Shared harnesses, build/support tools, editor checks and CI setup | Partial: numbered, graph framing, source-span, header/runtime and staged-build consumers below; other tools and scheduling queued |

## Control-flow consumer batch

The five complete [control-flow consumers](audit/control-flow-consumers.md)
retain all 55 cases, 24 native executions and 37 exact rejection packets.
Eighteen incidental generated-C widths use the existing complete emission frame
with the same authored coordinates. Native loop/arm behavior, ownership, traps,
tracked cleanup and all alternate argv paths remain. No runner, source fixture,
capacity, flag, product or native setup changes, and no new checker is added.

Both original/revised passes preserve every actual probe/native status and stream
hash, all 48 within-run workspace snapshots and 62 explicit input hashes. Reuse
the existing compatible post-#2012 stock helper with its actual provenance and
receipt limitation; no product is rebuilt or relabelled. Each pass still has
55 probes, 73 Clang launches, 18 compile/links, 24 native runs and 18 workspaces.
Observed wall time is 18.22 → 12.21 seconds and CPU 8.46 → 8.09 seconds; no launch
reduction or statistical speedup is claimed. Native execution is Darwin arm64
only. This batch is separate from the approved generic-consumer delivery.

## Array and aggregate consumer batch

The nine complete [array/aggregate consumers](audit/array-consumers.md) retain
83 cases, 48 native executions and 47 exact rejection blocks. Thirty-six
incidental generated-C widths and four opaque C prefixes use the existing
complete emission frame with the same authored coordinates. Allocation/defaults,
copies, growth, fixed records, typed storage, ownership, traps and tracked cleanup
remain; the emission-specific module-array repeat consumer stays queued.

Both original/revised passes preserve all 131 actual probe/native status and
stream-hash pairs, 96 within-run workspace snapshots and 94 explicit input hashes.
Reuse the existing compatible post-#2012 stock helper with its actual provenance
and receipt limitation; no product is rebuilt or relabelled. Each pass still has
83 probes, 119 Clang launches, 36 compile/links, 48 native runs and 36 workspaces.
Observed wall time is 30.00 → 25.47 seconds and CPU 14.66 → 14.50 seconds. Slower
observations remain; no launch reduction or statistical speedup is claimed.
Native execution is Darwin arm64 only. Shared artifact setup is outside this batch.

## Emission and source-consumer batch

The five complete [emission/source consumers](audit/emission-source-consumers.md)
retain 43 cases, 18 native vectors and 26 complete rejection packets. Seventeen
incidental C widths and 22 opaque C prefixes use the existing complete frame
with the same authored coordinates. The billion-element module repeat remains
emission-only within its original 1,024-byte compactness budget. A checked
complete frame must fit its exact byte extent before that extent minus one is
used for the original short-buffer error. The embedded-source short-buffer
case uses the same authority with its original complete budget and assets.

All 61 primary probe/native status and stream-hash pairs, 36 within-run workspace
snapshots and 38 fixture hashes remain exact. Twenty-one no-process protocol
controls and an unchanged structured provider-packet case pass. The existing
actual253 helper and qualified b30 producer are reused; no product is rebuilt
or historical measurement relabelled. Source probes increase 43 → 45 and
observed Clang launches 51 → 53 for live exact-fit validation. Native work stays
16 compile/links and workspaces, with 18 executions. Observed wall time is
11.13 → 8.82 seconds and CPU 6.38 → 5.41 seconds; earlier slower observations
retain their original candidate attribution,
and no saving or statistical speedup is claimed. Native execution is Darwin
arm64 only. Reserved setup scopes and separate ready deliveries are unchanged.

## Native ownership consumer batch

The eight complete [native ownership consumers](audit/native-ownership-consumers.md)
retain all 57 materialized contracts, 31 byte-identical Wove rejection blocks,
four existing complete-frame rows and the exact canonical private-Pid source
packet. Twenty-one incidental C widths and 33 opaque output rows use the existing
complete emission frame. Native flags, traps, platform guards and the incompatible
record rejection at the Clang phase remain; view moves retain the tracked runtime.

Both full passes preserve all 80 actual probe/native status and stream-hash pairs,
46 within-run snapshots and 91 explicit input hashes. Reuse the already-built
actual0b stock helper and original ordinary/tracked runtimes with their genuine
provenance; no new build or historical campaign. Each pass still has 57 probes,
72 Clang launches, 22 compile/links, one Clang rejection, 23 native runs and
23 workspaces. Observed wall time is 14.04 → 10.55 seconds and CPU 8.35 → 8.14;
slower row CPU remains, with no launch reduction or statistical speedup claim.
Native execution is Darwin arm64; guarded Linux-only consumers remain source-only.

## Value construction and access consumer batch

The three complete [construction/reference/field consumers](audit/value-access-consumers.md)
retain 20 cases, seven native executions and 13 exact Wove rejection blocks.
Seven incidental successful emitted-byte lengths use the existing complete frame
with unchanged authored coordinates. Constructor ordering and moves, projected
scalar writes/loans and nested field/receiver behavior retain their native and
source diagnostic oracles; all capacities, flags, modes and fixture bytes remain.

Both original/revised passes preserve all 27 probe/native status/stream pairs,
14 within-run native publication snapshots and 25 fixture/support hashes. Reuse
the qualified current SourceProbe and ordinary runtime with their exact producer
and command receipts; no build or cleared campaign is repeated. Each pass has
20 probes, seven driver-observed native compiles, seven runs and seven workspaces;
helper-internal toolchain children are outside those counts. Observed wall time
is 3.11 → 1.93 seconds and CPU 1.38 → 1.36 seconds; host caches are not reset,
and no launch reduction or statistical speedup is claimed. Native execution is
Darwin arm64 only. The wider audit remains ongoing.

## Callback adapter consumer batch

The complete [callback adapter consumer](audit/callback-adapters.md) retains
both packed/reordered source graphs and all six native vectors. Two incidental
byte lengths and 26 opaque generated-C prefix rows use the existing complete
frame. Native target/specialization behavior, callback ABI, four exact runtime
trap packets and source-file remapping remain; no private C spelling is claimed
as a behavior oracle. The second label now names that actual contract.

Both original/revised passes preserve all eight probe/native status/stream
pairs, twelve within-run native publication snapshots and eight fixture/support
hashes. Reuse the qualified scoped ordinary helper/runtime with exact producer
attribution; no build or cleared campaign is repeated. Each pass has two probes,
two driver-observed native compiles, six runs and two workspaces; helper-internal
toolchain children are outside those counts. Observed wall time is 0.72 → 0.50 seconds and CPU 0.32 → 0.32 seconds. Normal host caches remain uncontrolled,
and no launch reduction or statistical speedup is claimed. Native execution is
Darwin arm64 only; the wider audit remains ongoing.

## Borrowed-result and optional-owner consumer batch

The four complete [borrowed/optional consumers](audit/borrowed-optional-consumers.md)
retain all 17 cases, five native runs, twelve exact negative packets and the
fixture-local absent-unwrap trap. Five incidental successful byte counts use
the existing complete frame. Relative mutable ranges, precise returned loans,
static provenance collisions, cursor projections and optional transfer/drop
retain native and exact source-diagnostic oracles. Both tracked runtime choices,
opaque native probes, capacities, flags and fixture bytes remain unchanged.

Both complete passes preserve all 22 probe/native status/full-stream hash pairs,
ten within-run native state pairs and 24 explicit fixture/support hashes. Reuse
the current ordinary SourceProbe/runtime and build only the missing ordinary
tracked-runtime object once, with exact attribution retained. Each pass still
has 17 probes, five driver-observed native compiles/runs and five workspaces.
Observed wall is 2.154 → 1.585 seconds and CPU 1.046 → 1.097 seconds; CPU rose,
normal caches are uncontrolled, and no statistical speedup or launch reduction
is claimed. Native execution is Darwin arm64; the wider audit remains ongoing.

## Consolidated approved consumer batch

This delivery combines the nine independently reviewed records below into
PR #1978. Every original head, focused history, contract map and immutable
receipt is retained. The complete current-master tree is preserved alongside
all reviewed changes; shared root rows and documentation retain both scopes.
The separately merged #1975 build/runtime batch is not counted again here.

| Original review | Preserved head | Record and exact scope |
| --- | --- | --- |
| [#1978](https://github.com/wove-lang/wove/pull/1978) | [`c36c1ae3eab2`](https://github.com/wove-lang/wove/commit/c36c1ae3eab204b6cc30dee1eafc6ab9eb697da9) | [Dependency recovery and selected root state vectors; mutable fixtures retained](audit/native-cli-state-isolation.md) |
| [#1981](https://github.com/wove-lang/wove/pull/1981) | [`389d2034048f`](https://github.com/wove-lang/wove/commit/389d2034048f557109b8f2c6627fb0e9b3225968) | [Two explicit int256 source-bound expectations and focused controls](audit/source-backed-spans.md) |
| [#1993](https://github.com/wove-lang/wove/pull/1993) | [`4c3b11b8181a`](https://github.com/wove-lang/wove/commit/4c3b11b8181a4aae809aa4702f8e3bfa2defed3d) | [Selected termios normal/early contexts across both origins](audit/header-consumer-reuse.md) |
| [#1995](https://github.com/wove-lang/wove/pull/1995) | [`e42951131e46`](https://github.com/wove-lang/wove/commit/e42951131e46ade9174cb5a2f2d1d8e33fc7f0c9) | [Five complete record/string consumers](audit/record-consumers.md) |
| [#1996](https://github.com/wove-lang/wove/pull/1996) | [`a5a5c89c61a7`](https://github.com/wove-lang/wove/commit/a5a5c89c61a77893bd07af58630d0670b2f50f48) | [Four complete inline/extent consumers](audit/inline-extents.md) |
| [#2004](https://github.com/wove-lang/wove/pull/2004) | [`652aa2e920b6`](https://github.com/wove-lang/wove/commit/652aa2e920b6e8548d044a6f43462b776926d6b3) | [Six complete native guard/extent consumers and two descriptor rows](audit/native-guards.md) |
| [#2007](https://github.com/wove-lang/wove/pull/2007) | [`44b894fb5255`](https://github.com/wove-lang/wove/commit/44b894fb52553f57e5abd6a888897c509986a58c) | [Two executed floating consumers; two guarded groups source-only](audit/floating-conversions.md) |
| [#2010](https://github.com/wove-lang/wove/pull/2010) | [`8c77182d4b7e`](https://github.com/wove-lang/wove/commit/8c77182d4b7eb2cc0e7c58fd6f7c7187002e8156) | [Five complete isolated runtime consumers](audit/process-consumers.md) |
| [#2013](https://github.com/wove-lang/wove/pull/2013) | [`cd13a2e25801`](https://github.com/wove-lang/wove/commit/cd13a2e2580197f59e80148a16cd772a1aadafdc) | [Complete source-compilation consumer and dedicated short boundaries](audit/source-compilations.md) |

Original measurements remain attributed to their actual producers, profiles,
platforms and source revisions. Native vectors, complete diagnostics and exact
authored spans, ownership/ABI, publication, preservation and cleanup contracts
remain. Guarded/inactive cases keep their original source-only qualification;
this composition does not turn them into native executions or savings.

Composition checks verify the complete tree/mode union, exact retained reviewed
files and the root/ledger/README unions. Current shared-runner source controls
check combined header expansion and source-bound staging without compiler/native
execution. One normal current-head CI and a narrow cumulative composition review
qualify the delivery. Historical compiler/native campaigns are not repeated,
no products are rebuilt or relabelled, and mixed-scope costs are not combined
into a new timing claim. Wider repository families remain queued.

## Reviewed cumulative batch

PR #1913 combines the independently reviewed cleanups below as focused commits.
The original PRs, heads and receipts remain preserved. The audit is ongoing;
this batch examines 48 groups, not the entire repository. The original catalogue
contains 770 concrete Make targets and 327 tagged manifests at f479. A read-only
refresh at `11d520988e6bf31155d7d27777cbc6887fd31759` contains 782 concrete
targets and 336 tagged manifests; its additions remain tracked separately.

| Record | Groups | Original review |
| --- | ---: | --- |
| Enum payload types below and contribution policy | 1 | #1913 |
| [Basic diagnostics](audit/basic-diagnostics.md) | 6 | #1917 |
| [Typed operands](audit/typed-operands.md) | 5 | #1920 |
| [Bindings and resolution](audit/binding-diagnostics.md) | 6 | #1926 |
| [Integer diagnostics](audit/integer-diagnostics.md) | 1 | #1931 |
| [Array diagnostics](audit/array-diagnostics.md) | 7 | #1932 |
| [Generation policy/layout](audit/generation-plan.md) | 1 | #1937 |
| [Generation failures](audit/generation-failures.md) | 1 | #1938 |
| [Preparation conflict](audit/preparation-conflict.md) | 1 | #1942 |
| [Direct and indirect calls](audit/call-diagnostics.md) | 8 | #1944 |
| [Frontend diagnostics](audit/frontend-diagnostics.md) | 2 | #1945 |
| [Expression and callable diagnostics](audit/expression-diagnostics.md) | 9 | #1950 |

The 45 diagnostic manifests remove 273 exact aliases and 134 quiet checks,
and save another 214 compiler invocations/setups through bounded multi-source
checks. All 136 native execution proofs, 235 object compiles and 136 links remain.
Summing the original observed pairs gives compiler invocations/setups
4856 → 4235 and Clang invocations 5273 → 4858. Wall time totals
995.94 → 924.11 seconds and user + system CPU 635.14 → 592.20 seconds.
These are sums of the original measurements, not a new combined run or a
statistical speedup estimate. Individual records retain slower observed pairs.

All those measurements keep their original actual producer
`22e5c0ae2ab7e5232a0b5986c6f149089a427273` and examined f479 attribution.
The separate generation records retain their own costs: failure cleanup removes
28 baseline Python wrappers; complete preparation snapshots add two observer
processes and make no speedup claim. Consolidation does not restamp a compiler
or repeat the historical measurement campaign.

Composition preserves current-base diagnostic expectations and combines the
query-only fault helper with preparation's inventory-selected source and full
generation snapshots. Focused combined checks exercise both interacting
consumers and the real incoming diagnostic rows. Their current fixture results
are separate from the historical before/after costs.

## Later cumulative batch

Following the actual #1913 merge at
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`, retain the next focused cleanups
together. This batch completes five additional manifest groups and a capacity
pass over two other groups. It does not complete their private-name/partition
audit or the repository audit.

| Record | Scope |
| --- | --- |
| [Enum diagnostic consumers](audit/enum-diagnostic-consumers.md) | Three complete native CLI manifests |
| [Numbered capacity](audit/numbered-capacity.md) | Capacity pass over source and test-dispatch manifests; other oracles queued |
| [Numbered library](audit/numbered-library.md) | Complete library consumer and shared helper |
| [Numbered foreign unit](audit/numbered-foreign.md) | Complete foreign-unit consumer |

These costs retain actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48` and the separate examined baselines
in each record. They are separate from the earlier 22e5/f479 measurements.
All complete before/final groups pass. Library and foreign-unit controls accept
renamed/reordered framed C files while preserving every opaque payload byte and
all native ABI/failure checks. No compiler is rebuilt for the audit.

The enum manifests share 69 identical materialized contracts, including seven
native proofs, and batch independent roots using the existing CLI. This saves
128 final-compiler launches. Removing two surplus-capacity copies of one native
proof saves four more source-probe calls. The complete batch removes 98 Clang
launches and nine duplicate native executions, object compiles and links. Every
distinct native proof remains with its original flags. Library and foreign-unit
changes remove incidental filename/source-prefix oracles and retain their
original launch counts; no speedup is claimed for those changes.

## Consumer contracts and Native CLI setup

The next coherent batch examines 18 additional complete consumers plus the
bounds-program portion of one Native CLI manifest. Its nine focused changes
retain original measurements and candidate compiler attribution. The separate
[merged enum/numbered batch #1960](https://github.com/wove-lang/wove/pull/1960)
is tracked independently; its groups and costs are not included here.

| Record | Scope |
| --- | --- |
| [Staged-build preparation](audit/staged-build.md) | One complete consumer; four unused-budget repeats removed |
| [Formatter](audit/formatter.md) | Two complete consumers retained unchanged |
| [Graph enum diagnostics](audit/graph-enum-diagnostics.md) | Three complete manifests; 24 full-contract copies removed |
| [Graph binding diagnostics](audit/graph-binding-diagnostics.md) | Six complete manifests; nine full-contract copies removed |
| [Graph emission framing](audit/graph-emission-framing.md) | Sequential framing step over the same unresolved-call group, not another group |
| [Ownership evidence](audit/graph-ownership-evidence.md) | One complete manifest; both native lifetime proofs retained |
| [Arithmetic emission](audit/arithmetic-emission.md) | One complete manifest; all 30 native vectors retained |
| [Integer graph consumers](audit/integer-consumers.md) | Four complete manifests; all 82 native vectors retained |
| [Native bounds consumer reuse](audit/native-consumer-reuse.md) | Six original runtime vectors share one build; unrelated IR-query rows queued |

The graph overlap pass removes 33 source-probe processes and Clang target
observations. Staged preparation removes four fixture launches/setups without
changing launched-work budgets. Native bounds reuse removes five public builds,
five target queries/object compiles/links and five project setups; all six
runtime vectors remain. This is a bounded Native CLI improvement, not a claim
to explain its entire regression.

Generated widths become complete opaque-frame checks with exact authored
coordinates, nonempty emission and preserved Darwin/Linux guards. One existing
test-mode case gains a real Clang syntax check in place of include spelling;
it adds one native invocation/setup. Formatter bytes, caller annotations,
ownership evidence, ABI, runtime errors and every distinct native vector stay
exact. No C parser, compiler implementation or new test framework is added.

The existing source probe/final compiler retain genuine actual producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`; no merged-master equivalence is
claimed and no compiler is rebuilt for the audit. Each record reports actual
launches, wall/CPU/setup work, slower observations, controls and excluded
attempts. Do not sum the unresolved-call framing step as an independent group.
These are observed pairs, without statistical speedup claims.

The broader Native CLI pass now prioritizes repeated public builds and setup.
Reuse requires identical materialized inputs, effective flags, modes, outputs
and setup plus a review of runtime state. Compiler/codegen speed remains a
separate lane. The original catalogue and refreshed counts above remain pinned
to their stated source revisions; later additions and unaudited families remain
queued.

## Native CLI build and runtime reuse

Four additional complete consumers are audited in
[Native CLI duplicate builds](audit/native-cli-build-reuse.md): profiles,
conversion warnings, shared borrow and array replacement. Eleven redundant
invocations are covered by complete retained contracts; two more builds share
their existing consumer across all three original array-replacement vectors.
All eight complete original/revised runs pass, with unchanged distinct
diagnostic, ownership, native and publication contracts.

A separate [root runtime-vector record](audit/native-cli-runtime-vectors.md)
covers twelve selected rows, keeping all twelve executions while sharing four
builds. The wider root manifest remains queued. This follows the earlier
fixed-field bounds audit tracked independently in PR #1969; its savings are
not counted again here. PR #1960's enum and numbered/library consumers are also
independent.

These observed pairs reduce public compiler invocations/project setups from
155 to 134, including build attempts from 65 to 44, and Clang calls from
375 to 258. Fifty remaining program executions preserve every distinct vector;
ten removed executions repeated complete contracts. Installed copies remain
five. Observed wall time is 89.31 → 55.17 seconds and runner plus waited-child
CPU is 55.20 → 37.69 seconds. Individual records retain slower observations
and exact scope; this is not a statistical speedup estimate or a measurement
of the entire Native CLI job.

The genuine existing producer remains
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`; no compiler is rebuilt or relabelled.
The two focused commits replay unchanged onto actual master
`038e8fd9c776d30bd85128451979c4f8c0151445`. All seven qualified owned blobs,
121 referenced fixture inputs and fourteen recorded stock helper blobs remain
identical across that carry. The ledger is added afterward.

## Native CLI state isolation

The [state-isolation record](audit/native-cli-state-isolation.md) completes the
dependency-recovery consumer audit and examines fifteen additional root vectors
plus seven retained mutable rows. Six builds keep all fifteen distinct state,
lock, ACL, handle and query executions. Three complete Linux-guarded recovery
aliases are removed while exact packets, streams and guards remain. Both full
recovery manifest invocations pass on Darwin with ten active rows unchanged;
Linux native execution is not claimed.

The comparable revised selections pass: compiler invocations/project setups
25 → 16, Clang calls 170 → 80, sixteen native executions and two installed
copies unchanged. Observed wall time is 18.53 → 9.32 seconds and runner plus
waited-child CPU is 22.49 → 10.55 seconds. Seven mutable rows retain independent
initial files/allocation state; their separate unchanged observation is recorded
without a before/after speedup claim. All these counts remain separate from
PR #1975's consumer and root-vector batch.

The original inventory's 29 matching Native CLI setup groups have explicit
dispositions across the audit records; six potential repeated builds are kept
for native fixture-state isolation. This does not complete the wider root
manifest, standalone recipes or repository audit.

Qualification keeps the genuine existing producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`. Carry onto actual master
`3e32f00a8e0e6350fa0d2219fb7004309e2cc15e` preserves the six complete qualified
primary rows, all 43 referenced inputs and fourteen recorded stock helpers.
Only the nine intended root rows are removed; all 196 unrelated current-base
rows remain byte-identical. The whole root file intentionally differs from the
qualified source by unrelated PR #1975 rows, which are kept independent.
No compiler is rebuilt or relabelled and no qualification is repeated merely
for attribution.

## Enum payload type diagnostics

Examined `tests/stage-2/cli/native/enum-payload-type-diagnostics.tsv` on master
`f479bc1ee248eed03be681a484aa4d899f28ba35`.

The CLI migration left three groups of identical checks:
`canonical-json/check/cc`, `type-new-second-json/check/cc` and
`imported-generic-json/check/cc`. In each group only the row label differed.
Keep its `-json` row and remove the two duplicate rows, without replacements.

Every remaining row is unchanged. This retains canonical/dotted/short syntax,
payload type and precedence errors, ownership and imported/generic origins,
human and default diagnostic formatting, distinct build-path rejection,
input/publication preservation and all four strict sanitizer/native exit-42
controls. No compiler, fixture program, runner or expected diagnostic changed.

Measured the full stock consumer before and after with the same existing final
release `wovec 0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0, unchanged fixture
flags/jobs, fresh per-case temporary directories and no reused project cache.
The Stage 1, Stage 2 and runtime source trees of that compiler's producer match
the examined master. This is reuse of the genuine existing compiler, not a
compiler built from this audit branch.

Both runs used the existing shared Clang observer. CPU includes the runner and
waited children. One successful observed pair gives:

| Work | Before | After |
| --- | ---: | ---: |
| Wall time (seconds) | 26.59 | 27.15 |
| User + system CPU (seconds) | 18.69 | 18.66 |
| Final compiler invocations | 136 | 130 |
| Clang invocations | 148 | 142 |
| Isolated case setups | 136 | 130 |
| Installed compiler copies | 1 | 1 |
| Native program runs | 4 | 4 |
| Native object compiles / links | 4 / 4 | 4 / 4 |

Both complete runs passed. The cleanup removes six compiler launches, six
native target observations and six isolated setups. This pair does not show a
wall-time improvement; no speedup is claimed. The benefit is less duplicate
work with the same distinct contracts and native proofs.

## Imported production diagnostic spans

The [source-backed span record](audit/source-backed-spans.md) covers two
selected int256 expectations after the reviewed #1977 repair. Explicit staged
byte anchors preserve exact file, offending token, span, code, message and
record order while the fixture-local span remains literal. Missing or ambiguous
anchors, including overlapping matches, fail before compiler/native launch.
This does not complete the wider int256 consumer audit.

The focused C11 case, real UTF-8 prefix control, eight wrong-packet controls,
three invalid-anchor controls and three existing static cases pass. Both
anchored rows resolve to their complete repaired packets. A read-only check
preserves 5,831 other eligible static JSON expectation values; it does not
execute those cases. The original complete Make int256 success retained by
Extra predates this harness change and is reused with its exact scope.
No duplicate whole-target qualification or compiler build is performed.

Compiler, target-query, project and install counts remain one each in the
focused original/revised pair, with no native program execution. The detailed
record retains wall/CPU observations without claiming a speedup. Qualification
keeps genuine producer `a078dacf26eae889773730f4c67159b3d9bb7d46` and its actual
version/tree/hash. The newer carry base is recorded separately.

The [production runtime-location record](audit/production-trap-spans.md) covers
one unsigned-arrays trap in imported `append_bytes`. Existing Wove-tree
authority bounds its reported nonempty span by that public declaration, while
file, message, status and complete stream framing stay exact. All 51 other
literal native traps and imported fixture spans remain unchanged. The focused
native case and existing runner controls pass; source-authority and retained
result controls add no Clang work. This is a one-case production-location audit,
not a relaxation of fixture diagnostic spans.

## Header normal and early probe reuse

The [header consumer record](audit/header-consumer-reuse.md) covers the selected
normal/early probes in termios and termios-settings. It preserves 24 independent
origin/standard/profile contexts per family and every runtime vector, with
48 compiler/project setups replacing 96 and 372 Clang calls replacing 744.
All 96 native executions and two installed copies remain. The observed pair
totals 125.11 → 74.59 seconds wall and 106.80 → 52.04 seconds CPU, without a
statistical speedup claim.

All four selected original/revised consumers pass; all 192 runtime workspace
snapshots are unchanged. Complete source projections preserve diagnostics,
build contracts, runtime vectors and unmapped-platform defaults. The existing
66-group source-only shard checker and focused configuration/disarm controls
pass. These source observations do not claim native execution of other profile
cases or other platforms. Wider termios/header fixture audits remain queued.
The shared runner reuses its existing `runs` interface; only 32 fixture mode
cells change. Genuine producer `a078dacf26eae889773730f4c67159b3d9bb7d46`
retains its actual attribution, with no compiler build or broad CI retry.
A separate verified `131a47c` final passes the bounded per-module-include
control: four C11 ISO builds, eight original normal/early executions and eight
unchanged runtime workspaces across both origins and both families.

## Diagnostic-line and bounded-search frame

The [native diagnostic/search case](audit/diagnostic-search-frame.md) validates
a complete frame instead of one incidental 24,434-byte count. All sixteen Wove
runtime checks, exact source coordinates, graph-row capacity and output budget
remain unchanged. Both passes keep one emission/compilation/execution and equal
captured graph/native full streams; thirteen no-process negative controls and
the stock consumer controls pass with the same existing qualified products.

## Identity-collision emission frames

The three [identity-collision cases](audit/identity-collision-frames.md) validate
complete nonempty frames instead of three incidental generated-byte counts.
All nineteen collision-sensitive prefix rows, fixture source coordinates,
65,536-byte budgets, native symbol macros and three exit-42 vectors remain exact.
Both passes retain three emissions/compilations/executions and all six captured
graph/native full-stream pairs; thirty-two no-process negatives preserve failure
controls. Existing qualified products are reused without a build or restamp.

## Compositional-view tracked cleanup frame

The [tracked compositional-view case](audit/compositional-cleanup-frame.md) uses
a complete frame instead of one incidental 2,625-byte count. The original owner
transfer, mutable/shared fixed views, opaque cleanup verifier, tracked allocator
recipe, exact source coordinates, row/output capacities and native exit remain.
Both passes retain one emission/compilation/execution and identical captured
graph/native full streams; thirteen negative and stock consumer controls pass
with existing qualified products. The slower local wall observation is retained.

## Standalone SQLite handle-out frame

The [manual SQLite fixture](audit/sqlite-handle-frame.md) had a stale 9,456-byte
oracle against a valid 8,010-byte frame, stopping before native work. The initial
failure remains recorded; its unchanged retained-frame native control returns42,
and the complete-frame after manifest passes with equal graph/native streams.
Ownership/status checks, source span, capacities and library flags remain exact.
Thirteen negative controls pass; no suite/Make registration or CI-execution claim
is added, and no full before timing or speedup is invented.

## Native storage and byte-tail frames

The [native storage record](audit/native-storage-frames.md) replaces six
incidental C widths and ten include-prefix snapshots with complete emission
frames across both registered manifests. All 16 probes, six native
compilations, 14 executions, ten exact Wove rejection packets and nine literal
runtime traps remain. Pointer-conversion ABI compilation, capacities and
normal/tracked runtime selection are preserved. Original/revised results,
existing runner controls and 201 retained-result controls pass without a
compiler build or additional native work for the controls.

## Native handle-out emission frames

The seven [registered native handle-out cases](audit/native-handle-out-frames.md)
replace four incidental widths with complete frames. Lifetime counts/statuses,
transfer and cleanup, exact initialized-owner trap, compile-only void-storage
ABI acceptance, string vectors/null, three complete Wove diagnostics and all
fixture coordinates/capacities remain. Both passes keep seven probes, four native
compilations and three executions with identical captured graph/native streams;
forty-nine negative controls pass using the same genuinely current products.
