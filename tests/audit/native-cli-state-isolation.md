<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native CLI state isolation and remaining setup aliases

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Continue the
matching-build inventory after PRs #1960, #1969 and #1975. This pass examines
fifteen additional root runtime rows, seven retained mutable rows, and the
complete dependency-recovery consumer. It does not complete the wider root
manifest or the Native CLI job audit.

Within each of these six groups, input names/bytes, public argv, standards,
flags, target, inventory and compile expectations are identical:

- `fcntl-darwin-timed-posix/ofd`: preserve both timeout, unlock, subsequent
  acquisition and descriptor-close contracts. Authored Wove explicitly unlocks
  the two open descriptions; every execution remains a separate process.
- `fcntl-darwin-filesec-owner/group/mode`: retain each get/set/unset operation,
  missing-property errno and output-preservation check on local owned values.
- `fcntl-glibc-name-to-handle-at/open-by-handle-at`: keep both authored Linux
  handle/tail/error paths and their distinct results. The Darwin run exercises
  their existing non-Linux fallback, without claiming Linux native execution.
- `fcntl-darwin-filesec-get-acl/set-acl/mark-acl`: preserve empty/removed states,
  ownership, copied ACL lifetime and property-marker transitions.
- `fcntl-darwin-attribution-invalid/file`: preserve invalid-descriptor and
  native-control query results, errno and every compared record field.
- `fcntl-darwin-getlkpid/getsigsinfo/addfilesuppl`: share only these three
  non-writing request vectors, preserving the child-process lock/pid check,
  executable signature query and failed supplemental-signature descriptor.

The existing `runs` phases keep all fifteen original argv vectors, labels,
statuses and streams, with one build per group. All thirty original/revised
executions leave workspace entry identities, modes and opaque bytes unchanged.
Authored platform guards, all fixture source and native resource cleanup remain
unchanged. No native compatibility is reconstructed from C/header source.

Both selected runs pass using the unchanged stock runner and the genuine
existing final producer `6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, SHA-256
`9d1d17e5409a55506d4e3c83058c793273960244ef99608dc9ecaae1f7f6546e`.
Both use identical public flags, toolchain and observer with fresh projects.
Keep that producer attribution; no current-master compiler equivalence or
rebuild is claimed.

| Work for the fifteen selected vectors | Before | After |
| --- | ---: | ---: |
| Public builds / project setups | 15 | 6 |
| Installed compiler copies | 1 | 1 |
| Clang target observations | 15 | 6 |
| Clang syntax/AST observations | 13 | 5 |
| Native object compiles | 104 | 40 |
| Native links | 15 | 6 |
| Program executions | 15 | 15 |
| Wall seconds | 15.16 | 6.73 |
| Runner + waited-child CPU seconds | 19.98 | 8.15 |

Keep seven other rows isolated: preallocate, log2phys, log2phys-ext, rdadvise,
speculative-read, punchhole and trim-active-file. Six executions change the
sample's bytes. Preallocation preserves visible bytes but can change native
allocation state; byte equality cannot prove that sharing its filesystem state
preserves the original contract. All seven original rows remain byte-identical.
One retained stock observation passes: seven builds/projects/executions, one
install, 85 Clang calls (7 target, 7 syntax/AST, 64 objects, 7 links), 8.00 seconds
wall and 11.77 seconds CPU. There is no before/after pair or speedup claim for
these unchanged rows.

`dependency-recovery.tsv` loses three complete Linux-guarded aliases:
`bundled-moved-cc-json` → `bundled-moved-json`,
`bundled-moved-cc-human` → `bundled-moved-human`, and
`bundled-unused-native-bin-human` → `bundled-unused-native-cc-human`.
Materialized inputs, argv, status, target, preservation and complete phase
objects match, including exact human/JSON stderr strings. JSON object key order
is immaterial to the existing runner. Keep all distinct bundled/project/nested
origins, sibling recovery, ownership, native-build failures and selector errors.

Both complete stock manifest invocations pass on Darwin: 34 → 31 declared rows,
with ten active compiler/project setups, one install, one native execution and
23 Clang calls unchanged (10 target, 7 syntax/AST, 5 objects, 1 link). Linux-only
rows fall from 24 to 21 by complete contract equality; no Linux execution is
claimed. Wall is 3.37 → 2.59 seconds and CPU 2.52 → 2.40 seconds. No observed
launch saving on Darwin is attributed to this guarded cleanup.

The original inventory's 29 matching Native CLI setup groups now have explicit
dispositions across these records. Six potential repeat builds are retained
for independent mutable native fixture state. This is a bounded candidate
inventory, not an audit of every row or every standalone recipe. The 22 matching
groups in other CI jobs and wider repository families remain queued. Costs are
single comparable observations, without a statistical speedup estimate or a
claim to fix the entire Native CLI regression. No new runner, framework,
foreign-source parser, compiler implementation or fixture source is added.
