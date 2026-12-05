<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Syslog priority and facility companions

This stock installed-header group checks the bundled and equivalent authored
project declarations for `LOG_PRI`, `LOG_FAC`, `LOG_MAKEPRI`, `LOG_PRIMASK`,
`LOG_FACMASK` and `LOG_NFACILITIES` in C11, C17 and C23 under the four shared
feature profiles. Native calls read the selected header's own expressions;
the test does not reconstruct shifts, inspect macro definitions or assume a
common facility count across platforms.

One executable per context compares all three constants and the composition
and extraction of eight priorities with kernel, user and two local facility
codes. Separate mutable counters check that every Wove macro operand is
evaluated once. Negative extraction inputs retain the native integer result.
The two negative source cases protect the declared binary arity and integer
operand type. The additional POSIX C17 run enables address/undefined behavior
sanitizers and preserves empty output.

The original syslog group still owns logging-mask updates and restoration.
This group never opens a logger or emits a log message. Retained `openlog`
identity, formatted logging, `va_list`, and native name tables remain separate
contracts.
