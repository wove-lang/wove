<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Request-owned scalar categories

`context.wove` owns one `ScalarTypeFacts` cache, the actual retained batch result
and its invocation key outside the generic workspace loop. It calls the existing
classifier after ordinary graph type preparation and before signatures. The
classifier's exact witness-source comparison governs category reuse; completion
comes from its result, never a second pending-sentinel scan. Fresh workspaces
retain the original nominal rows and apply only the finite category facts.

`render.wove` projects the actual packet with bounded byte-escaped evidence.
The full existing capture stays owned until the request finishes. A cache hit
keeps the establishing packet and exact witness digest. Failed, stale or
unclassified workspaces cannot publish invented categories or signatures.
Successful signatures may survive later body failures under the existing plan
publication rules. These modules neither inspect foreign source nor revalidate
trusted bridges.
