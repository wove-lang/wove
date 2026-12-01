<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Installed formatter caller recipes

`cases.jsonc` supplies all Wove sources, compiler flags, expected files,
streams, filesystem contracts, and native-tool observations. The shared
`../../host_recipe.py` only stages and executes those external contracts;
`../../recipe_tool.py` records forwarded argv and performs declared writes.
Neither Python file contains formatter cases or Wove assertions.

The first 23 recipes replace the case-specific Python suite at
`fd5aadef5d766f45da92ee7fbe90dcb5b36b9b68`. All original assertions passed while
these inputs and results were captured. Whole-file fixtures strengthen the
previous metadata substring assertions. The host contracts retain all original
identity, mode, timestamp, open-descriptor, mutation-witness and artifact checks.

| Previous check | External recipe | Retained evidence |
| --- | --- | --- |
| complete: initial refresh | complete-1 | Independent roots, aliases, per-callee occurrence order, 80 extra functions, stale/empty lists, raw docs/notes, replaced inode, mode, old descriptor |
| complete: repeated refresh | complete-2 | Exact bytes, inode, mode and nanosecond mtime preserved |
| complete: removed caller | complete-3 | Updated defining declaration, stable remaining ordinals |
| profiles | profiles-1 | Named profile uses cc.defines; differing build definitions and inactive callers preserved |
| missing import | missing-1, missing-2 | Saved callers, raw formatting success, exact notice, repeat identity/mtime |
| unresolved body | body-1, body-2 | Saved callers, raw formatting success, exact notice, repeat identity/mtime |
| explicit partial selection | partial-1 | Saved callers; unselected file bytes/identity/mode/mtime preserved |
| missing Clang | partial-2 | Empty tool PATH, unavailable CLANG, raw success and saved callers |
| excluded imported file | excluded-1 | Original CLI exclusion; saved callers; excluded source unchanged |
| external imported file | external-1 | Saved callers; external source unchanged |
| ordinary native headers | native-1 | Pid/getpid refresh; target dry-run and syntax-only observations; no compilation or linking |
| trusted named-null bridge | late-null-value-1 | Exact refreshed callers; source, mode and inode contracts |
| trusted byte-macro bridge | late-byte-snapshot-1 | Exact refreshed callers and native bridge formatting |
| trusted fixed native operands | late-fixed-operands-1 | Exact refreshed callers and preserved inactive metadata |
| ambiguous target | ambiguous-1 | Two frontend jobs supplied as external response data; one dry-run, saved callers |
| capability link exclusion | wide-integers-1 | C23 profile, optional i256 source; exactly one target dry-run, saved callers |
| publication: raw preparation | publication-1 | Explicit raw formatting preserves saved metadata |
| publication: metadata-only hard link | publication-2 | Exact failure diagnostic; all linked bytes/identity/mode/mtime unchanged |
| publication: single-link refresh | publication-3 | Successful refresh after removing alias |
| publication: unchanged hard link | publication-4 | No-change success preserves both aliases' bytes/identity/mode/mtime |
| same-size source mutation | freshness-1 | Mutation at syntax-only AST boundary fires; current source survives, saved callers and exact notice |

Additional review regressions create a new root, change the existing project
configuration, or create a previously absent configuration during native AST
checking. Existing source bytes remain unchanged before publication. Each
changed boundary preserves saved callers and reports skipped refresh. A
separate next-pass recipe includes the new root and verifies its call site is
then published on the defining declaration.
