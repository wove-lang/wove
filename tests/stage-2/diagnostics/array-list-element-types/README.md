<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Exact direct fixed-list element types

Issue [#1845](https://github.com/wove-lang/wove/issues/1845) explains an existing
closed scalar mismatch at a direct value root of a checked function-body
`[]:new` fixed-list initializer. Reason 53 is
`array_list_element_type_mismatch`, published as
`array.list_element_type_mismatch`. Source24 and the authored span stay intact.

The failed node retains its direct parent. That completed kind-71 parent owns
its selected fixed layout and first-value link. Source preorder puts every
later direct value at or after that link; generic cloning rebases internal
parent/child/sibling links by a uniform delta and preserves the ordering.
The copied element seed and captured exact-node mismatch agree with the
selected layout's closed builtin slot code. These indexed retained facts
exclude heads/types before the first value and all nested descendants,
without a sibling scan, ordinal reconstruction, resolver or new storage.
Both output formats share the ordinary owned two-type facts and message.

The failure-only projection follows earlier contexts. Extent/layout, enclosing
result and list arity retain priority. Moves/loans and nested operator/call
failures keep their existing order. Repeat's reason52, runtime allocation
counts, native/nominal/owning elements and unproved whole results remain
separate. Module static initializers keep their existing consumer path.

There are 54 programs: 31 improvements, 20 byte-exact rejecting controls and
three accepted controls. Eighteen cyclic formal mismatches cover every closed
scalar name as both expected and actual in the second list position. First,
second and third literals, local values, generic/imported clones, nested lists,
metadata, UTF8/CRLF and active-call-loan ordering exercise the direct boundary.
The 121 CLI rows include paired JSON/human checks, check/cc/bin publication
controls and three strict sanitizer native executions returning42. The 51
rejecting graphs preserve exact primaries, contexts and absent provenance.
The shared packet unit covers 19 contexts, copied/overwritten owned snapshots,
arbitrary closed names, malformed facts, wrong codes/namespaces, stale counts
and provenance, and exact/short/zero bounded output and stack capacities.
Both new manifests were registered with their suite tags from creation.

The schema-qualified source audit finds 56 generic Source24 JSON records in
programs containing list syntax. Existing Wove tree transport narrows them to
11 exact direct-root candidates; ten native/nominal/callable/owning/static
controls retain their exact existing assertions under the candidate compiler.
Only the existing allocation-count fixed-list-u32 initializer JSON/human pair
and its context graph adopt53. No foreign source is parsed or compatibility
guessed. The reviewed actuale08 producer supplies the parent observations;
its compiler/providers/runtime equal actual4808, with only three test/doc
files and the later manual-trigger workflow differing from current66.

Selected ordinary and already-supported callable results now reuse the same
closed element mismatch at the original whole-call span. Stored/formal targets
and both inline completion routes retain their actual target and copied seed;
the selected nonowning fixed layout supplies the explicitly spelled element
contract. No sibling or caller-result inference supplies the expectation.
The call-result and result-before-argument goldens deliberately adopt this
reason; unresolved targets, matching-result arity/argument failures, nested
arguments, native/nominal results and count/owning-repeat priority remain exact
controls. New paired views cover each selected-target route, and focused
graphs retain absent binding/declaration evidence.
