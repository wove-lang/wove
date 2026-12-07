<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Borrowed descriptor enforcement

Native bridge declarations are trusted. These contracts describe Wove data
binding, bounds, ownership, and lifetimes; they do not validate declarations
against native prototypes or layouts. Clang handles actual emitted calls.
Historical prototype-check references below are superseded by this boundary.

The direct value paths complete [#1199](https://github.com/wove-lang/wove/issues/1199)
on top of [type admission](borrowed-admission.md) and
[origin normalization](borrowed-provenance.md). A bridge author declares its
contract; headers, native symbol spellings and libc identities never imply one.
Bundled explicit-locale Class and Transform providers use these same generic
contracts without a header-specific ownership rule.

## Supported source boundaries

A native factory returns exactly `(optional T) (from owner)`, where `T` is an
admitted descriptor and `owner` is its canonical nonnullable `(& Owner)`
formal. Native consumers take bare `T`, optionally paired with a shared Owner
formal by `(value T (from owner))`. The source formal may occur later.
Native optional arguments, descriptor macros, variadic descriptor signatures,
snapshots and caller-backed descriptor results remain unsupported.

Direct Wove helpers accept `T` or `(optional T)` and return either exact type
with an explicit `from` contract. The source must be a matching descriptor
formal or the exact shared Owner. Immutable locals, copies, direct nested calls,
`.is-none`, `.unwrap`, `optional:none T`, and conditionals with the same proved
present origin preserve the existing loan. Explicit none is owner-free; a
factory's runtime absence and a presence test never erase its origin.
`optional:some` is not admitted for this payload in the first slice.

Incoming descriptor formals join the existing lexical loan chain before body
planning, even when no local copy is made. Every completed descriptor actual
must have a known origin independently of pairing and native extent guards.
Paired actuals require the same canonical Owner binding and exact checked path;
exclusive accesses use path overlap. Unpaired abstract incoming origins remain
conservative: they conflict with an exclusive Owner access whose independence
cannot be proved. These supported abstract origins use
`ownership.possible_loan_conflict` with their known parameter/binding and loan
spans, without naming an unproved Owner source. Proved origins keep named or
operand conflict reasons. Unknown normalization remains rejected, rather than
being treated as a supported abstract origin. The checker uses lexical scope
rather than last-use analysis.

Ordinary value and copyability readers stay closed. Mutable descriptor locals,
reassignment, aggregates, arrays, module storage, generic substitutions, indirect
calls, callbacks, workers, exports, numeric operations, casts, byte views,
record construction and native empty construction cannot manufacture or carry
descriptor provenance. Existing type rules enforce these boundaries rather
than special recognition of source names.

## Exact native representation

Logical `T` and `(optional T)` are distinct types with the same original native
C carrier `T`. Zero represents absence. Factory calls and actual C prototypes
retain that exact carrier and execute once. Presence compares the captured
value with `(T)0`; no fixed-width integer or pointer surrogate carries its bits.

A generated per-type unwrap helper receives and returns `T`. It computes the
presence Boolean and passes only that Boolean and the original source span to
`wvrt_optional_require_present_at_span`. This generic runtime guard knows no
native type, header, owner or bridge. Absence follows the existing runtime trap
policy; compile-time origin, pairing and loan checks remain mandatory.

A conditional needs an assignable result slot even for a const-qualified
carrier. Its temporary uses `__typeof__(((void)0,(T)0))`: C comma value conversion
removes only top-level qualification, without arithmetic promotion or narrowing.
The factory result, immutable captures, prototypes and unwrap retain `T`.

## Public validation

The external manifest in `tests/stage-2/cli/native/descriptor-provenance/` runs
safe native controls and checks exact diagnostic records for invalid programs.
All lifetime violations use `check` and are never executed. Controls cover
single evaluation, lexical cleanup, forwarding, same-origin and explicit-none
branches, later paired formals, renamed imports, disjoint owner fields and a
real explicit Locale. Native carrier controls include a high-bit unsigned
128-bit value, a negative signed value and qualified carriers. An absent unwrap
separately checks the runtime failure's exact source span.

The standalone graph and formal tables exercise the bounded origin normalizer
and clause resolution. Existing native Owner, descriptor admission, borrowed
view and optional-view controls remain regression checks. No change activates
ambient locale assumptions, storage Owners,
retained callbacks or an unsupported provider.
