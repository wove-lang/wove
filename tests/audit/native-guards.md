<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native guard consumer build reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete native `nullable-references`, `optional-enums` and four stdlib extent
consumers at `946b8a7839341a2d1a154c655fa837bbe8cd2f7d`. The descriptor-provenance
selection covers only `imported-absent` and `imported-missing`; its other 97 rows
remain unchanged and queued for further audit.

Six groups have identical complete materialized inputs, compiler argv, outputs
and build expectations. Reuse each first publication through existing
`phases.runs`, retaining both original runtime vectors and their labels:

- Imported descriptor absence and a missing owner retain distinct traps.
- Nullable shared storage retains native pointer identity, one drop and the
  inactive-storage trap.
- `arc4random`, `lcong48`, `rand48` and `seed48` extent checks retain both bundled
  and project paths. Their authored Wove branches select different callees by
  argv; both executions and each exact trap span remain necessary.

Every vector still starts a fresh process. Authored Wove uses local storage,
fresh locale/owned handles and argument selectors, supplying no persistent file
path to these shared vectors. All 43 runtime workspace snapshots in the paired
runs preserve observed bytes, modes and identities. Native source was not parsed
to infer compatibility or state independence.

Remove three optional-enum aliases. `present-batch-bin` duplicates the complete
`present-batch-cc` input/argv/output/native contract. The truncated and empty AST
response variants duplicate the retained failed-response check: the actual
check-only path queries no AST response at all. Retain the explicit zero-query
assertions and all preservation checks. The existing fixture journals contain
only seven target observations before and five after, with no AST response
consumed. Actual native compilation of the missing enum still fails through
Clang, and the Wove conversion trap, feature/reinclude/unselected cases and
external macro use remain separate. Every unrelated row stays byte-identical.

Both measured passes use the same genuine final
`wovec 0.0.261204.2109-ef43cca`, actual source
`ef43ccabfe5e3912f2b27f11ec6840e24e984d40`, SHA-256
`5cbf2f0280b6e2bb60a4504552d8e796aff19ba68af1721ac5eb0eddf2379451`.
Use the same Apple Clang, authored flags/jobs, stock consumers, fresh isolated
projects and no reused project cache between passes. Fixture tools keep their
own native journals and delegate directly to real Clang; other cases use the
same transparent native observer. No extra tool wrapper is introduced.

| Consumer scope | Compiler / project setups before → after | Program executions | Clang before → after | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| Descriptor selected pair | 2 → 1 | 2 → 2 | 8 → 4 | 4.38 → 2.30 | 2.84 → 1.46 |
| Complete nullable references | 9 → 8 | 6 → 6 | 29 → 25 | 5.68 → 4.40 | 3.71 → 3.24 |
| Complete optional enums | 14 → 11 | 6 → 5 | 34 → 28 | 8.56 → 5.66 | 4.50 → 3.56 |
| Complete `arc4random` extent | 2 → 1 | 2 → 2 | 18 → 9 | 2.64 → 1.10 | 2.24 → 1.16 |
| Complete `lcong48` extent | 2 → 1 | 2 → 2 | 18 → 9 | 1.88 → 1.11 | 2.29 → 1.19 |
| Complete `rand48` state extent | 2 → 1 | 2 → 2 | 18 → 9 | 2.59 → 1.13 | 2.25 → 1.15 |
| Complete `seed48` extent | 2 → 1 | 2 → 2 | 20 → 10 | 1.90 → 1.10 | 2.46 → 1.41 |
| Total | 33 → 24 | 22 → 21 | 145 → 94 | 27.64 → 16.80 | 20.30 → 13.17 |

Target observations fall from 33 to 24, syntax/AST observations from 12 to 7,
object compiles from 78 to 48 and links from 22 to 15. Installed compiler copies
remain seven. Only the complete native alias loses an execution. Counts describe
measured work, not new launch-count assertions. Timings are one observed pair.

A separate integration pass with genuine post-linkage-change final
`wovec 0.0.261204.2150-00b6502`, actual source
`00b6502fcb03791b3fcb19562117ea8e528dad96`, SHA-256
`61cad3dcc91e8fc58c5827ec7fb42f3063f7166a9bcef564aa1fecd55df2be64`,
passes the revised selection and all 21 program executions with unchanged
runtime workspaces. That pass is separate from the ef43 timing pair. Existing
normal release products are reused without a parent build. Darwin native
execution only is claimed. No product, runner, fixture-source, flag or framework
changes are needed; the remaining descriptor and repository scopes stay queued.

The subsequent syntax carry onto
`a5b2ab982536f4818a51f01ea5943aee23ac4d72` preserves all 40 qualified fixture
files, all 15 stock helpers and every authored manifest expectation. Rebuilding
the intended grouping from actual master's rows gives the same seven revised
manifests. A separate bounded integration pass again passes all 21 executions
with `wovec 0.0.261204.2212-77eef58`, actual source
`77eef582250fea35882a24c0034de763846dcc79`, SHA-256
`de7a2d723ee7a176cee87c4baf5cac95aa87ab0e05b2681dcc0dd35359fd3441`.
Its complete source/input tree equals that actual merge. Runtime workspaces
remain unchanged. This reuses the already qualified release; both earlier
observations retain their own producer attribution and are not restamped.
