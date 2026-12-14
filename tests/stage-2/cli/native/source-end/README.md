<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These controls exercise the generic `c-ext-cstr-end` contract through a complete
fixture-owned native initializer. Its flag constants and predicate are compiled
by C. No fixture inspects a header or infers native constant values.

The initializer compares the caller's original input address with its prepared
endpoint, observes binary and empty intervals, and records native entry.
The selector factory records exactly-once evaluation. The exit observer runs
after ordinary Wove cleanup, distinguishing successful native destruction from
failed or unattempted initialization. Expected fatal runs disable only leak
checking at process exit; address and undefined-behavior checks stay enabled.
Those guards intentionally terminate before Wove can release the live managed
storage allocation. The prepared owner must remain the original managed object;
a copyable native record would exercise a different preparation and initialization
contract. Successful and recoverable executions retain full leak checking. The
exit observer flushes its record before a later exit handler can terminate.

The suite covers both dynamic flag branches, whole formal/module/owner windows,
nominal native characters, imported aliases and a separately declared guard,
one-past endpoints, present and absent emptiness, immutable copies, moves,
same-window and incompatible joins, loop meets, failed initialization and retry.
Non-repeatable readonly ranges retain their exact captured window through copies,
same-capture joins and nested ranges. Runtime start/end effects occur once.
Distinct start/extent captures and incompatible joins remain unproved; matching
owners or pointer bits cannot equate them. Dynamic repeated captures remain
unsupported; literal recurrence requires an independently stable incoming or
module parent. A later source mutation remains an
ordinary ownership error. Rejection cases check their exact authored primary
spans through the stock runner.

Explicit `when-defined-bit` controls cover an imported canonical macro, a missing
macro, an enum-only name, unchanged dynamic proof failure, and the original NUL
fallback without preparation. Missing direct constant references and defined
noninteger macros remain native compiler failures; malformed Wove field metadata
is rejected even under the absent-macro context. Required enum predicates retain
the existing native behavior.

The returned-window control distinguishes ordinary borrowing from exact identity.
Both a narrowed and a whole ordinary return lose pairing because `from` promises
a lender, not equal bounds. The flag-off whole return still executes normally;
bounded calls stop before native entry or a destructor obligation. Direct copies
continue to exercise the supported same-window path.
