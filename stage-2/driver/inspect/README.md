<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Saved declaration queries

```sh
wovec inspect declaration [OPTIONS] FILE BYTE_OFFSET [ROOT]
```

This first slice of #1555 exposes authored declarations as JSON through the
installed compiler. `FILE` is a saved Wove file. `BYTE_OFFSET` is an unsigned,
zero-based UTF-8 byte position, not a character, line or UTF-16 position. Every
span is `[start, end)` in the original defining file. EOF selects no declaration.
The query returns the innermost active named `fn`, `struct`, `enum`, `type`,
`let` or `let-mut` containing the position. Metadata and disabled subtrees do
not introduce declarations. Position selection identifies declarations; resolving
a use-site to its definition is a subsequent slice.

Configured `entry.bin` and `entry.lib` roots come from the normal selected
profile, including profile inheritance and environment expansion in source
paths. Their output paths are irrelevant. The optional `ROOT` replaces that
inventory. Without configured entries, the queried file is the sole root.
`--profile NAME`, `--define NAME[=VALUE]` and `--clear-defines` use the normal
profile and `cc.defines` resolution. A definition with `=0` is still present.
Inspect accepts no native build flags and never invokes Clang, compiles native
code, changes source metadata, or creates a persistent index.

The version-1 response contains the canonical defining path, snapshot-local file
and declaration row identities, kind, name and original spans. `authored_contract`
contains original signature/type/initializer fragments, with function bodies
omitted. `documentation` includes original metadata and decoded `text` when a
string is available. `expectations` reuses the established provenance collector:
`value` is decoded, `source` is the original token, and both link and attachment
spans are retained. Test links describe authored expectations, not measured
coverage. Generic contracts retain their authored definition; no specialization
identity or resolved type is claimed.

`complete` describes this authored declaration query and its selected source
graph. Semantic type/ownership/body analysis is explicitly `not_analyzed`, with
`resolved_signature:null`. Existing body errors are not checked by this slice.
References, callers and callees are subsequent queries under #1555; this response
contains no reference inventory. Target facts are `unavailable`, with
`configuration.target:null`. A target-dependent cfg decision reports diagnostic
100 and never silently excludes code or launches a native probe. Both user and
bundled bridges retain the normal trusted-contract policy.

`snapshot` is a BLAKE2b-256 digest encoded as 43 Base62 digits. It includes exact
loaded source bytes and canonical paths (including bundled providers), ordered
roots, project config, effective frontend options and selected profile. The
options and defines strings contain NUL-separated normal driver arguments. A
snapshot describes only that request's captured graph; file/node identities are
not stable across edits. Every request reloads saved bytes and checks loaded
source/config snapshots before rendering. Results are ordered deterministically.
There is no cross-worktree cache or unsaved-buffer support.

`complete` or `not_found` has exit status 0. `partial` preserves an inspectable
declaration alongside graph diagnostics; `unavailable` means admission,
selection or graph membership blocked the query. These and `stale` return 1.
A response exceeding 4 MiB is replaced by a small `truncated` result with
`complete:false`, rather than malformed JSON or a successful empty inventory.
Invalid invocations/configuration use the existing stderr diagnostics. Output
write failures return 2. A missing declaration is `null`, never an invented
empty reference list.

## Minimal agent workflow

Create a saved example whose name starts at byte 17:

```sh
printf '(module demo (fn answer (params) (returns i32) (body (return 42i32))))\n' > demo.wove
wovec inspect declaration demo.wove 17 demo.wove
```

Read `declaration.name`, `authored_contract`, `documentation`, `expectations`,
`status` and `semantic_status`. Edit the saved declaration, then run the same
query again. For example, change `42i32` to `43i32` while keeping the name in place;
`snapshot` changes even when the name span is unchanged. Recompute the byte
position when editing earlier bytes. Follow authored links as evidence to check.
Use the normal compiler checks for type/ownership/body validation; this first
query does not replace them.

Run `make test-native-inspect` to exercise the interface with the final compiler.
The harness installs a failing Clang trap and covers Unicode byte positions,
same-spelled declarations, nested locals, aliases, generic contracts, profile/cfg
selection, edited sources, unrelated graph failures and bounded output.
