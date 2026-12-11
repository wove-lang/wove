<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native original terminated writes

Bundled and equivalent user declarations invoke the actual system strlcat and
GNU strfry symbols. Native declaration availability selects execution in each
standard/profile; `user.h` supplies no substitute implementation.

strlcat controls retain all three original operands and native Size return.
They cover capacity zero, a terminator beyond the requested prefix, truncation,
exact fit, extra room, binary source bytes, empty source/destination, untouched
guards and no padding, and once-only source expression evaluation. Admission
controls distinguish a missing terminator in the logical destination/source,
present empty destination and oversized capacity, even when requested capacity
is zero. Shared destinations and overlapping loans remain refused.

strfry controls compare the exact original result pointer, the full original
byte multiset before NUL, unchanged NUL/guards/tail, empty input and mutable
access after the result block. They impose no random-order expectation. Missing
termination and live result-lender mutation retain their distinct refusals.
Real GNU execution is qualified separately on a host where the symbol exists.
