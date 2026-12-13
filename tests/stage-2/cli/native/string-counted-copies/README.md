<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original counted native string copies

Both bridge origins expose every original operand of `strncpy` and independently
optional `stpncpy`. Destination uses canonical native Char elements and an
explicit checked native Size count; source is the original ConstCharCursor.
It remains readable through its first NUL or all count characters. The call
does not require a complete count-sized source view, scan for NUL or stage a
replacement string. Native pointer validity and nonoverlap remain caller
obligations, including at zero count.

One selector replay compares the actual native call on independent output
with the Wove call: exact result pointer, count-written output and padding,
every outside guard, the complete original source and native errno. Sources
include nonterminated count-limited arrays and early NUL with a larger count.
Zero count uses genuine nonnull backing and an empty destination window. No
termination is inferred when a full count of nonzero characters is copied.
The original header's Size remains distinct from the oracle's private stddef
Size; ordinary checked integer conversions supply each native count.

The returned opaque CharCursor preserves destination start for strncpy and
the first copied NUL or one-past-count position for stpncpy. It retains only
destination: the helper's source cursor ends with the helper call, and source
mutation/retirement remain legal while the result is live. A caller-retained
source cursor still keeps its own loan. Destination writes and retirement
remain unavailable until the result's scope ends.

Focused negatives cover readonly destinations, overlapping loans, live result
destination writes/retirement, a retained source cursor, explicit cursor input
and an independently declared same-C-spelled Char destination. Short-destination
controls retain the exact authored bound-error span. Optional cases follow
actual native availability across the stock standard/feature shards and both
origins, including Linux strict-ISO native failure. Native executions retain
O3, ASan/UBSan and strict warnings. Existing wchar-copies owns the corresponding
generic counted wide-character behavior.

The fatal short-destination control borrows its original initialized source
from a native record returned by value. Its early process exit requires no
heap-source cleanup. Successful copy and lender controls keep their owned arrays.
