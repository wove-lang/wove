<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These cases protect initialized shared Wove record references in local fixed
and owned arrays. Native results cover list/repeat and guarded heap stride,
growth, replacement/removal, copied references surviving their containers,
retaining pointee payloads, and real imported/generic/renamed/private identity.
Canonical and type-receiver constructor pairs protect the same initialized
reference slots through both normalization paths.
The vacant-slot case keeps the existing runtime occupancy guard.

The rejected cases protect actual referent mutation/move, readonly pointees,
wrong-formal/local-root escapes, unavailable opaque pointee payloads, nested
indexed borrows and unsupported whole-inline-array views.
