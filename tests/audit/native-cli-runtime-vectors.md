<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native CLI shared runtime-vector builds

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). This is a
partial audit of twelve rows in `cli/native/cases.tsv` on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`. The wider root manifest remains
queued. Four groups materialize identical filenames/bytes, public build argv,
standards, flags, target, inventory and compile expectations within each group:

- `exact-void-byte-views-short/long` keep both fixed-extent borrow failures,
  their exact byte spans and runtime streams.
- `bounded-void-byte-views-write-extent/read-extent/product-overflow` keep all
  three distinct C byte-extent guards, C17 and strict warning flags.
- `bundled-fenv-rounding/exceptions/environment` keep every original mode,
  native constant comparison, rounding/exception/environment operation and
  result. Authored Wove saves and restores the process floating-point state.
- `fcntl-darwin-filesec-get-uuid/set-uuid/get-grpuuid/set-grpuuid` keep UUID and
  group UUID reads/writes, missing-property errors, errno, unchanged output
  buffers, independent property values and owned security allocations.

Keep one build per group and express the other vectors with existing `runs`
phases. All twelve labels, argv, statuses, streams and source spans remain.
Each vector runs in a separate process, preserving process-local state isolation.
Authored Wove uses local byte buffers, floating-point state or allocated file
security values; these selected rows do not operate on a persistent test file.
All twelve original and twelve revised runs additionally leave their complete
workspace entry identities, modes and opaque bytes unchanged. No C/header
source is parsed and no native compatibility is inferred. Existing publication
and complete module-inventory checks remain in the stock runner.

Both selected runs pass on Darwin using the same existing final compiler from
producer `6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, SHA-256
`9d1d17e5409a55506d4e3c83058c793273960244ef99608dc9ecaae1f7f6546e`.
Keep its genuine source attribution; no current-master equivalence or compiler
rebuild is claimed. Both sides use identical public flags, toolchain and native
observer with fresh isolated projects. Authored platform guards and fallback
branches remain byte-identical; Linux native execution is not claimed.

| Work for the selected rows | Before | After |
| --- | ---: | ---: |
| Public builds / project setups | 12 | 4 |
| Installed compiler copies | 1 | 1 |
| Clang target observations | 12 | 4 |
| Clang syntax/AST observations | 7 | 2 |
| Native object compiles | 62 | 19 |
| Native links | 12 | 4 |
| Program executions | 12 | 12 |
| Wall seconds | 13.69 | 3.28 |
| Runner + waited-child CPU seconds | 12.31 | 3.64 |

The original and revised commands are observed directly rather than inferred
from progress-output timing. These are single comparable observations, without
a statistical speedup claim or a claim to fix the full Native CLI regression.
All unrelated manifest rows remain byte-identical. No runner, framework,
compiler implementation or fixture source changes are needed.
