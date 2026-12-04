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
| Language, source and supplied graphs | Queued |
| Utilities, diagnostics, configuration, inspect, hashing and JSON | Queued |
| Installed native CLI manifests and standalone recipes | Partial: enum payload type diagnostics below |
| Bundled headers, feature profiles and header partitions | Queued |
| Native C interop, numeric facts, libraries and ABI consumers | Queued |
| Runtime, ownership, processes, workers and staged publication | Queued |
| Self-host, version and incremental builds | Queued |
| Shared harnesses, build/support tools, editor checks and CI setup | Queued |

## Enum payload type diagnostics

Examined `test-native/enum-payload-type-diagnostics.tsv` on master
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
