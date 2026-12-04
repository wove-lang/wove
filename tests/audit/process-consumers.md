<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Isolated native runtime consumer reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
five complete manifests below at
`c0d121c89912e04a461f85f742f74d4961a13f81`.

Sixteen groups repeat identical materialized build inputs and effective flags.
Use existing `phases.runs` for eleven groups. Each original runtime label, argv,
exit and exact stream/span remains. Each execution is still a fresh process.
Remove the scalar callback's complete native alias and four prototype emit-only
rows whose full build contracts are already checked by their native-result rows.
All unrelated manifest lines stay byte-identical. No fixture, controller,
compiler, flag, native capability or publication check changes.

Borrow-extent tests retain accepted facet/mutable results and both exact short
extent failures, including the facet's argument-evaluation precedence proof.
Their buffers are local to each process. Keep all check-only, wrong-extent,
reborrow, RLE and scoped controls. Callback tests retain scalar and borrowed
adapters, semantic queries, real native callbacks, nullability, escaping and
Clang-error contracts. Removing the duplicate scalar build does not remove a
unique native result.

Prototype tests retain project/bundled origins, direct/later name collisions,
all check-only paths, declaration placement, macro/attribute contexts, distinct
flags and same-path observation. Only the four identical build-only aliases
are removed; their native rows also check the original complete build contract.

Phase tests share the signed-division/trap program, preserving its exact trap
span. The trap now runs before the independent console case; per-group ordering
and the relative order of unrelated cases stay exact. The separate compile-only
case, byte-valued command, console stdin/argv/streams, tool-output assertions,
variadic warnings and ownership/initializer diagnostics remain. All six existing
phase attribution/input/fresh-process controls pass unchanged.

Eight wait-usage pairs keep bundled and project providers separate and retain
wait3/wait4, status/nullable status, usage/null usage and both-null cases. Each
process creates a child, checks the returned identity and reaping, verifies
usage/status behavior and returns the original result. Null-usage cases also
check the subsequent no-child result. Both original and revised complete suites
pass; all 101 runtime workspace snapshots preserve bytes, modes and identities
within their run. Required-usage rejection and hidden-native Clang errors remain.
Foreign fixture files stay opaque; no native compatibility is reconstructed.

Both measured passes reuse the same genuine shared release:
`wovec 0.0.261204.2310-c0d121c`, actual source
`c0d121c89912e04a461f85f742f74d4961a13f81`, SHA-256
`12b490570faca4b5e16bce5ef458b42cb31d1514e736f65e1ccdc0e819b8f986`.
Reuse the normal shared emission-facts helper once in each callback pass.
No compiler or helper is built for this pair. Use the same Apple Clang,
authored flags/jobs and stock consumer with fresh isolated projects. Stock
fixture tools retain their own journal and delegate to real Clang; the existing
transparent observer records other native work. Normal host flags remain
`-O1 -fno-inline-functions`; the existing runtime object has identical source
inputs and original flags. CPU includes the observer and waited children.

| Complete consumer | Compiler / projects before → after | Native executions | Clang calls | Wall seconds | CPU seconds |
| --- | ---: | ---: | ---: | ---: | ---: |
| `borrow_extents.tsv` | 14 → 12 | 6 → 6 | 38 → 28 | 5.82 → 3.75 | 4.55 → 3.31 |
| `callbacks/cases.tsv` | 19 → 18 | 10 → 9 | 56 → 51 | 8.29 → 9.99 | 6.90 → 6.67 |
| `optional-prototypes/cases.tsv` | 26 → 22 | 12 → 12 | 82 → 65 | 14.83 → 11.89 | 10.67 → 8.19 |
| `phases.tsv` | 8 → 7 | 5 → 5 | 31 → 27 | 5.37 → 5.99 | 4.59 → 4.13 |
| `wait_usage/cases.tsv` | 24 → 16 | 18 → 18 | 228 → 136 | 22.97 → 12.61 | 31.23 → 17.86 |
| Total | 91 → 75 | 51 → 50 | 435 → 307 | 57.28 → 44.24 | 57.94 → 40.17 |

Target observations fall from 92 to 76, syntax/AST work from 28 to 20,
objects from 259 to 171 and links from 56 to 40. Installed compiler copies
remain five; emission-facts invocations remain one. Launch counts describe
observed work and are not new test assertions. These are one observed pair per
group, with slower callback and phase wall times retained, without a statistical
speedup claim. All 66 fixture blobs and 20 helper/extra-input hashes are retained.

An initial observer-only setup mistake stringified the phase fixture's byte
argv. Its incomplete phase attempt is excluded. The first three passing
baselines were reused; after correcting delegation to preserve the original
argv, both remaining complete baselines passed. No product failure is inferred.
Darwin arm64 execution is observed; Linux execution and whole-family or
repository completion remain unclaimed.
