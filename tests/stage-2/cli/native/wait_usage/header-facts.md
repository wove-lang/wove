<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Wait/resource header-selection facts

These two standalone preparation cases per host use the shared emission-facts helper;
they do not build a native subject and then query it. The existing native
`cases.tsv` keeps its PID, reaping, status, resource, nullable-output and cleanup
checks and all original flags.

`header-facts.wove` imports wait members first, then ResourceUsage directly,
then repeats both header selections with local aliases. The expected full list
is authored from the Wove bridge prerequisite declarations and the production
rule that prerequisites precede their public selection:

1. `sys/wait.h.wove` requires ResourceUsage from `sys/resource.h`.
2. `sys/resource.h.wove` requires Timeval from `sys/time.h`.
3. `sys/time.h.wove` requires Stamp from `time.h`.
4. `time.h.wove` requires Size and CharCursor from `stddef.h`. On macOS
   10.12 and newer it next imports UInt64 from `stdint.h` for the result of
   `clock_gettime_nsec_np`. Selecting Stamp still traverses this active
   header prerequisite even though the fixture never uses the clock query.
   Char from `stdio.h` and Pid from `unistd.h` follow. On Linux the provider
   also requires Locale from `locale.h` for explicit-locale calendar formatting.
5. `stdio.h.wove` imports AllocatedText from `stdlib.h` for `tempnam`
   before importing Offset from `sys/types.h`.
6. `stdlib.h.wove` requires PATH_MAX from `limits.h`, floating types from
   `math.h`, the already selected `stddef.h` and, on Linux, `locale.h`.
7. `unistd.h.wove` requires the canonical CharCursor from `stddef.h` and
   reuses AllocatedText from `stdlib.h` for allocating path calls.

The Darwin bundled order is `stddef.h`, `stdint.h`, `limits.h`, `math.h`,
`stdlib.h`, `sys/types.h`, `stdio.h`, `unistd.h`, `time.h`, `sys/time.h`,
`sys/resource.h`, `sys/wait.h`. Linux omits `stdint.h` and inserts
`locale.h` before `stdlib.h`. The later explicit locale selection reuses it. Linux also
includes `signal.h` immediately before `time.h` to complete the notification
record for POSIX timer creation.
The project wait bridge includes `limits.h` first, before ResourceUsage.
That header therefore moves to the front and occurs only once. This makes
project-provider identity observable even when bundled prerequisites evolve;
silently using the bundled bridge cannot satisfy the project oracle.

Every source operand uses angle lookup, so the complete decoded list must have
`delimiter: 60` on each row. Full-array JSON equality checks names, delimiters,
order, duplicates, extras and omissions. No C/header text or captured output is
used as an oracle.

Each case invokes the existing helper once with the wait-usage native feature
and warning flags. Source, provider, target and native tool context belong to
that invocation's production preparation; no facts cross case lifetimes. There
is no per-native-row query or standard/flags matrix.

Run `make test-native-wait-header-facts`.
