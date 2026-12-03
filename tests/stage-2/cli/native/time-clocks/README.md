<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native clock controls

The shared header runner installs the final compiler outside the checkout and
uses the same Wove sources for bundled and project bridges. Explicit profile
rows retain C11/C17/C23, strict warnings, O3 and sanitizer checks. There is no
optional-member query or generated-C spelling assertion in this group.

`probe.wove` checks the three clock expressions individually, resolutions with
real output, invalid selectors, native status/errno, rejection when setting a
non-settable monotonic clock, and present/null `nanosleep` remainders. `cpu.wove`
compares native process clock IDs and consumes a successful ID. `sleep.wove`
checks the absolute flag and native zero/positive-error results for zero or
invalid intervals and expired absolute deadlines. `null-query.wove` covers the
Linux resolution-query contract. No wall-clock changes, timing thresholds or
forced signal delivery are used.

Darwin requires a real resolution output: a direct C control for realtime
resolution with null output crashes in the inspected native library. Its null
case is therefore a source rejection through both bridge origins. Missing
Darwin operations/flags and hidden Linux ISO clock types retain native Clang
failures. Source rejections also preserve exact type, access and nonnull input
contracts. Native references compare behavior through actual calls, without
interpreting headers or substituting common constant values.

Run `make test-native-time-clocks` with the final compiler.
