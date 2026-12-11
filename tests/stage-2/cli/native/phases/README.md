<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compile and run contracts

The TSV diagnostic column normally compares complete JSON records. Dedicated
diagnostic fixtures retain that exact mode and exact human snapshots.

A feature rejection case can explicitly use `{"count":1,"checks":[...]}` instead.
`count` is the exact positive number of LF-terminated NDJSON records. `checks`
uses the existing generic JSON-pointer assertions from
`tests/support/json_assertions.py` against the ordered record list. For example,
`{"pointer":"/0/code","equals":24}` checks the first code, and
`{"pointer":"/0","not_contains":"severity"}` retains its error namespace.
Assert the exact `/0/location` object, including source kind, file and primary
start/end. An `equals` value can contain the existing `offset` byte anchors;
their nonempty needles must occur exactly once in the staged input. Anchors
resolve before invocation. Related locations cannot satisfy primary assertions.

Only fields outside the declared checks may vary. Compiler status and stdout,
record count/framing, optional exact stderr bytes, artifacts, input preservation
and run phases keep their usual checks. Before migrating a feature case, retain
its meaningful exact diagnostic evidence in the dedicated diagnostic suite.
The expression-receiver `reject-unknown`, literal-receivers `unknown` and
place-set `expression` rows opt in; their original complete packets remain in
`unknown-numeric-operation-diagnostics.tsv`. The last case protects statement-only
`.set` being rejected as a value. Conversion-warning fixtures remain exact.

`diagnostics.py` uses synthetic JSON and opaque staged bytes to protect these
runner contracts, including the wrong-primary/related-location regex trap.
`check.py` separately protects execution phase labels and fresh-process isolation.

Each `run` or `runs` entry can declare an `environment` object using the same
transport as `compile`: string values override inherited variables, `null` unsets
a variable, and `{"hex":"..."}` supplies raw bytes. Strings expand `{workspace}`
to the current isolated working directory. Every child inherits the runner's
environment independently; compile overrides and earlier runs do not affect it.
The phase controls exercise real children to check inheritance, unset and empty
values, raw bytes, workspace expansion and isolation from siblings and the parent.

## Source-tree inputs

Explicit fixture file paths, hex bytes, hard links and symbolic links keep their
existing staging behavior. A dependency-bearing fixture can instead place this
opt-in descriptor under a workspace-relative destination in its input map:

```json
{"stage-2":{"tree":"../../../../../stage-2","suffixes":[".wove"],"max_files":2048,"max_bytes":33554432}}
```

`tree` is relative to the manifest directory. Literal `suffixes` select regular
source files recursively; the runner does not interpret their language or find
imports. Both positive budgets are required. The selected tree must fit before
any inputs are written, and an empty selection is an error. Future matching
source files inside the declared tree are included without editing the map.

The destination must be a new directory inside the workspace and must not
overlap another input destination. Source and destination trees cannot overlap.
Symlinks in the source-root spelling or inside a source tree are rejected. `.git`, `build`,
`.wovec-cache` and `__pycache__` trees are excluded and cannot be source roots.
Selected file bytes and permission modes, and containing directory modes, are
preserved; source inputs are left intact. Non-source fixtures such as native
headers remain explicit entries.

The three verified-read cases stage the declared compiler source boundary this
way while retaining their exact flags, verified-read checks and native results.
`tests/support/native/staging_test.py` protects the generic filesystem contract,
including ordinary added dependencies, boundaries, budgets and explicit inputs.

Query phases snapshot expanded staged file paths, so existing byte anchors and
individual-file preservation assertions also work with tree inputs. The aliased
Wove import case uses a tree input with its original checked-function and caller
queries and native result.
