<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Formatter layout contracts

Installed formatting enables all layout rules by default. Isolated rule fixtures
pass `--no-defaults` and explicitly select their rules; pre-existing exact-output
fixtures keep their original expectations. `defaults.jsonc` covers the default-on
output, the disabled baseline, profile inheritance and individual overrides.

`metadata.jsonc` covers `--metadata-lines`, profile inheritance, positive and
negative argv overrides, explicit false, idempotent file identity, invalid value
spans, and rejection outside `format`. `uses.jsonc` covers `--group-uses`, all
four option combinations, independent profile settings, and formatting after a
complete discovered caller refresh. The existing host runner stages and checks
each case, including complete bytes and preserved inputs on failure.

`functions.jsonc`, `bodies.jsonc` and `structs.jsonc` cover the independent
`--function-lines`, `--body-lines` and `--struct-lines` options, their profiles
and argv overrides, idempotent publication, invalid configuration spans, and
rejection outside `format`.

`bridge-body.jsonc` protects one line per member in C bridges and declaration
groups, including disabled groups. Its exact outputs cover the isolated
`bodyLines` rule, composition with default metadata layout, the disabled
baseline, opaque bridge-shaped metadata examples, and unchanged file identity
on a second format.

The TSV manifests reuse the source renderer probe and `check_streams.py` for
exact output, token/tree preservation, idempotence, and guarded short buffers.
Expected renderer bytes omit the installed command's terminal LF. The authored
Wove outputs cover nested/interleaved/trailing metadata, import order, group
boundaries, declaration containers, and opaque `use`-tagged metadata payloads.
Function, body and struct fixtures additionally protect declaration context,
loop bodies, empty forms, field order, unchanged type spelling, and composition
of all five options. Each option has its own short-buffer boundary case.

Run `make test-native-fmt-metadata-lines`, `make test-native-fmt-group-uses`,
`make test-native-fmt-function-lines`, `make test-native-fmt-body-lines`, or
`make test-native-fmt-struct-lines` for one option group. `make test-native-fmt`
includes all layout rules and the original tests.

`compact-types.tsv` protects exact prefix spelling, fixed array extents, compound
callable types, type receivers, preserved annotations and unchanged value borrows.
Its rewrite mode compares normalized Wove syntax and validates the rendered tree,
then checks idempotence and atomic writes at the output capacity boundary.
`compact-types.jsonc` covers the independent `--compact-types` option and profile
settings. Run `make test-native-fmt-compact-types` for this group.

`branch-lines.tsv` checks nested conditional arms, module initializers, unchanged
opaque examples and record fields, and a short arm-boundary buffer.
`branch-lines.jsonc` exercises `--branch-lines` and `format.branchLines`.

`expect-lines.tsv` checks expectation entry order, complete test/issue lists,
unrelated lookalike tags and bounded writes. `expect-lines.jsonc` covers the
independent `--expect-lines` option and `format.expectLines` profile setting.

`doc-strings.tsv` protects decoded doc text across both delimiters, escaping,
Unicode, empty strings, LF and CR, unchanged non-doc strings and short buffers.
`doc-strings.jsonc` covers `--doc-strings` and `format.docStrings` independently.

`condition-headers.tsv` protects condition-first headers, multiline predicate
compaction, metadata/operand identity, unchanged opaque forms and atomic writes.
`condition-headers.jsonc` covers the independent option and profile setting.

`function-headers.tsv` protects named Wove/native signatures, metadata before
names, multiline parameter types, reordered sections, marker functions, opaque
examples and atomic writes. `function-headers.jsonc` covers the independent
option and profile setting; default-on expectations use the compact signatures.

`defaults-combined.wove` protects exact default output and idempotence when all
layout rules compose: signature and condition movement, metadata, import groups,
struct fields, body and arm boundaries, expectation entries, type compaction and
documentation delimiters. Its expected output preserves decoded documentation.

Generic header cases retain the required generic opening in both Wove and native
functions. The accepted bundled native-loan fixture is checked before and after
isolated header formatting and default formatting.
