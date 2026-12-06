<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Duplicate struct field initializer diagnostics

Reason 61, `struct.duplicate_field_initializer`, belongs to the existing
constructor field equality guard. It retains Source33 and the later authored
field-token span. The already-known earlier initializer supplies a checked
whole-form location in the constructor's file, including imported generic
factories and typed constant tables. JSON and human text identify the field
and its first initializer. Unavailable optional provenance is omitted.

The 53 paired programs cover 26 improvements, 19 exact rejecting controls and
eight accepts. They cover first/later/interleaved/triple repeats, nested and
returned constructors, generic functions and structs, imported aliases and
factories, two layout providers, metadata, long names and real UTF8/CRLF.
Existing project-native records retain their normal admitted contract. Earlier
shape, unknown-field, required-field, type, resolution and result checks keep
their precedence; duplicate rejection does not evaluate later values. Separate
field declarations use reason 64, enum declarations use reason 65, and integer
matches retain generic33.

The native manifest contains 118 JSON/human, check/build, poisoned-output and
strict accepted-native rows. The graph manifest contains 45 rejects with
independently checked reason and original constructor locations. The packet
unit covers 23 valid/malformed contexts, owned field snapshots, prior-site and
same-file guards, stale or clipped evidence, unavailable excerpts, warning,
argv and code overlap, and exact/short/zero bounded writes and stacks.
No successful-path walk, layout-provider provenance, resolver search, native
admission or compatibility check is introduced.
