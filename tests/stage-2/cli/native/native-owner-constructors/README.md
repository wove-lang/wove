<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native-owner constructor components

These stock native contracts use an unrelated opaque resource, its real nullable
constructor and destructor, and an independent wide caller-buffer result. The C
implementation links separately with strict C17/O3 ASan/UBSan flags. Counters
observe successful allocations, actual destructors and remaining live resources.

The canonical issue case constructs a Holder before the scoped call. Further
controls move/close the parent while an unrelated buffer result lives, preserve a
copied named resource loan through an ordinary Wove relay, transfer a native field
into a second constructor, replace owning parents after loans end, and repeat one
producer site. The sibling control borrows one resource field while moving and
closing the other. Null results remain nullable and acquire no extra destructor.

Rejections retain the exact primary location, reason and relevant binding/type:
copied named borrows block close, parent move and replacement; moved original
fields/parents and genuinely unfilled Holders remain unavailable; an earlier
native count-type error remains first. Publication, original inputs, empty streams
and successful execution remain stock runner obligations.

The existing provenance backing unit additionally checks the exact producer
witness, nonempty resource association, nominal/kind mismatches, foreign storage
kinds, array read/store exclusion and malformed current move associations. An
opaque native resource has no array element summary or native contents proof.
