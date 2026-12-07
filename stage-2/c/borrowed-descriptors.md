<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Explicit-owner native descriptors

Native bridge declarations are trusted. These contracts describe Wove data
binding, bounds, ownership, and lifetimes; they do not validate declarations
against native prototypes or layouts. Clang handles actual emitted calls.
Historical prototype-check references below are superseded by this boundary.

Design checkpoint for [#1199](https://github.com/wove-lang/wove/issues/1199).
The accepted contracts below are implemented by the
[enforcement layer](borrowed-enforcement.md). The checked-in baseline preserves
the original ordinary-alias reproducer. Bundled explicit-locale Class and Transform providers use these same generic
contracts; ambient/global-locale descriptors remain outside them.

A native C carrier can encode a reference into another resource. Copying its
bits does not extend the resource's lifetime. The existing #1196/#1197 audit
established working `wctype_t` ABI passage and an accepted check-only escape
after a local `Locale` is destroyed. This checkpoint covers a descriptor tied
to one explicit, immutable native-owner argument. Ambient/global/thread locale
changes, wide buffers/state and retained callbacks have separate contracts.
Explicit-locale `wctrans_t` uses the same descriptor contract with its exact
native carrier; the representation need not be an integer.

The pinned [glibc 2.41 implementation](https://github.com/bminor/glibc/blob/glibc-2.41/wctype/wctype_l.c)
returns an address into the selected locale's category data through `wctype_t`.
The [original check-only record](https://github.com/wove-lang/wove/issues/1199#issuecomment-7268906905)
also documents the static C-locale exception: the deterministic `"C"` example
demonstrates missing provenance enforcement, not an observed dangling-pointer
fault for that locale. The project header's descriptor points into a genuinely
heap-owned resource. Its invalid lifetime uses are likewise never executed.

## Proposed declaration contract

```wove
(type Descriptor
	(:doc "An opaque native descriptor borrowing an Owner.")
	(:pragma (c-ext-borrowed (owner Owner) (invalid 0)))
	(c-type "fixture_descriptor_t"))
(fn fixture_descriptor
	(:doc "Borrow a descriptor from this explicit owner.")
	(:pragma (c-ext-prototype))
	(params (owner (& Owner)) (available bool))
	(returns (optional Descriptor) (from owner)))
(fn fixture_descriptor_read
	(:doc "Read synchronously while the descriptor's original owner is live.")
	(:pragma (c-ext-prototype))
	(params (descriptor Descriptor))
	(returns i32))
```

`c-ext-borrowed` is a type marker, mutually exclusive with `c-ext-owned`. Its `owner`
operand resolves the canonical defining native-owner type, rather than a name
spelling. The first slice accepts a pointer-handle owner already supported by
`c-ext-owned`; complete storage owners require a separate admission test before
being added. `invalid` is required and initially accepts the literal integer
zero only. The bridge author supplies the native carrier and zero-sentinel
contract. Wove does not require an integer representation or validate that
declaration against headers. Clang checks the emitted native zero comparison,
assignment and calls. Conflicting owned/borrowed markers remain rejected. A
second logical declaration remains distinct even when its C typedef is identical.

Native descriptor factories must return `(optional Descriptor) (from owner)`.
`owner` must name a nonnullable `(& Owner)` formal of the declared owner
type. Missing, duplicate, unrelated, mutable or consuming origins are errors.
This is a declaration contract supplied by a bridge author, just like existing
ownership and call-scoped string contracts. The compiler does not infer it
from headers, symbols or libc names.

The C call still returns `fixture_descriptor_t`, with its original native
representation and calling convention. The adapter evaluates the native
call once, maps native zero to absence and a nonzero result to a present borrowed descriptor.
The Wove option is a compiler value; it does not change the native prototype
to a struct return. Passing a present descriptor to C uses the original typedef
by value, with no cast through a fixed-width surrogate. No destructor, reference
count or owner copy is attached to descriptor bits.

Zero means an absent lookup result, not a fabricated native error. The first
consumer form above accepts only a present Descriptor. Passing an absent option
to a native consumer is explicitly unsupported in this slice; a future generic
optional-argument contract must specify its native sentinel adaptation before
such a binding is admitted. This proposal does not claim complete coverage of
every valid native input, and does not enable a libc provider yet.

## Presence and provenance

The optional result uses the existing `.is-none` and `.unwrap` source operations.
An unwrap keeps the original owner's shared loan, and uses the existing checked
unwrap failure behavior if absent. Only immutable local bindings are initially
supported. Even an absent factory result conservatively holds its receiver's
loan until that binding leaves scope, matching scoped optional views.

Proposed `(optional:none T)` is the normal optional absence constructor for
payload categories the compiler actually supports, including this new borrowed
payload. It is not a descriptor-specific API and does not admit arbitrary
optional layouts. `(optional:none Descriptor)` creates an owner-free absence
without descriptor bits, including when native owner creation fails. A bare
zero, `int:convert`, ordinary scalar `null`, or a record constructor cannot
create a Descriptor.
An explicitly absent branch may satisfy a result's provenance contract without
borrowing an owner; every present branch must prove the declared origin.
Only an explicit absence constructor establishes owner-free absence. Testing
another value's `.is-none` does not erase that value's existing owner provenance,
release its loan, or make its copies independent of their original owner.

```wove
(let maybe (call fixture_descriptor (& owner) (bool true)))
(if maybe.is-none (then (return 1i32)))
(let descriptor maybe.unwrap)
(let copied descriptor)
(let forwarded (call forward copied))
(return (call fixture_descriptor_read forwarded))
```

Every present copy has the same canonical logical type and owner binding/path.
Each surviving immutable binding keeps that shared loan on the existing lexical
loan chain. The initial slice follows lexical scope, not last-use analysis.
Owner consumption, scope escape and overlapping exclusive access fail while any
such binding remains. Two independently created owners do not become the same
origin because their handle bits compare equal.

## Helpers and paired owner arguments

Ordinary Wove helpers reuse `(returns T (from parameter))`:

```wove
(fn forward
	(:doc "Preserve the caller's descriptor origin without acquiring ownership.")
	(params (descriptor Descriptor))
	(returns Descriptor (from descriptor))
	(body (return descriptor)))
```

The formal descriptor carries an abstract owner origin instantiated by its
actual argument. Copies, direct helper calls and further direct returns retain
that origin; omitting or lying about `from` is rejected. A helper creating a
descriptor from a shared Owner formal instead names that Owner formal in its
result clause. Returning a descriptor derived from a local owner cannot satisfy
either contract. Optional descriptor helpers use the same rule for present
payloads. Two present branches are compatible when they prove the same canonical
instantiated origin, including through supported aliases and helper paths.
Different present origins are rejected in this slice.

The following proposed negative control declares a valid caller origin but
returns a descriptor tied to another local owner. Its failure must be at the
present return's provenance, not at missing metadata, a numeric construction or
the explicit owner-free absence branch:

```wove
(fn wrong_origin
	(:doc "Reject returning a different local owner's descriptor as the caller's loan.")
	(params (caller (& Owner)))
	(returns (optional Descriptor) (from caller))
	(body
		(let local (call fixture_owner_new 42i32))
		(if (owner:is-null local) (then (return (optional:none Descriptor))))
		(return (call fixture_descriptor (& local) (bool true)))))
```

Supported nested direct calls obey the same origin proof and normal evaluation
order. Each actual expression and native factory is evaluated once; discovering
a nested result's origin never calls its factory again.

When a native consumer receives both a descriptor and its owner, the proposed
formal clause `(descriptor Descriptor (from owner))` requires the exact same
actual owner binding/path. It does not add a native argument or an extra runtime
comparison. The same clause is available to ordinary Wove helpers. A descriptor
parameter without that clause still carries its own live origin; a bridge author
must write the pairing clause when the native operation requires matching owners.
Collect all parameters before resolving pairing clauses, so a later owner
formal works, as in `iswctype_l` below. Compare canonical instantiated owner
places/paths after alias and helper substitution, not formal names or equal
native handle bits.
Requiring one exact owner origin is a conservative first-slice promise; it does
not claim that every native API requires pointer-identical owners rather than
compatible resource contents. Proving compatibility between independent owners
is outside this contract.

For the real explicit-locale example, `Class` uses the unchanged C `wctype_t`
carrier and `(:pragma (c-ext-borrowed (owner Locale) (invalid 0)))`. Its proposed
bindings are:

```wove
(fn wctype_l
	(:doc "Borrow the requested classification descriptor from the explicit Locale.")
	(:pragma (c-ext-cstr property) (c-ext-prototype))
	(params (property (& ([] u8))) (locale (& Locale)))
	(returns (optional Class) (from locale)))
(fn iswctype_l
	(:doc "Classify using the same live Locale that supplied this descriptor.")
	(:pragma (c-ext-prototype))
	(params (input Wint) (descriptor Class (from locale)) (locale (& Locale)))
	(returns i32))
```

The project header and libc example use the same rules. In particular, the
`LC_GLOBAL_LOCALE` sentinel is not an owned explicit Locale and is not admitted
as an origin. No global-locale API is enabled by this contract.

## Required rejections

These are desired outcomes once the proposal is implemented, not claims about
today's checker. Each negative fixture must isolate its intended rule and check
the corresponding source span; an earlier type or presence error is insufficient.
Enforce these boundaries on resolved semantic types and origins, including
aliases, generic substitution and nesting. Rejecting a few written token heads
cannot prevent an unsupported route from laundering descriptor provenance.

| Form or operation | First-slice rule |
| --- | --- |
| Copy an immutable Descriptor or direct helper result | Preserve its original owner/path loan. |
| Return a descriptor from a local owner | Reject the escape, including copies and helper forwarding. |
| Explicitly drop/move the owner, then use its descriptor | Reject the owner operation while the descriptor loan is live. |
| Take a mutable owner loan with an extant descriptor | Reject overlapping exclusive access. |
| Pass a descriptor with another owner to a paired formal | Reject the owner-origin mismatch. |
| Arithmetic, bitwise operations, ordering, numeric tests or byte encoding | Reject; a native carrier does not grant numeric-language permissions. |
| Convert to/from integers, pointers, another descriptor type or raw bytes | Reject, including identity conversions that could drop provenance. |
| Equality with another descriptor | Defer; presence uses the optional API, not raw carrier equality. |
| Native constant/global, scalar literal, user construction or zero initialization | Reject creation of a present descriptor. Only a checked factory or propagated descriptor can supply one. |
| Mutable locals, reassignment, arrays, record fields, module state or escaping storage | Reject explicitly, including nesting under an optional or a generic container. |
| Indirect calls, callbacks, worker transfer or generic instantiation without origin substitution | Reject explicitly until the same origin checks cover that route. |
| Native forwarding factory without an explicit owner argument | Defer in the first slice; ordinary Wove helpers can forward existing descriptors. |

An unchecked C implementation can violate any declared bridge contract. These
rules check Wove's use of an author-supplied contract; they do not add a second
native memory checker or detect resource dependencies by library name.

## Existing paths to extend

Source evidence is pinned to master `5ccbbcd5a88c53e0fa3f2334d8817173eafe5cfe`.

| Existing path | Reuse and required bounded extension |
| --- | --- |
| `source/c_owners.wove`: `read_c_type`, ownership marker validation | Resolve the exact carrier and canonical owner declaration; validate the new mutually exclusive marker in a focused reader module. |
| `source/c_dependencies.wove`: `find_bridge_dependency` and existing selective import resolution | Resolve the canonical Owner transitively when only Descriptor is selected, including aliases, repeated paths and later declarations; do not make an unselected Owner name ambiently visible to user code. |
| `scalar/c_types.wove`: `remember_native_type`; `scalar/records.wove`: native type identity | Keep defining-file/declaration identity and original C spelling; add an opaque borrowed category instead of treating it as numeric or owning. |
| `source/functions.wove`: `read_return_origin`; `source/c_headers.wove`: `read_c_function` | Reuse the existing `from` grammar and resolved formal rows for factory/helper results; add the explicit paired-formal relationship. |
| `scalar/function_rows.wove`: `return_source`; `scalar/loans.wove`: `borrowed_call_row`, `returned_call_argument`, `native_loan_conflicts`, `find_scoped_place_loan` | Attach each factory/copy/call result to its original Owner place and keep it on the existing lexical loan chain. Do not create a parallel lifetime traversal. |
| `scalar/borrowed_results.wove`: `binding_initializer`, `view_from_parameter`, `invalid_return_origin` | Generalize origin tracing to the borrowed descriptor category and its optional payload; retain exact formal identities and reject local-owner escapes. |
| `scalar/plan.wove`: local/call/return planning and loan-chain registration | Preserve provenance through supported bindings, copies and direct helper calls; reject unsupported storage/construction/conversion before it can lose the origin. |
| Existing foreign-call emission | Emit the declared native payload without carrier narrowing; Clang processes the actual call. |
| `source/slice_options.wove` and existing option lowering | Reuse presence/unwrap syntax and checks; add the distinct borrowed payload and explicit absence constructor without assuming the current slice-only category already supports them. |

## Historical implementation and test sequence

1. Settle this marker, result/pairing grammar, presence representation and
   explicit rejection boundary. Keep the baseline outside automatic suite
   discovery; its accepted unsafe controls document the current gap.
2. Add one focused marker/type admission slice and malformed-contract tests.
   Resolve canonical owner identity and preserve the declared native carrier;
   reject every unsupported placement/operation. Keep
   borrowed factories unusable until their provenance enforcement is complete.
3. Extend the existing local/call/result loan paths together. Cover a checked
   factory, immutable copies, direct helpers, optional absence/unwrap, paired
   owners, owner drop/mutation, local escapes and branch origins. No native
   descriptor may become selectable in an intermediate unenforced state.
4. Add the native optional-result adapter using the selected carrier and one
   native evaluation. Test zero/nonzero results, exact C signatures and distinct
   logical types through equivalent project headers. Rebuild the seed/bootstrap
   as required by the shared compiler forms actually used.
5. Turn isolated unsafe baselines into precise rejection tests, wire the focused
   suite additively, and run only valid project/explicit-locale native cases.
   Exercise the same checker paths under sanitizer builds; invalid lifetime use
   stays check-only. Review enforcement before a separate provider activation.

The original registered local gh-stack followed `master` with these dependent layers:

| Layer | Review boundary |
| --- | --- |
| `codex/opaque-descriptor-lifetimes-1199` | Draft design and current-gap reproducer, PR #1247; Part of #1199. |
| `codex/descriptor-type-admission-1199` | Marker/type admission and malformed-contract checks; borrowed factories and operations remain unusable. |
| `codex/descriptor-provenance-1199` | Existing loan paths, direct helper/pairing origins and presence model, still behind the admission boundary until enforcement is complete. |
| `codex/descriptor-enforcement-1199` | Exact native optional adaptation plus complete rejection coverage and valid native checks; only the completed enforcement tip closes #1199. |

The upper layers start without semantic changes. Publish their focused PRs and
link the GitHub stack as each layer gains its own reviewable diff; do not create
empty implementation PRs or expose an ABI-only intermediate state.

The expected implementation touch points include shared source type/function
readers and scalar loan/call planning. Coordinate those files before the semantic
slice with the executor (#206), seed-only (#1244) and wide-buffer work. This
checkpoint changes no compiler semantics and requires no broad header inventory.
