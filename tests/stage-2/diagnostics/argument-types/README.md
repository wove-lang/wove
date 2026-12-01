<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Exact scalar argument diagnostics

The 39 boundary programs were frozen against the completed canonical-array
compiler at source `833d8d51`, whose production code is identical to producer
`29bf3796`. Thirteen argument-root mismatches gain the dedicated explanation;
26 exclusion/success controls retain the original JSON and human bytes.
Expected types, parameter ordinals and defining annotations come from the
authored signatures; original code-24 primary spans come from that baseline.

The public native manifest has 129 cases: paired JSON/human checks, selected
cc/bin publication-protection checks, a successful scalar-parameter program
that returns 42, a three-file imported caller/aliased callee with metadata and
UTF-8/CRLF defining source, and an 18-pair matrix covering every builtin scalar
as both expected and actual. The added cases also freeze the original primary
against the same producer before comparing the new explanation.

The separate `../argument_types.wove` utility checks owned snapshots after
all original paths and source buffers are overwritten and released. It covers
all 18 canonical names, optional unavailable/invalid evidence, parameter-only
source, a foreign-file parameter, invalid required facts, a plain code-24
record, exact/one-byte-short output, short nesting capacity, and 8192-byte
called/parameter names. Both presentations consume the same prepared packet.

The existing consumer audit recursively inspected TSV JSON columns and
JSON/JSONC objects. Among ordinary code-24 CLI assertions, only the checked
`int256/unavailable.tsv` scalar mismatch changes. Header/profile contracts
remain outside this slice: native callees have no Wove body, nominal types
have no builtin name key, and existing ownership reasons bypass capture.
These source-contract checks do not claim native execution on another host.
