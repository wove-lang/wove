<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# First missing enum variant diagnostics

Reason 60, `match.missing_enum_case`, belongs only to the resolved-enum half
of the existing failed final coverage check. It retains Source78 and the
original whole-match byte span. A failure-only declaration-order walk captures
one verified first missing variant and its original defining file/span before
seen storage expires. JSON and human text identify that singular variant and
the exact known missing count, without implying a complete name list.

The 53 paired programs cover 27 improvements, 18 exact rejecting controls and
eight accepts. Statement/value forms, unordered and multiple missing cases,
unit/payload/owning enums, a real underscore variant, generic function contexts
and enum-typed specializations, imported aliases, two same-spelled enum providers,
metadata and real UTF8/CRLF preserve their actual origins. Integer fallback,
unresolved subjects, early no-arm value matches, empty declarations, malformed
arms/binders, ownership, duplicate and result checks keep their precedence.

The native manifest contains 124 JSON/human, check/cc/bin, poisoned-output and
strict accepted-native rows. The graph manifest contains 45 rejects with
independently authored reason and exact original variant locations. The packet
unit covers 21 valid/malformed contexts, counts including the largest fixed
value, foreign-file owned snapshots, unavailable excerpts, stale related-source
identity, warning/argv/code overlap and exact/short/zero bounded writes/stacks.
No match policy, resolver, successful-path scan or variable-sized name transport
is introduced. Optional unavailable provenance is omitted.
