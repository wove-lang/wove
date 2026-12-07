<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Concrete and generic pairs retain the same native handle identities through
construction, field extraction/refill, replacement, whole-record movement and
early returns. The native oracle checks exact per-resource destructor counts,
remaining live resources and destruction order. `Resource` and `OtherResource`
deliberately share a C pointer spelling and use different declared destructors;
each specialization must invoke its original Wove lifecycle contract.

The array argument pair retains the established concrete element cleanup order
of identities 5 then 6. The ordinary pair records replacement 2, moved-record
cleanup 3, detached handle 1 and the second destructor contract for handle 4.
Imported and renamed selections reuse the exact same specialization, including
an unused type argument in a generic function. Bundled `File` has a concrete
and generic companion under the same strict sanitizer flags.

The checked-key fixture changes both lifecycle-table positions and flattened
owner declaration codes while retaining nominal metadata, then verifies stable
hashing and ordering. An injected fingerprint collision must still select two
exactly distinct specializations. Both normal and reordered user providers run
this check. C remains opaque to these semantic checks.

Negative cases retain copy, moved-value, named-loan, nominal field/parameter,
wrong-kind and unknown-type diagnostics. The `native-value-storage` companion
composes a non-owning native record field with these same resource identities
and observes the original destruction ledger; that valid field is no longer a
rejection control. Borrowed native contracts retain their existing restrictions.
