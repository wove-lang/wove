<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The standalone Wove cases exercise the [native byte contract](../../../../../stage-2/c/snapshots.md)
through the installed compiler. They check C11/C17/C23 with signed and
unsigned native `char`, both sentinel forms, first-element termination,
non-ASCII bytes, explicit decimal sentinels, null/present results, zero
and maximum bounds, and missing termination. Malformed or overflowing
contracts retain source diagnostics. Check-only mode trusts the authored native result. Actual Clang compilation
rejects incompatible native pointers and preserves the existing executable.
Ordinary native failures retain the newly emitted C for diagnostics; Wove
and debug failures preserve the previous retained C as well.

Protected pages follow native 0/CHAR_MAX results immediately, so reading
the next byte faults. The zero-bound fixture supplies an unreadable
pointer. Owner fixtures verify copies after release and reject moved
owners or a later operand consuming a still-borrowed owner. Four cases
also run the ordinary and owner-backed copies under ASan/UBSan.

The separate allocation probe uses Wove assertions and the existing host
manifest runner. Its runtime object intercepts allocation to reject the
descriptor or byte backing, checks descriptor rollback, and deliberately
changes `errno` during successful allocation. These cases distinguish
allocation failure from native absence and verify native errno restoration.

Macro fixtures cover scalar and typed-owner operands, literal-sensitive
results, type/member tokens, one-time evaluation and independent ownership.
Debug, serial, parallel and sanitized builds use the same actual expansion.
Wove contract failures retain source diagnostics; native pointer failures
retain Clang's diagnostics from the emitted call.

The 24-getter recorder cases compare byte, text, ordinary, optional and macro
forms in C11/C17/C23. They check the exact canonical target command and one
complete native C invocation for bin, with no additional declaration,
prototype or snapshot-verification launches. The external call contract is
shared with packed snapshots, initializer statuses and fixed operands.
All runtime, trap, ownership, warning and publication assertions remain.

Run `make test-native/byte-snapshot/cases.tsv test-native-byte-snapshot-failures`.
The full C Interop target includes both groups. Live bundled/project GNU
grouping comparisons live in the langinfo profile manifest and use the
public 0/CHAR_MAX stopping rule in the direct C oracle.
