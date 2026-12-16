<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Stage 1 seed

The Python seed directly lowers [`stage-2/wovec.wove`](../stage-2/wovec.wove)
and its imports to C. It supports the [subset](../stage-2/LANGUAGE-SUBSET.md)
needed by the compiler sources.

Make prepares the pinned library automatically. Run `make submodule` before
invoking the seed directly. The seed resolves
`wove-lib` imports from the repository's `wovec.jsonc`. Keep comments on their
own lines and trailing commas before a closing delimiter on the next line
so the seed can read this profile with Python's JSON decoder.

The seed lowers trusted repository inputs. Loan access validation belongs
to the native compiler; the seed preserves the type information, ownership
moves, cleanup and runtime checks required for correct lowering. Unsupported
syntax or missing lowering information may still fail.

```sh
make stage-1
```

The resulting `build/stage-1/wovec` uses the ordinary driver and runtime.
Make invokes its `bin` command to build the next compiler generation.
The seed's standalone lowering cases are in the [case manifest](../tests/stage-1/cases.tsv).

Named shared borrows of ordinary records retain a pointer to the original local
or projected field. They do not copy owning fields or acquire cleanup slots.
The seed lowers this compiler-used form under its existing trusted-input
contract; Stage 2 checks the lexical loan and storage rules.

The compiler-needed [terminal record-field transfer](../tests/stage-1/field_move/README.md)
captures an ordinary byte-owning child record and clears only that slot. Parent
cleanup still retires its live siblings. The existing root availability guard
makes this a terminal parent use in the seed subset; it does not introduce a
general partial-move engine or native owner clearing.

Detached loader records also transfer owned array fields and parser records
containing ordinary record arrays. These transfers clear the selected slot
while preserving unaffected siblings and the parent's recursive cleanup.
Owned job-array parameters and record removal use the existing descriptor
and live-slot transfer operations.

Retained-worker lowering preserves shared pool parameters as pointers to the
original owner slot, including helper forwarding. Lazy construction, blocking
reservation, direct record-handler submission, receipt queues, joins and owner
close/drop use the ordinary runtime ABI and nominal record drop adapters.
`make test-seed-workers` checks seed-generated native execution, forwarding
and cleanup through native thread and allocation ledgers.

The native command consumer also uses ready-queue queries and transfers, pooled
fallible admission, and its ordinary two-variant submission outcome. The seed
accepts exactly one empty variant and one copyable ordinary record payload,
created by pooled try-submit and handled by an exhaustive statement match.
It preserves nominal payload identity and ordinary lexical arm cleanup. The
compiler also uses nominal copyable fieldless enums: nullary variant values,
zero/default-first construction, typed fields/arrays and parameter/results, and
exhaustive or final-wildcard statement matches lower with the same signed
ordinal representation as Stage 2.

Copyable payload enums retain each alternative's declared scalar or ordinary
record type. Multiple heterogeneous payload alternatives share a native union;
construction and matching select the authored alternative and its exact payload.
These values can appear in fields, arrays, parameters and results. A final
wildcard arm captures its copyable subject once and ignores its payload.
Existing single-payload owning outcomes retain their detach/cleanup contract and
exhaustive-arm requirement. Multiple owning payloads and match expressions remain
outside this actual-use slice. Pool and permit absence checks borrow their lexical
slots.

Shared value prefixes reuse canonical borrow checking: `&row/field`,
`&rows[index]`, `&rows[index]/field`, and `&(expression)` preserve the
seed's existing supported place and view capabilities. Attached suffixes
remain inside the borrow; type prefixes and metadata retain their own roles.

Compact array heads such as `([]i32 2)` normalize to `([] i32 2)` in the
compiler-needed subset. The extent remains an explicit ordinary operand,
and the seed retains its existing element and storage capabilities.

Bracket ranges in function bodies normalize `data[start..end]` to the existing
`([]:range data start end)`, including `&data[start..end]`. Both `u32` endpoints
are required. The seed retains its named-source subset and canonical range
backing, permission, bounds and loan checks; ordinary indexing is unchanged.

Direct mutable call ranges of ordinary copyable Wove records use the existing
strided view helper, including forwarding from a mutable slice parameter.
The seed preserves endpoint evaluation and runtime bounds checks; Stage 2
owns the loan checks.

Direct bare integer operands in the array operations used by shared compiler
source reuse the seed's existing `u32` literal reader. Allocation counts,
indices, ranges, and the supported capacity/truncation sites accept this
spelling; names, nested expressions and element values retain exact typing.
The seed's supported integer spellings, array layouts and ownership rules stay
with their existing readers.

The shared compiler's array type constructors normalize only to existing seed
operations: `([]u8:alloc count)`, nested named element prefixes, and fixed
`(([]u32 2):new ...)`/`:repeat` receivers. Counts, element eligibility, exact
extents and canonical lowering retain their existing restrictions; arbitrary
value postfixes remain outside the seed.

The seed expands explicit struct and function applications for the shared
collections. Arguments are scalar or named record types and ordinary functions
with typed compile-time contracts. Nested applications reuse the defining
module and concrete argument identities. The seed does not infer arguments or
specialize constants.

Flat colon operations in the compiler-needed arithmetic and Boolean subset accept
at least two operands. Their family resolves once, then they normalize to typed binary left folds:
`(:sub a b c)` means `(:sub (:sub a b) c)`. This preserves operand evaluation,
intermediate arithmetic, and Boolean short-circuit order. Metadata belongs to
the authored outer operation. Existing type and operation coverage is unchanged.

The compiler-used copyable unsigned scalar option, (optional u32), retains a
separate presence bit in fields, parameters, results and temporaries. Known zero
and 4294967295 remain values; other scalar option payloads stay outside this
seed slice. Existing enum, borrowed-view and owner option contracts are unchanged.
