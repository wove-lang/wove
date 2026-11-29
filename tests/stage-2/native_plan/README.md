<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Checked native dependency planning

`WOVE_NATIVE_PLAN=1` inventories an already checked disk graph. It does not
select an emitter, relax split eligibility, or certify a bridge. The existing
driver hook runs when graph emission is prepared; native-free check-only
fast paths do not enter it. Normal
builds perform no catalogue or unit-set work. The existing diagnostic hook
runs when the driver prepares graph emission; native-free fast paths do not
enter it.

The owned catalogue retains each body assignment, checked native use,
original use and declaration spans, and exact native spelling. Type keys
refer to checked layout rows; operation, field, owner, helper and header keys
refer to flattened defining nodes. Imported aliases and fingerprints are not
identity keys. The catalogue is measured and allocated exactly before it is
filled. Its completion flag means enumeration completed, not that native
operations can safely move to another C context.

The unit planner derives one ordered set per assigned unit from that
catalogue. It deduplicates only an equal dependency kind and exact checked
key. Every `unit-<kind>` row retains the first use span and the original
definition span. The existing `body`, per-body dependency, disposition and
`unit` rows remain available. `unit-dependencies` gives distinct requirements
and retained-body count. `unit-source-bytes` is the sum of Wove source-body
bytes, an estimate for balance rather than generated C size or compile time.

Requirements cover native scalar and record layouts, nested fields and
owners, destructor and snapshot releases, C call/value/macro targets,
addresses, adapters, variadic calls and hidden fixed formals. Private record
snapshot native types and fields, and record-input mapping fields, are
included even when those C names do not appear as Wove value types. Each
requirement carries its declaring header. `original-context` records the
staged serial C input spelling; `pending-context` explicitly records that no
native input has been staged for a check-only graph.

A `candidate` body is only a candidate for a future Clang certificate.
Header-local storage, macro expansion, native linkage (including assembler
labels), layout/qualifiers and root-sensitive operations such as
`__BASE_FILE__` must still be observed in the effective original native
context. The planner neither guesses these properties from header text nor
replaces the native operation with a guessed C name. Adapter, variadic,
address and ownership retention remains conservative. A later certificate
must account for the full per-unit closure and the original context before
any wider production eligibility change.

`make test-native-dependency-plan` checks real calls and native linkage,
original spans, retained reasons, independent per-unit set derivation,
repeatability and unchanged ordinary build behavior. Fixture files use
ordinary literal names and regular files.
