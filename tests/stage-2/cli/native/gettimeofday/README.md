<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Read-only gettimeofday qualification

Bundled and equivalent user bridges call the actual two-operand native API.
Timeval retains native time_t/suseconds_t fields and Timezone retains its native
record identity. Both outputs are caller-owned mutable records; null timezone
needs no concrete timezone record. Linux requires a present time output, while
macOS permits null time. Ordinary bridge annotations express this difference.

Every available standard/profile context executes real time queries with literal
null and native NULL timezone operands. The oracle compares original record
fields, integer status and observed errno with an independent C query seeded in
the same way. It checks normalized microseconds without freezing wall-clock
values, assuming monotonicity or comparing two independently sampled times.

Present timezone records execute in profiles exposing that native record:
macOS ISO/extensions and Linux extensions. Native reference calls preserve each
libc's actual update/ignore behavior. macOS additionally covers timezone-only
queries and both outputs absent. Restricted-profile incomplete timezone records
retain native Clang failures. Focused refusals preserve record identity,
exclusive borrow permission and Linux's present-time requirement.

The stock header harness owns flags, standards, both origins and four shards.
No clock adjustment, timer update, settimeofday or adjtime operation executes.
Linux Clang 14 cannot qualify C23; retained Linux evidence names only C11/C17.

Native contracts: [Apple gettimeofday](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/gettimeofday.2.html)
and [Linux gettimeofday](https://man7.org/linux/man-pages/man2/gettimeofday.2.html).
