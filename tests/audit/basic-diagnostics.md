<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Basic diagnostic groups

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined these
six native CLI groups on master `f479bc1ee248eed03be681a484aa4d899f28ba35`.
Only remove rows whose complete input, argv, status, diagnostic, native,
publication and phase fields exactly duplicate a retained row. All surviving
rows remain byte-identical; no fixture program or runner changes.

| Group | Removed | Retained contracts |
| --- | ---: | --- |
| `diagnostics.tsv` | 2 | JSON/human formatting, wide/combining spans, batch/profile behavior, argv/config/parse/type errors and build rejection |
| `ownership-diagnostics.tsv` | 4 | Moves, named/mutable loans, unfilled values, imported/generic origins, check/build rejection and two accepted native lifetime controls |
| `immutable-diagnostics.tsv` | 4 | Local/imported/shadow/view diagnostics, declaration-kind and right-hand-side precedence, check/build rejection and native mutable update |
| `arity-diagnostics.tsv` | 6 | Missing/excess/zero arguments, aliases/generics/metadata, result-type precedence, unknown/variadic controls, check/build rejection and native valid calls |
| `return-diagnostics.tsv` | 4 | Missing/unexpected/extra/type errors, metadata/CRLF/import/recovery/precedence, check/build rejection and two accepted native returns |
| `unresolved-diagnostics.tsv` | 6 | Value/scope/name-category/worker/variant controls, Unicode/CRLF/import/generic spans, check/build rejection and two accepted native scope/call controls |

The removed labels describe retired command aliases. Their commands are now
identical to retained checks; the remaining build-path cases use different argv.
Exact human/JSON output checks remain because rendering and diagnostic transport
are the contract. Every native exit-42 proof and input/publication check remains.

## Cost observations

One full stock-consumer run per group before and after, using the same genuine
final release `0.0.261204.0956-22e5c0a`, Apple Clang 21.0.0 and shared Clang
observer. Its Stage 1/Stage 2/runtime input trees match the examined master.
Keep authored flags/jobs unchanged; each case uses a fresh directory without
reused project cache. CPU includes the runner and waited children. These are
observations from one pair, not a statistical speedup estimate.

| Group | Compiler calls | Clang calls | Wall seconds | User + system CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| Diagnostics | 21 → 19 | 15 → 13 | 2.38 → 2.47 | 1.51 → 1.44 |
| Ownership | 24 → 20 | 30 → 26 | 7.89 → 4.83 | 4.53 → 3.47 |
| Immutable bindings | 28 → 24 | 31 → 27 | 6.13 → 5.36 | 3.98 → 3.39 |
| Call arity | 30 → 24 | 34 → 28 | 8.18 → 5.54 | 4.77 → 3.50 |
| Returns | 50 → 46 | 56 → 52 | 18.19 → 11.85 | 8.48 → 6.73 |
| Unresolved values | 54 → 48 | 60 → 54 | 14.05 → 10.42 | 7.56 → 6.59 |
| Total | 207 → 181 | 226 → 200 | 56.83 → 40.48 | 30.83 → 25.13 |

All twelve full group runs passed. Isolated case setups fall from 207 to 181;
installed compiler copies remain one per group. Eight native program runs,
eight native object compiles and eight links remain on both sides. The
deterministic benefit is 26 fewer compiler launches, native target observations
and isolated setups, without dropping a distinct diagnostic or native proof.
