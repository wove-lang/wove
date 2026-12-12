<!-- Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0 -->

Readonly native gather contracts preserve raw C descriptor stride, complete
flat and nested initialized components, and duplicate shared pointee lenders.
Native consumers check values and pointer identity under strict C17/O3 with
AddressSanitizer and UndefinedBehaviorSanitizer. Independent count-domain
selection forwards the original invalid count and pointer, including explicit
no-access absence; ordinary gathers retain unconditional descriptor extents.

Declaration refusals cover missing, repeated and malformed explicit gather
contracts, non-record and mutable elements, and missing count relations.
Runtime controls retain the original descriptor and null argument spans and
prove rejection before a forbidden native entry. A failed build also preserves
the previous program. No generated symbol, byte size or module count is fixed.
