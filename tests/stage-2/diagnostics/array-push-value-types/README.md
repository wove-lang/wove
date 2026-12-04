<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Exact pushed value types

Issue [#1856](https://github.com/wove-lang/wove/issues/1856) explains a retained
closed scalar mismatch at the exact value root of checked `[]:push` and
`[]:try-push`, including their existing receiver spellings. Reason54 is
`array_push_value_type_mismatch`, published as
`array.push_value_type_mismatch`. Source24 and the authored span stay intact.

Both kind261 and kind611 already retain the value directly in first and the
checked receiver in projection. The original primary, copied exact element
seed and captured unequal closed mismatch must agree with the receiver's
canonical element-slot code. Builtin slots retain their exact codes. This
indexed failure-only projection does not inspect the outcome again or walk
siblings, resolve names, allocate storage or add successful-path work. Both
formats share the ordinary owned two-type facts without invented binding,
declaration or ordinal evidence.

Shape, receiver ownership/mutability/overlapping loans, outcome and result
admission keep their priority. Later operand move/loan/type checks retain
their existing ordering. Native/nominal/owning values, other growth/count
operands and unproved whole results remain separate. The active-call-loan
controls distinguish a wrong scalar type from a valid scalar read under loan.

There are 56 programs: 33 improvements, 20 byte-exact rejecting controls and
three accepted controls. Eighteen cyclic formal mismatches cover every closed
scalar name as both expected and actual. Canonical and receiver forms of
both push kinds, both rejection-variant orders, local/literal values,
generic/imported origins, indexed/field receivers, metadata and physical
UTF8/CRLF exercise the retained boundary. The 125 CLI rows include paired
views, check/cc/bin publication controls and three strict sanitizer native
executions returning42. The 53 rejecting graphs preserve exact primaries,
contexts and absent provenance. The packet unit covers 19 owned-snapshot,
malformed-fact, namespace, stale-evidence and bounded-writer contexts.
Both new manifests were registered with their suite tags from creation.

The schema-qualified generic Source24 CLI audit finds two existing programs
containing push syntax; their actual failures are a different row initializer
and an incompatible owned move. Neither requires an expectation adoption.
The reviewed actuale08 parent is reused with explicit current IO/seed/cache/
module-constant/parser and test deltas; no old product is relabeled as whole
current master and no parent build is made solely for attribution.
