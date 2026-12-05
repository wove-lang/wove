<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Emission and source-consumer contracts

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
five complete consumers below on `d7a52094aa65d5942847385f97497678d09c009e`.
Keep all 43 cases, 18 native vectors and 26 complete rejection packets. Seventeen
ordinary emitted-width snapshots and 22 opaque C-prefix records become the
existing nonempty [emission frame](graph-emission-framing.md), with all three
authored file/span coordinates unchanged. No C source is interpreted.

The module-array billion-element repeat has a deliberate emission-only purpose.
Its original 1,024-byte output budget remains a compactness bound. It never
compiles or allocates a billion-element native object. The complete opaque frame
is an authority for the actual emitted byte extent, rather than a fixed C width
or a required C initializer spelling. The fixture still has to fit that original
small budget, then succeed in an exactly sized buffer with the same complete
packet. A buffer one byte shorter must return the original complete error-16
packet, including `file 0 bytes [190,309)` and line/column `6 2`.

The current packet is 474 bytes: budget 474 succeeds and budget 473 fails with
that exact diagnostic. These are observations, not new constants in the test.
The old 392-byte failure threshold is removed. The embedded-source consumer's
incidental 3,800-byte short threshold uses its own earlier complete frame too;
its original 16,384-byte complete budget, assets and failure packet remain.

The existing graph runner accepts `exact REFERENCE_BUDGET` and
`short REFERENCE_BUDGET` in the output-capacity column of emission-only
`--emit-graph` cases. An exact case first checks the complete packet within the
authored reference budget, then verifies an exact fit. A short case requires an
earlier checked complete twin with the same ordered argv, source bytes, assets
and environment. It verifies an exact fit if necessary before subtracting one
byte. The existing byte-frame reader validates every reference; the ordinary
packet checker still compares the full short error. Native annotations are
rejected for these boundary modes. Facts are local to one manifest; no native
workspace is shared. Consumers without boundary modes retain their existing
transport path without payload caching or extra source reads.
Command selection skips the manifest's mode/target prefixes before checking the
command; source filenames that look like command or budget tokens stay data.

Keep the remaining distinct contracts:

- Module-table values, imported aliases, exact nominal/element types, nested
  fixed layouts, static-storage immutability and all indexed-read traps.
- Compile-time arithmetic, imported constants and array extents, including
  overflow, division, wrong-type and cycle diagnostics.
- Binary/text embeds, reordered file identities, defining paths and source
  errors. Original asset paths are moved away before native compilation and
  execution, through the unchanged staging function.
- Declaration metadata, aliases, generic operations and payload bindings.
- Unset, empty, relative and absolute environment selections, immutable aliases
  and runtime fallbacks, with every original native exit and stream.

Three module-array case labels describe the retained semantic or buffer
contract. Apart from the three declared capacity fields, all command arguments,
scratch bounds, modes, targets, source identities, assets, environment values
and native contracts are exact. All 26 rejection packets remain exact; only the
two short cases change their capacity fields, and one changes its label. Other
rejecting blocks remain byte-identical. No complete input contracts are aliases.

Both full passes succeed. All 61 primary probe/native outcome and stream-hash
pairs match, all 36 within-run native workspace snapshots are unchanged, and 38
Wove fixture hashes remain exact. The extra complete/exact-fit probes are
recorded separately from the original case outcomes. Reader, frame parser,
asset transport and native-consumer function ASTs remain unchanged.

Twenty-one focused transport controls cover changed UTF-8 byte extents, missing
anchors, changed source/assets/environment/mode/target/scratch, malformed
budgets, native-boundary rejection, inconsistent fit packets and wrong complete
short-error codes/spans. They launch no compiler or native process and make no
C-compatibility claim. One unchanged bundled-provider source-graph case also
passes with its three structured provider rows and two Wove-probe invocations;
its authored source-packet expectations are retained. The four initial bounded
capacity-authority probes are setup evidence outside the measured pair.
An actual graph with source filenames `--emit-graph` and `short 1024` also keeps
its original complete packet through both the transport and full consumer.
Four prefix-value controls and all 43 scoped command positions are checked.

Reuse the immutable stock helper SHA-256
`23731eb5c2e6fdd03f4b8fd34e605798374885f8c7d37845f6aed1070ea24d45`,
previously built once from frozen actual253 source through qualified final
`wovec 0.0.261205.0232-b30e99b`, actual source
`b30e99b64e42fee99d7c294d6d4dcd2271e2deb0`, SHA-256
`eda7679b90c4bdaf40801434d530b18ae0c0048b58f5290dc9768f597eac41d9`.
Its complete 10,833-entry source/archive mode tree equals actual253. The landed
d7 change contains only the generic audit's five test/documentation files;
compiler/runtime/support inputs remain identical. Original 6ea runtime objects
retain their producer and flags. No parent, compiler, probe or runtime is built
for this cohort, and no historical campaign is repeated or relabelled.

Both passes use the same Apple Clang, `-O1 -fno-inline-functions`, immutable
products, serial stock driver and fresh native workspaces. CPU includes waited
children. An initial passing candidate is retained separately; the final runner
avoids unnecessary caching for ordinary consumers, so its affected groups were
qualified again before recording the final pair below.
The reviewed main budget implementation and its source-qualified measurements
remain sealed separately. A subsequent command-position correction preserves
all 63 actual probe/native outcome pairs, including the two added fit checks;
its final full-cohort observation supplies the after column here. The original
before pass is retained once.

| Complete consumer | Cases | Native runs per pass | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: |
| `module_arrays/cases.tsv` | 11 | 5 | 2.60 → 2.11 | 1.64 → 1.41 |
| `computed_constants/cases.tsv` | 11 | 3 | 2.33 → 1.97 | 1.53 → 1.29 |
| `embed/cases.tsv` | 12 | 3 | 2.58 → 2.04 | 1.68 → 1.41 |
| `declaration_slots/cases.tsv` | 2 | 2 | 1.48 → 0.90 | 0.60 → 0.48 |
| `environment/graphs.tsv` | 7 | 5 | 2.13 → 1.81 | 0.94 → 0.83 |
| Total | 43 | 18 | 11.13 → 8.82 | 6.38 → 5.41 |

Source probes increase 43 → 45 and observed Clang launches 51 → 53 for the two
exact-fit validations. All 16 native compile/links, 18 native executions and
16 native workspaces remain. Asset staging setups increase 18 → 19. These are
observed costs, not new launch-count assertions. Earlier slower observations
retain their original candidate attribution;
no saving or statistical speedup is claimed. Native execution is Darwin arm64
only. Other consumers and the repository audit remain ongoing. Misc's reserved
artifact and catalog/naming/member setup scopes are untouched; #2015's full
landed-master CI closeout and the separate ready cohorts retain their evidence.
