<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary direct call results at explicit return roots

Issue [#1685](https://github.com/wove-lang/wove/issues/1685) preserves the
expected and actual closed scalar result types at an existing direct-call
rejection. Source 24, the original whole-call primary and the existing
result-before-argument admission order stay unchanged. The shared return
projector publishes reason 34, `return.type_mismatch`, and the actual caller's
original builtin returns annotation where available. Its existing wording
states the required type without assuming a narrowing conversion is appropriate.
There is no new reason, renderer, help field or diagnostic schema.

The already selected function row supplies the actual result. The failed-path
helper requires an ordinary body-backed direct Wove call, its exact node and
statement, matching checked caller/callee result facts, and the normalized
explicit return operand. The node must be that statement's direct child; an
argument, operator, constructor, assignment, condition or value-if arm cannot
acquire this immediate-root proof. The separate #2248 capability described
below covers only direct call arms of an actually returned value-if. The existing return projector independently requires the
actual value root and confirms the caller result. No second resolver, type
inference, signature lookup or successful-path work is added.

Native, worker, indirect, entry and provenance-bearing contracts remain on
their existing paths. Nominal, owning and unknown scalar keys keep the generic
fallback. Earlier target, argument, metadata and ownership checks retain their
current order. A result mismatch still wins before later missing/extra,
unresolved or moved arguments, as it did before this diagnostic change.

The independent baseline starts at the completed constructor tip `65b6871`,
checked with the real normal producer `0.0.261202.2042-bc95589`. Private
functional evidence remains attributed to `0.0.261202.2112-d7a7718`.
Only the two new commits were transplanted onto the actual constructor merge
`b9e4723b`; their patches and all contract inputs were unchanged. The retained
`4fa80c4` functional compiler has identical compiler/runtime/provider/project
inputs to that actual parent and independently confirms the parent views.
Its real source/version is preserved rather than restamped as master.

The candidate's actual normal self-host producer is
`0.0.261202.2112-3ec155e`, built from the clean transplanted lower source.
Its three generated C products are identical, and normal smoke/check-only
checks pass. Parent, candidate, PR Zero and resulting-master CI evidence
retain their separate producer and phase attribution.

Forty-seven parent/new programs contain twenty adopted return-root mismatches
and twenty-seven unchanged cases, including five accepted programs. They cover
direct/formal, imported caller and callee, specialized caller and callee,
statement metadata, nested explicit returns, UTF-8/physical CRLF origins,
scalar width/sign/bool/float/byte types, result-before-argument precedence and
all excluded roles. A substituted generic returns spelling has no invented
builtin annotation note. The borrowed-result control fails at the actual call
after a valid explicit borrow body. The existing invalid worker handler and a valid handler's
incompatible result are separate controls.

The public manifest has 108 cases: 94 paired JSON/human checks, twelve
production cc/bin failures protecting old artifacts, and two native executions
through accepted ordinary direct calls returning 42. Forty-one supplied graphs
pin the unchanged primary, semantic context and optional original annotation.
Five existing public expectation rows adopt the same role: the original return
pair, the argument inventory's helper-return pair, and the arity inventory's
result-before-arity row. The genuine nested argument-call row is subsequently adopted by #1698 as
reason 12, independently of this return-root proof.
The existing return packet unit and all shared diagnostic units retain their
prepared-text and bounded-output contracts.

The schema-qualified source audit selects exact whole-call primaries directly
inside return. Its original pre-additional-adoption inventory covers 369
generic Source24 native-CLI JSON records and 900 external/profile records. It finds five
surviving native-CLI candidates: three unrelated
provenance/indirect cases remain unchanged, while two further old return-root
expectations need the stated adoption. The original return pair was adopted
independently before this audit. The 182 external/profile direct-return calls
name native/imported contracts,
with no matching authored local Wove function target in their fixture. They are
source-audited with the Wove tokenizer. No C source
parsing, native compatibility reconstruction, broad profile execution or blanket
expectation regeneration is used.

The operator-child control is subsequently adopted by #1704 as reason 35,
independently of this explicit return-root proof.

Ordinary writable local assignment roots now use the separate
[#1753](https://github.com/wove-lang/wove/issues/1753) result proof. The existing
`assignment-child` pair and graph keep Source 24 and the whole-call primary,
while naming the local assignment requirement and its selected binding. They
still do not claim a return role or a caller return annotation.

## Direct arms of returned value-if (#2248)

A separate failure-only capability now covers an ordinary/callable call that is
the direct then/else value of the actual returned pending value-if. It proves
the original return/root, checked wrapper and first-child links, selected target
and unchanged closed arm seed matching the caller result. The immediate-return
helpers above remain unchanged; an arm never impersonates a return root.

The existing reason34 and two-type renderer explain the fixed contract while
preserving Source24, whole-call spans/carets, absent binding/declaration evidence
and prior predicate, shape, target, ownership and argument checking order. Both
supported inline completion routes forward this proof after prior contexts.
Inferred joins, other consumers, nested contexts, non-call values and unproved
native/nominal/owning/provenance results remain separate. No resolver, IR, type
rule, runtime evaluation or speculative repair advice changes.
