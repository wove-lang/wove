<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary declaration diagnostics

Issue [#1412](https://github.com/wove-lang/wove/issues/1412) explains only
ordinary top-level Wove declaration conflicts already established by
`collect_definition`. The actual public rejection is Source 30, before
scalar duplicate checks return Source 33. The implementation preserves that
code, repeated-name primary span, acceptance, and rejection order.

Reason 30, `duplicate_wove_declaration`, was reserved before allocation.
It is a separate domain from public error codes. Its closed kind identifies
the namespace: 1 function, 2 type, 3 value. Types include structs, enums and
callable aliases. An existing lookup already matched the exact name in the
same file and namespace; only that ordinary definition branch captures the
earlier name's authored file/span. Import and bridge collisions sharing code
30, and parameter/field/local/export conflicts sharing code 33, remain
separate contracts. No source-path or bundled-header exemption is added.

The owned packet prepares `duplicate function/type/value declaration 'name'`
and public reason `declaration.duplicate`. JSON adds the exact available
`name`, `declaration_kind`, and related original-name location. Both formats
label it `original declaration is here`. The renderers never parse source,
resolve names, or search for the first declaration. There is no proposed
deletion, rename patch, or other guessed repair. Missing/invalid checked kind
facts retain the generic standalone packet. Invalid optional original
evidence is omitted; a known path can remain when its source is unavailable.

The independent baseline comes from merged parent
`5f79a95cb418ff4053f78182967a1853fe8c7e43`, whose tree exactly matches the
retained authored producer `26f92b1e`. It contains 51 programs in both output
modes: 34 targeted programs (35 conflicts) and 17 controls, including seven
accepted programs. Cases cover generic declarations, callable aliases,
intervening same-spelled names in different namespaces, selected groups,
64-binding workspace growth, imported providers, two-provider recovery,
UTF-8/physical CRLF, 4096-byte names, legal selection/shadowing, and earlier
lexical or malformed-declaration controls.

The public manifest has 116 rows: 102 paired check outcomes, eight separately
frozen cc/bin failure variants protecting previous outputs, and six native
programs returning 42. Twelve graph cases assert original primary positions,
captured namespace and original definition, with import-collision controls.
The existing callable-alias duplicate is the only affected public JSON
expectation. Five other existing CLI assertions sharing codes 30/33 retain
their full output. All 229 parseable JSON/JSONC files were inspected: six
library export/private-symbol assertions remain unchanged, and five
malformed fixtures are untouched. Numeric source/graph protocols retain
their shape; the opt-in probe adds kind only for captured reason 30.

Nineteen packet scenarios overwrite and release caller/provider path and
source buffers before JSON and human rendering. They cover all three kinds,
plain 30/33 fallback, missing/invalid kind, unavailable primary/original
source, absent paths/files, invalid original spans, quoted text and long
names. Exact-capacity and one-byte-short JSON buffers include the retained
name and original declaration.

Representation costs are explicit: each transient `GraphRead`, `FileRead`
and `GraphResult` adds a 16-byte logical conflict record; `DiagnosticContext`
adds one u32 kind; `DiagnosticDescription` adds two text ranges. Containing
records inherit these costs. Scanner tokens, lexical `SourceFailure`,
`GraphBinding` and lookup caches stay the same size. Existing integer type
remains at Context field 5 and declaration kind is appended at field 6.
Owned text capacity counts the name in both message and prepared field.
