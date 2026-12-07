<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Proven Boolean control conditions

Issue [#1626](https://github.com/wove-lang/wove/issues/1626) explains an existing
closed builtin mismatch at an actual condition root. Internal reason 39,
`control_condition_type_mismatch`, publishes `control.condition_type_mismatch`
under Source 24. Source 39 ownership errors belong to a separate namespace.
The authored condition span stays unchanged, and both output formats share
"condition must have type bool, but has type i32" and the same two type facts.

For statement if/while, shape checks precede the bool seed and `plan_value`.
The parsed control and actual root identify the predicate while the statement
row remains pending. For value-if, checked arm shapes precede a pending-203
row whose first child is the condition. That exact pending parent/first link
identifies the predicate; a completed result type does not. The planner copies
each child's seed before expression checking, and the existing mismatch owns
the exact failing node, span and closed keys. A bool-expected wrong branch can
have the same keys but does not have the condition role. Branch wrappers and
result joins retain their own paths.

Projection runs only on the failed path after existing return, argument,
operator, index, array-store and field-store contexts. It adds no semantic
check, record growth, truthiness conversion, branch-result join, native or
nominal representation inference. Existing two-type facts use index zero and
no parameter identity. Neither renderer looks up graph facts or invents an
ordinal, declaration, comparison polarity or cast advice. Packet normalization
also requires Source 24 and a source location before publishing reason 39.

The independently frozen parent is actual `8f054226`, with the real normal
producer `0.0.261202.1342-6a1d242` and retained implementation/provider
equivalence. Thirty initial programs and fifteen additional controls/origins
retain 45 programs / 90 paired observations. Twenty-two named condition cases
adopt proved facts: if/while and exact value-if, literal/local/formal/mutable
pointee, generic/imported bodies, typed bounds, byte/wide/float values and
physical UTF-8/CRLF origins. Malformed if/while blocks and missing value-if
arms remain separate shape controls. Bool-expected branches and result joins
remain separate role controls. Native aliases, enums and whole operator
results without proof stay generic. Selected ordinary and already-supported
callable results now acquire condition facts only through the exact closed
predicate proof described below. Existing useful name, operator, argument,
arity, move/loan and return causes retain their exact output.

The public manifest has 110 cases: 90 paired views, fourteen production cc/bin
failures protecting old outputs and retained C, and six admitted native bool
programs returning 42. Thirty-five graph cases retain independent parent
observations, adopting only the named predicate contexts while preserving
other evidence and the existing arity-count protocol. The shared final-compiler
packet unit has 22 valid/malformed/unrelated contexts, including wrong expected
keys, rejected identities, Source 39/35 namespace controls, owned UTF-8/escaped
path and source snapshots, absent excerpts, distinct old reasons and exact/
short output/stack capacities.

The initial native CLI audit preserves 416 generic Source 24 rows unchanged.
The incoming bare shared-borrow slice admits one former rejection and adds
twelve boundary negatives; all 427 current generic rows pass unchanged. A
current source-only audit of 852 external/profile records uses the existing
Wove tokenizer and their authored schema. None identifies a direct predicate
root; call/return/borrow/assignment causes retain their roles, and no native
compatibility is guessed. Formatter code 13 belongs to its parsing namespace.
No blanket expectation regeneration, foreign-source parsing or profile execution
is used by that audit. Candidate validation uses its own normal producer under
its true source/version identity.

## Selected call results (#2245)

The existing failed result-compatibility guards retain closed builtin facts
for selected ordinary Wove calls and supported stored, formal and inline
callable targets. The original seed, target and span must still match. The
existing condition projector alone establishes a parsed if/while predicate or
the first child of a pending value-if; arms, joins, arguments and operator
operands cannot borrow this role. Deferred target gates and final completion
forward the same proof after earlier contexts decline.

Source 24, whole-call spans/carets and result-before-later-argument order stay
unchanged. No native/nominal/owning/provenance compatibility or interned-provider
declaration is inferred. Existing JSON/human rendering and reason 39 carry
expected bool and the actual closed type without speculative cast/comparison
advice. Focused fixtures cover all supported target/condition roles, both
inline completion paths, CRLF/UTF-8 origins, later arity/argument causes,
excluded contracts and a native Boolean success across the roles. The old
condition-types call-result and direct-call-returns condition-child consumers
are adopted explicitly in both their CLI and graph manifests.

## Completed arm joins (#2255)

The later completed-join rejection now has its own reason68,
control.branch_type_mismatch, for unequal closed builtin arm types. It names
then/else types without reusing predicate reason39 or inventing an enclosing
expected type. Source24, the original else primary/caret, earlier causes and
all value/ownership checks stay unchanged. Fixed-contract arm failures occur
earlier; equal-type ownership and nominal/native mismatches remain separate.
See ../branch-types for the focused controls and shared packet tests.
