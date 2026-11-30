<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Descriptor provenance checkpoint

This is the provenance layer of [#1199](https://github.com/wove-lang/wove/issues/1199),
following the [design](borrowed-descriptors.md) and reviewed
[type admission](borrowed-admission.md). It adds checked origin facts and connects
them to the existing return and loan checks. The original checkpoint kept public descriptor value routes closed. The
[enforcement layer](borrowed-enforcement.md) now opens supported direct
signatures, factories, immutable locals and optional operations using these
same facts. Bundled provider activation remains separate.

## Exact types and origins

`scalar/descriptor/types.wove` distinguishes a bare descriptor from an exact
optional payload. An optional is a nonemitting nominal layout with the reserved
name marker `-6`; its `first` field holds the exact descriptor type. It is not an
owning array option, a nullable native record, or the shared byte-view option.
Interning reuses only the same logical payload identity. Two descriptors with
the same C typedef retain different optional types. No new fields are added to
`ScalarRecord` or `COwnerRead`.

`scalar/descriptor/origin.wove` normalizes an expression into one of four facts:

| Fact | Meaning |
| --- | --- |
| Unknown | Incomplete, cyclic, conflicting, or unsupported evidence; never an owner-free value. |
| Explicit absence | A checked `optional:none` of a supported exact payload, possibly propagated through immutable bindings. |
| Owner place | Canonical Owner type plus local/formal binding identity and a checked field path. |
| Incoming descriptor formal | An abstract source supplied by an unpaired descriptor or descriptor-option formal. |

Supported abstract incoming origins carry a possible-alias conflict reason
(`ownership.possible_loan_conflict`, tag 9). The shared description retains the
known parameter/binding and loan spans without claiming a particular borrowed
Owner source. Proved origins retain the ordinary named or operand conflict
reason. Unknown normalization remains rejected by the existing provenance
obligations and is never reclassified as a supported abstract origin.

The local and formal namespaces remain distinct even when their row numbers
match. Pairing compares equal canonical paths; mutation and consumption compare
overlap. Different Owner handles do not become the same origin when their bits
or source names match. An incoming unpaired descriptor origin is conservative
when compared with an exclusive Owner access: without a pairing proof it cannot
establish that access is disjoint.

The normalizer follows existing checked links: a direct call's selected actual,
an earlier immutable binding initializer, an optional unwrap's source, or the
two values of a checked conditional shape. It uses an explicit stack and a
memo table with one slot per expression, so cycles fail and repeated links do
not create recursive stack growth or repeated expression evaluation. Reading an
origin does not call a factory, inspect C bits, or acquire a separate loan.

An explicit-none branch can join one present origin. Two present branches must
have the same exact origin and full result type. Unknown evidence or different
present origins reject the join. A checked deferred conditional can provide
complete child facts to the earlier-operand checks before the enclosing type
completion pass; unplanned children remain unknown.

## Existing checker obligations

The unchanged `ScalarExpression` layout and its row constructors now live in
`scalar/expression_rows.wove`. Static binding/path comparison lives in
`scalar/places.wove`. This lets origin normalization feed loan checking without
an import cycle. These moves change no expression-field meaning.

`ScalarParameter.borrowed_from` records an exact paired Owner formal index, or
`-1`. The focused formal checker resolves clauses after all formal types and
names exist, including a later Owner formal. It requires the explicitly shared,
nonnullable Owner source shape and canonical type. Existing native access and
extent fields keep their meanings.

The existing checks consume the normalized facts at these boundaries:

- `invalid_return_origin` compares a descriptor result with its declared formal
  source. A local Owner cannot satisfy a caller-origin promise. Explicit absence
  requires a valid result contract and carries no Owner.
- `plan_function_body` adds immutable descriptor and descriptor-option bindings
  to the existing `previous_loan` chain. Scope exit restores the enclosing chain.
  Copies and unwraps do not release an earlier binding's loan, and last use does
  not shorten lexical duration.
- `find_scoped_place_loan` normalizes descriptor initializers transitively before
  testing an exclusive access. Factory options retain the receiver's loan even
  when they are absent at runtime. Presence tests do not rewrite those facts.
- `find_conflicting_loan` checks completed earlier descriptor operands before a
  later operand can mutate or consume their Owner. This includes nested helper
  results and complete deferred-conditional child facts; the obligation does not
  wait for the final argument guard pass.
- `check_call_arguments` invokes descriptor pairing independently of its existing
  extent/macro guard condition. Both native and Wove direct calls use the same
  exact-origin comparison, and a later paired Owner actual is available before
  the comparison.

Supported nested descriptor call results retain the selected actual link.
Mutable bindings, reassignment, borrowed-value moves, arbitrary construction,
numeric conversion, aggregate/generic storage, indirect/callback/worker routes,
and native optional arguments remain outside the admitted source boundary.
Owner moves before any loan still follow existing rules; moving, replacing,
dropping, or exclusively accessing a live descriptor's Owner is checked through
the existing loan machinery. No destructor or header name receives special
handling.

## Evidence and remaining enforcement work

`make test-stage-2-borrowed` includes standalone seed-built Wove fixtures for
the admission checks and this layer's semantic graph and formal-clause checks.
Graph data, source inputs, and expectations are external under
`tests/stage-2/scalar/descriptor/`; assertions run in Wove. They exercise exact
payloads, immutable copies, optional/unwrap/helper chains, explicit absence,
compatible/incompatible branches, cycles, abstract and paired formals, lexical
and earlier-operand conflicts, shared access, disjoint field paths, and original
declaration spans. Internal graphs model already checked expressions; they do
not replace the final public source acceptance/rejection matrix.

Before opening any public value route, the enforcement layer must connect exact
descriptor optional types and source operations, native factory signature
validation, and the single-evaluation native result adapter together. It must
preserve the original C carrier/prototype, map zero to absence without narrowing,
exercise the full public fixture plan, and convert the preserved unsafe baselines
into precise check-only rejections. The supported project-header and explicit
Locale cases must use the same generic author-supplied contract. Provider
activation and global/thread-locale invalidation remain separate work.
