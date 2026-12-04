<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Record and string consumer build reuse

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `cases.tsv` manifests under `tests/stage-2/cli/native/record-loans`,
`record-inputs`, `record-snapshots`, `cstr-offsets` and `terminated-arrays` at
`5f0593f1e87a4c8cf10acb3fc1faa539ab37b686`.

Reuse one publication for each of five groups with identical materialized input
bytes, compiler argv, output target and build expectations. Keep the first row's
existing run and move the remaining runtime vectors into the runner's existing
`phases.runs` list. Each extra vector retains its original label, argv, exit and
exact stderr, including authored trap spans. All other rows remain byte-identical.
No runtime vector, fixture source, compiler flag, runner or product code changes.

The retained contracts are:

| Consumer | Shared build and runtime coverage | Other retained coverage |
| --- | --- | --- |
| `record-loans` | `unaligned-record-rows` plus nine invalid record, string, table, extent, alignment and index vectors | Real libc group lookup and all three named-loan rejections |
| `record-inputs` | `bounded-fields` plus byte and record subrange failures; rewritten request fields are restored | Library validation and both ownership rejections |
| `record-snapshots` | `extended-c-record-snapshots` plus returned/loaned short and unterminated records; copying, reuse, optional results, errno and reader lifetime remain exercised | Both independent snapshot programs |
| `cstr-offsets` | `after-input` plus before-input, foreign-pointer and missing-pointer traps | Both independent positive programs and the unchecked rejection |
| `terminated-arrays` | `after-input` plus before-input, foreign/misaligned/unwritten pointers and embedded-zero traps | The independent positive program and unchecked rejection |

Every vector still launches a fresh process, so native globals and owned reader
state start afresh. The authored Wove selectors use local buffers, argument counts
and owned native readers; they supply no persistent file path to these shared
vectors. Opaque workspace snapshots around all 35 original and all 35 grouped
executions preserve every observed path's bytes, mode and identity. Native source
was not parsed to infer compatibility. Distinct programs, build flags, ownership
checks and strict native warning settings remain separate.

Both complete five-consumer passes succeeded on Darwin arm64 using the same
genuine final compiler `wovec 0.0.261204.2109-ef43cca`, produced from
`ef43ccabfe5e3912f2b27f11ec6840e24e984d40`, with SHA-256
`5cbf2f0280b6e2bb60a4504552d8e796aff19ba68af1721ac5eb0eddf2379451`.
This existing normal release product includes the reviewed native include repair;
it was not rebuilt for this audit. Its actual source is retained rather than
attributed to the publication base. An earlier baseline with the prior compiler
stopped at the known duplicate-header failure before any edit and is excluded
from this pair. No Linux native execution is claimed.

The pair uses the same Apple Clang, transparent native-tool observer, stock
consumer, program flags and jobs. Each compiler invocation starts with a fresh
isolated project; only the described runtime vectors share their publication.
There is no reused project cache between measurements.

| Complete consumer | Compiler / project setups before → after | Program executions | Clang before → after | Wall seconds before → after | CPU seconds before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| `record-loans` | 14 → 5 | 11 → 11 | 72 → 18 | 12.95 → 3.91 | 9.13 → 2.47 |
| `record-inputs` | 6 → 4 | 4 → 4 | 24 → 14 | 4.74 → 2.11 | 2.95 → 1.65 |
| `record-snapshots` | 7 → 3 | 7 → 7 | 30 → 14 | 5.92 → 3.44 | 4.12 → 2.02 |
| `cstr-offsets` | 7 → 4 | 6 → 6 | 31 → 19 | 4.86 → 3.55 | 3.82 → 2.80 |
| `terminated-arrays` | 8 → 3 | 7 → 7 | 37 → 12 | 8.44 → 2.38 | 4.78 → 1.60 |
| Total | 42 → 19 | 35 → 35 | 194 → 77 | 36.91 → 15.38 | 24.79 → 10.55 |

Target observations fall from 42 to 19, syntax/AST observations from 29 to 13,
object compiles from 88 to 33 and links from 35 to 12. Installed compiler copies
remain five. These launch counts describe the measured work, not new test
expectations. Timings are one observed pair, not a statistical speedup estimate.
This completes these five consumers, not the remaining native interop inventory
or repository audit.
