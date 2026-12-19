<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Owned formatter failure diagnostics

Part of #3059 under #826 and the real AoC feedback in #3057.

The array update deliberately conflicts with its earlier receiver loan.
`check` and `format`, in JSON and human modes, must retain the same original
code, primary span, loan evidence and supported separate-operation help.
The condition mismatch also retains its expected/actual builtin types; the
unknown operation protects the formatter's already-supported explanation.
These exact diagnostic snapshots are public presentation contracts.

Cross-file argument mismatch cases preserve the caller primary and provider
parameter evidence under both selected-file orders, in JSON and human modes.
The shared reporter always receives graph file zero's path, independently of
the file that owns the primary failure.

Part of #3065, nominal return and assignment mismatches retain the same owned
expected/actual type pair through `check` and `format`. Imported canonical names
and both selected-file orders protect primary and related file identities.
Homonymous declarations whose bounded display names cannot distinguish their
identities keep the honest fallback; capture validation remains strict.

`clean.wove` is valid and deliberately unformatted. Selecting it before the
rejected file must preserve every selected file, its inode/mode/mtime and
previously open descriptors. Existing output bytes and temporary-publication
exclusions remain protected. The precomputed-RHS control formats, builds and
executes with its original mutation result; no accepted ownership rule changes.

The existing canonical/caller suites retain true incomplete-fact, inactive
source, changed-input, native-witness and successful publication controls.
Unclassified producer failures remain separate work under #3057; this unit
forwards only a real retained owned source cause.

The operator-result cases preserve exact imported-template and native fixed-argument
JSON and human diagnostics. Result compatibility still rejects before operand
arity or lookup. A u32 operation returned as u64 can be repaired by choosing the
u64 operation or changing the declared return contract. Existing compact generic
fixtures cover callbacks, nested operations and a matching-width repair.
