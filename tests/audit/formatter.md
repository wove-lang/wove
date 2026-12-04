<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Retained formatter contracts and observed costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete raw installed-formatter recipe and caller-refresh host manifest on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`. Both groups are retained unchanged;
the audit has no deletion quota.

Exact formatted bytes, diagnostics and complete streams are the public formatter
contract. The raw recipe also distinguishes replacement from truncation through
an open old descriptor, preserves modes, skips replacing already clean files,
follows symbolic links without replacing the link, and refuses changed
hard-linked targets through either alias. Parse/metadata/encoding/path failures
must preserve bytes and native file identity. Exact equality is appropriate for
these authored serialization and preservation guarantees.

The growth fixture independently constructs raw and formatted nesting. Its
`ulimit -f 1` fault is guarded by expected output larger than 4096 bytes; the
write fails after a partial private-stage write without replacing the source.
The unrestricted twin must produce complete expected output. The long option-like
filename is derived from the host's actual NAME_MAX. Retain both boundary
controls, exact cleanup assertions and the empty-PATH/no-Clang installed test.
These are intentional fixture-owned faults and path contracts, rather than
private generated-size/name goldens.

All 27 caller-refresh recipes have distinct complete materialized contracts.
Comparison follows external file references to their bytes without parsing Wove
or C. Keep initial complete refresh, idempotence, selective refresh, profiles,
incomplete body/project, partial/excluded/external roots, native and ambiguous
contexts, wide integer facts, late null/snapshot/fixed operands, publication and
freshness guards, and roots/configuration appearing or changing during an AST
query. Exact caller annotations, modes, inode changes, open-reader behavior,
no-cache/no-stage cleanup and absence of work after freshness failure remain.
The generic host runner and native query journal checks are unchanged.

Both complete groups pass using the existing genuine final compiler from
actual producer `6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, retaining its
candidate-source attribution. No compiler or fixture is built. Each consumer
relocates the real executable once. Costs use Apple Clang 21.0.0, original
flags and fresh isolated directories. The raw shell command count follows its
executed source and three-element rejection loop; host recipe commands and real
Clang argv are observed directly. CPU includes waited children.

| Work | Raw recipe | Caller refresh |
| --- | ---: | ---: |
| Format commands | 19 | 27 |
| Installed compiler copies | 1 | 1 |
| Case directory setups | One shell workspace | 27 |
| Real Clang target / syntax observations | Unavailable by fixture guard | 23 / 7 |
| Stock proxy journal observations | Not used | 12 |
| Object compiles / links / native program executions | 0 | 0 |
| Wall seconds | 1.62 | 7.53 |
| User + system CPU seconds | 0.68 | 3.60 |

These are one observed cost per unchanged group, rather than before/after pairs
or a speedup claim. Proxy journal observations cover configured observer cases;
they are separate from delegated real Clang calls and are not added to them.
