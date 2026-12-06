<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Retire the unused emission catalog

[#2100](https://github.com/wove-lang/wove/issues/2100) removes the alternative
canonical-byte/body-offset catalog and a separate declaration-name registry.
The installed compiler already uses the module emitter and cached naming plan.
Test-only reachability is evidence for this assessment; the contract map below
is the reason the redundant implementation can go.

## Reachability and boundary

At base `c31a156a42143a78de70c419a96632c224d5c08c`, the only importers of
`emit/prepared/{catalog,ranges,bodies,rows}.wove` are their dedicated fixtures
and each other. `emit/naming/declarations.wove` has one dedicated fixture.
Repository-wide references and the authored embed inventory have no other
route or inactive cfg alternative. Graph-only `inspect module` queries against
`stage-2/wovec.wove` report each module absent with complete graph/target
coverage; `emit/graph.wove` is a present positive control. Queries used the
normal default macOS/aarch64 profile, without body checking or code emission.
The query captures precede the sole intervening #2115 file-read manifest repair;
every root, import, profile and embedded compiler input is identical at this base.

Keep `emit/graph.wove` and `emit/c.wove`, including their recorded writer entry
points: ordinary `write_graph_c` and `write_c_pass` call those implementations
with empty offset vectors. Keep the shared preparation, helpers, includes,
selection, members, runtime, naming and module-emission paths. The catalog
manifest/driver retain their names and all remaining consumers. No numbered,
foreign, library or native fixture is removed. Bundle membership/count/order,
partitioning, the 2× logical-CPU policy and completion-driven executor are
unchanged; #2098 remains separate.

## Contract map before removal

Paths in this table are relative to `tests/stage-2/emit` unless noted.
Return numbers identify the old fixture's failing assertion, not diagnostics.

| Retired fixture assertions | Retained authority and disposition |
| --- | --- |
| `catalog/probe.wove`: ordinary/recorded sizing and exact byte equality, untouched short-buffer canaries and unknown offsets, short offset-vector rejection, leading/trailing guards, original-row definition boundaries and zero-width foreign prototypes (3–16, 20–21, 33–34) | Retained in this same fixture, in both ordinary/private-helper modes. The public combined-C writer is live. |
| `catalog/probe.wove`: one module hash and encoding (35–36) | Retained directly against `prepared/names`; no temporary catalog owner needed. |
| `catalog/probe.wove`: catalog field round-trip/settings matching and retained-marker/private/library/test routing (17–18, 22, 29–32) | Remove the unused catalog configuration adapter. `modules/probe.wove` checks the real executable/test/library entity roles and rejects simultaneous test/library selection; native CLI library/test cases remain. |
| `catalog/probe.wove`: prepared membership, isolated output versus copied catalog slices, unchanged selector-use bits (23–28) | Remove the two obsolete assembly routes and their comparison. `modules/probe.wove` checks unique checked-row entities, real generic defining owners, structural/storage/worker/callback/snapshot owners and foreign roles. `artifacts/write.wove` compares exact real C/header writer output to the prepared artifact bytes; native artifact cases compile/link/run that manifest. The removed range copier has no binding access; its selector-use observation is not a separate live behavior. |
| `catalog/ranges.wove`: measured/exact/short guarded output, copied order and fixed interface prefix (1–7), invalid row without output change (15, 18–19) | Keep the combined writer's explicit no-write/guard tests above and the real module C/header measure/exact/one-byte-short checks in `artifacts/write.wove` (44–47). Keep artifact path guarded-output controls. The artificial `ABCD` permutation and `context-interface.h` prefix belong only to the removed copier. No new atomic-write promise is inferred for module artifacts. |
| `catalog/ranges.wove`: settings mismatch (8–14), past/reversed offsets, large windows, truncated vector (16–17, 20–22), empty/prototype-only slices (23–24) | These malformed offset/window inputs and settings no longer exist. Empty real module plans remain covered by `modules/empty.wove` and `modules/work.wove`; foreign prototype boundaries remain in the combined fixture and real foreign artifact cases. Preserve current module-plan fail-closed checks rather than invent a replacement offset API. |
| `prepared/rows.wove`: exact packed order, prototypes/gaps, pinned/original rows and specialization origin (1–5, 13–17) | Retire the unused assignment-array representation. Keep real module owner/alias/order checks in `modules/work.wove`, actual generic row/defining-owner checks in `modules/probe.wove`, and native artifact linkage. The old origin assertion merely compared manually constructed rows; current controls use checked generic instances. Numbered-unit equality and native linkage fixtures remain. |
| `prepared/rows.wove`: truncated/oversized assignments, invalid/huge unit counts, invalid unit IDs and uninitialized function table (6–12, 18) | Remove inputs exclusive to the retired packer. `modules/empty.wove` keeps invalid-root/name/helper rejection with no partial plan; `modules/probe.wove` keeps invalid product rejection and actual checked membership. No arbitrary assignment/unit adapter is introduced. |
| `naming/declarations.wove`: full-key/name duplicate, unequal-key collision, inconsistent mapping and short capacity (1–4, 6) | Assess separately: this registry is not the selected declaration naming path. The live `naming/modules.wove` already checks complete keys/tokens, aliases, duplicate reuse, inconsistent mapping, collision, retained original bytes, unpublished row and capacity canaries. Actual selected declaration/helper/native conflicts remain covered by `naming/preflight.wove`, `naming/diagnostics.wove` and the CLI `naming/live/cases.jsonc` setup. Keep the live declaration-collision error constant and preflight. |
| `naming/declarations.wove`: unused-tail canary and reverse collision (5, 7) | Transfer to the existing production-module registry control in `naming/modules.wove`: initialize/check the unused byte tail after duplicate/mismatch/collision, and reject the same forced collision in reversed insertion order without insertion or cursor change. The normal and ASan/UBSan manifest rows both execute these assertions. |

Only four manifest rows disappear: `ranges`, `prepared-rows`,
`declaration-collision-registry`, and `ranges-sanitized`. The combined-C row and
all eleven other naming rows remain. Shared collision-publication setup remains.

## Original validation and representative cost

Use the existing genuine compiler from source `f0f9b1b`, literal version
`wovec 0.0.261205.1940-f0f9b1b`, SHA-256
`a4afb6029225535376511db3bf1517b336b2dce3d4ce0c9558ac3cf7a7f8109b`.
Every producing input is equivalent at this base; intervening changes are test
manifests/audit documentation. The removed modules are outside its import/embed
closure. No compiler, parent/history image or provider is rebuilt or relabelled.
Ordinary missing fixture producers use their existing Make recipes.

The stock catalog runner, shared producer and unchanged live-publication setup
pass before and after on Darwin arm64. Flags, case isolation and dispatch stay
unchanged. Observed counts include shared-producer/verifier/live setup:

| Observation | Before | After |
| --- | ---: | ---: |
| Catalog manifest cases / case-program runs | 16 | 12 |
| Case-local Wove compiler builds | 13 | 9 |
| All observed Clang tool launches | 65 | 50 |
| Observed Clang `-c` launches | 38 | 30 |
| Shared producer + runner wall seconds | 48.98 | 37.85 |
| Waited child CPU seconds | 43.77 | 36.13 |

Clang counts are actual argv observations, including target/probe/link work;
they are not inferred from generated C. Timings are one local observation per
variant, not a statistical speedup claim. The objective is fewer maintained
paths. The normal module-ownership, module-interface (headers/storage), module-artifact
and native-include Make targets also pass: 49 cases across five manifests, including
their existing sanitizer/native controls. This retained-group run adds no before
measurement or speed comparison. Compiler/fixture input hashes stayed unchanged
through validation; no generated C payload was inspected.


## Current selected carry qualification

The queue-selected carry uses actual master
`f0959767cd3ac1ffa800d8f53d7c7c6dea334b62`. All carried implementation/test
states match the reviewed cleanup. The complete current `tests/AUDIT.md`
ledger, live `emit/c.wove`/`emit/graph.wove`, module scratch changes and signal
provider stay base-exact. Earlier carry evidence remains immutable in its
local receipts and archived published heads.

Use the existing genuine compiler from producing source
`81a7fc2b837b013461b9e0e75f85ad374b11232b`, literal
`wovec 0.0.261205.1854-81a7fc2`, SHA-256
`4e05f2c667e01dea7db846587fa60a3123413645d1216ed0f090049bf8dcf1c7`.
The retained landing correspondence records all 11,168 entries/modes equal to
actual `5cf985e43`, tree `1bb74a56268df6432d8ee514e66e4a89cd5217a1`.
Actual `f0959767` differs by exactly three diagnostic test/documentation paths;
all other source entries and modes, including compiler/provider/runtime and
catalog inputs, are exact. No current-source version or embedded provider is
relabelled. The selected tree/count, image hash and literal are independently
checked; the qualification seal remains
`dc3f6214110147783333964e183de1637abc7146a7a4fc8fb4ce094cc3e1441d`.

Retain the preceding twelve-case stock catalog qualification, its normal Make
fixture creation, current source check and complete 744-file live-root query
with their actual `5cf` scope. All twelve program statuses/full streams match
the preceding reviewed results. The supplied producer's native-group, source
and four-shard qualifications also keep their original scope.

On the selected `f095` carry, current compiler source checking passes again.
The existing combined-C, normal module-registry and ASan/UBSan module-registry
products each return 42 with full streams equal to the retained qualification;
product hashes remain fixed. This performs three targeted native executions
without case-program compilation or fixture/compiler/parent builds. Normal
source-check native observations are not separately traced. The historical
before baseline and 49-case campaign are not replayed; no generated-C
interpretation or timing comparison is added.

Current carry receipts are sealed under `build/carry-2116-f095/`, referencing
the unchanged full native/product qualification under `build/carry-2116-5cf/`.
