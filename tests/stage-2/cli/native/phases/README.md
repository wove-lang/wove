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
