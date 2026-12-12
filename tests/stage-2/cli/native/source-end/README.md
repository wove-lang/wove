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

The suite covers both dynamic flag branches, whole formal/module/owner windows,
nominal native characters, imported aliases and a separately declared guard,
one-past endpoints, present and absent emptiness, immutable copies, moves,
same-window and incompatible joins, loop meets, failed initialization and retry.
Narrowed views retain their unsupported exact-identity boundary, even when they
use the same owner and the same bytes. A later source mutation remains an
ordinary ownership error. Rejection cases check their exact authored primary
spans through the stock runner.
