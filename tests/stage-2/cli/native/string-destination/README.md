<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original destination operations

The existing native-header runner checks bundled and equivalent project bridges
against each C standard and feature profile. Optional rows query the real native
declaration and execute only when available; `user.h` includes the system header
and provides no replacement implementation.

`strlcpy` covers zero, one-byte, truncated, exact-fit and extra-capacity results;
nonterminated initial destination storage; binary unsigned source bytes; a NUL
inside the original source subview with later bytes; untouched guards and no
padding; empty source; non-null one-past destination at zero capacity; and
once-only source expression evaluation. Admission cases require source
termination even when capacity is zero and keep logical source/destination
bounds distinct from their larger valid backing. Shared and overlapping
arguments retain their authored type and ownership diagnostics.

GNU `memfrob` covers original subview writes, embedded NUL and 255, XOR-42
round-trip behavior, a caller-selected prefix shorter than its view, untouched
guards, once-only count evaluation, and zero-count one-past original pointer
identity. The C observer only records and compares native addresses. It neither
implements the operation nor exposes pointer access to Wove. Capacity/MAX,
result-lender mutation, local escape and opaque-position refusals remain
separate controls. A host without the GNU symbol does not qualify its execution.

`strlcat` and `strfry` are excluded pending the mutable terminated-view capability
tracked in [#2904](https://github.com/wove-lang/wove/issues/2904).
