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
