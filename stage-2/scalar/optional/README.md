<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Optional record values

The representation is a typed value containing an explicit Boolean presence
field and the exact nominal Wove record payload by value. `some` sets presence
independently of every payload bit, so a zero-valued record can be present.
`none` clears presence and initializes inactive storage without constructing
an owning payload. No allocation is needed for the option itself.

Copyability follows the payload. A copyable record option can be copied and
unwrapped by value. An owning record option requires a checked explicit move;
taking it clears the original presence fact, and cleanup invokes the existing
aggregate destructor only for a present payload. Absence, moved availability
and an unfilled owning slot remain distinct static states. Presence reads do
not create a payload loan. Failed unwraps retain their original written span.

The coherent slice covers none/some, local values, direct Wove arguments and
results, presence, unwrap, replacement and normal/early cleanup for ordinary
and owning records, including supported nested/imported nominal payloads.
Native borrowed and scoped records retain their existing restrictions.
Fields, array elements, generic type arguments and generic optional wrappers,
references, indirect-call and callback signatures, worker endpoints and library
exports remain explicitly closed. Ordinary record payloads may themselves
contain supported nested or imported records, array owners and fixed owner
slots; a present option preserves their existing completeness checks. Synthetic
option rows are appended after layout dependency ordering and never enter a
source member walk. QUICK-REFERENCE.md and the public record-options manifest describe
the supported combinations. The allocation ledgers reuse the shared ownership
transport and tracked allocator rather than a record-specific runtime.

The shared compiler continues to use its existing layouts. Stage 1 support is
needed only if shared compiler source later adopts an optional record field
or value; this implementation does not adopt it for profiling.

## Readonly view values

Readonly descriptor payloads use the same exact-payload interner and explicit
presence emission. The ordinary `array_view_leaf_type` capability selects their
element types; bytes are not a separate optional-value whitelist. These synthetic
rows carry scoped borrow flags, and payload-aware readers never interpret their
`first` type slot as a source field chain. Storage readers keep this transport
separate from independent options and local aggregate storage.

The ordered pass checks each actual option operand, even for a helper that only
returns a scalar. Explicit absence has an initialized absence marker and no
payload fact. Present constructors preserve a complete evaluated view. Abstract
formal/result schemas represent initialized presence and a guarded complete
payload, separately from their loan sets. Unwrap retains every inherited backing
obligation; known origins alone cannot create a descriptor shape.

Function-local result schema kinds are `ordinary_record_result_shape = 0` and
`readonly_value_result_shape = 1`. The latter substitutes the whole checked
actual carrier's captured source set. It never reuses a known actual absence as
a callee-result presence claim. Result checking follows only complete typed
readonly option locals when discharging transparent descriptor leases. It still
rejects wrong formals and callee-owned backing and does not invent mutable grant
authority. This slice changes no native reference ABI or Stage 1 source.

## Affine mutable view values

Direct ordinary Wove helpers and immutable locals may hold an exact optional
mutable array view with origin-free elements. It shares the explicit presence
and descriptor representation, but has a distinct canonical identity and is
affine. Named forwarding requires `move`, even for known absence. Presence tests
retain availability and backing restrictions; consuming unwrap keeps the runtime
presence guard and transfers the payload only on its normal present successor.
Written outer extent promises remain closed rather than being erased into the
unbounded descriptor key. No optional slot reference, replacement, result, aggregate, worker or native ABI
transport is introduced.

The ordered flow owns current option certificates beside grants and bindings.
Availability is separate from immutable evaluated value facts. A complete
certificate records the exact current payload occurrence whenever present;
unknown presence never grants unconditional mutable access. None has no backing
occurrence. Joint flow joins use both current predecessor tables and conservative
restriction histories; incompatible acquisitions remain nontransportable.

Constructors, explicit moves, binding installation, guarded unwrap and direct
call handoffs prove current source, exact type, fresh destination, parent and
lifetime obligations before publication. Optional-only calls capture every
ordinary operand too. Call-local prepared metadata exists only for a consuming
optional call, and a consuming owner carries it through the shared call core.
All fallible result work precedes the final nonfailing vacancy/grant publication;
a failure retains earlier evaluated explicit moves. Real consumer/scope retirement
clears temporary None and consumed slots without shortening named histories.
