<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The standalone Wove cases exercise the [native byte contract](../../../../../stage-2/c/snapshots.md)
through the installed compiler. They check C11/C17/C23 with signed and
unsigned native `char`, both sentinel forms, first-element termination,
non-ASCII bytes, explicit decimal sentinels, null/present results, zero
and maximum bounds, and missing termination. Malformed or overflowing
contracts retain source diagnostics. Native result-type failures preserve
the existing executable and retained C in both check and bin modes.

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
results, type/member tokens, one-time evaluation, independent ownership,
and later-call error spans in both commands. Debug, serial, parallel and
sanitized builds use the same actual expansion. Mixed contexts with 24
macro getters and an ordinary function assert one shared validation batch;
the corresponding text snapshots need no byte-validation batch.

The 24-getter recorder cases compare byte snapshots with ordinary text
snapshots and assert one shared byte-validation invocation in every C
mode. Observed C17 Apple Clang invocation counts, including the target
query, were:

| Signature | cc text | cc bytes | bin text | bin bytes |
| --- | ---: | ---: | ---: | ---: |
| Ordinary, 24 getters | 1 | 2 | 2 | 3 |
| Optional, 24 getters | 2 | 3 | 3 | 4 |

The increase is one validation frontend/action for the selected context,
independent of the getter count. Optional availability uses its original
single declaration AST observation. Bin adds one final native build.
Selected fixed getters already use the shared preamble batch; their byte
assertions join that batch rather than launching another frontend.
An observed GNU four-getter project context against the amd64 glibc SDK
used five Clang invocations for either adaptation, including one shared
validation batch. The byte contract added no frontend/action to that
equivalent fixed-getter context.

Run `make test-native/byte-snapshot/cases.tsv test-native-byte-snapshot-failures`.
The full C Interop target includes both groups. Live bundled/project GNU
grouping comparisons live in the langinfo profile manifest and use the
public 0/CHAR_MAX stopping rule in the direct C oracle.
