<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original mutable terminated character views

Native controls compare exact original addresses and raw count operands, observe
writes in the original owner, preserve guards/tails, and count argument evaluation.
The same checked descriptor supplies the full-view NUL scan and the independent
byte bound. Valid terminators beyond a requested prefix and capacity zero remain
accepted. Both annotation orders and exact repeats are exercised, along with
shared composed views, authored native char identity and explicit nullable
unbounded mutable views.

A native call may destroy its input terminator. The next call must rescan and
fail before native entry; no post-call termination fact is inferred. Other
runtime controls distinguish a logical subview missing NUL, empty storage and
an oversized requested bound from their larger valid backing.

Focused diagnostic cases retain authored primary spans and useful ownership
reasons for readonly arguments, overlapping access, moved owners, live opaque
result lenders, local result escape and forbidden pointer positions. Separate
bridge refusals preserve conflicting bounds, copied/nonpositive adapters, wide
elements, nullable composed storage, nullable result sources, macros and
variadic boundaries. Existing shared/copied cases remain in `cstr-view`.
