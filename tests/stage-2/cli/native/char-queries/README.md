<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Counted character queries

The C17 POSIX program exercises `confstr`, `gethostname`, and `getlogin_r`
for both bundled and equivalent project bridges. It compares independent
native function-pointer calls, statuses, errno, defined output and trailing
sentinels at capacities 1 and 1024. It does not impose a hostname or login
name, create a session, inspect failed output, or convert unterminated text.
ASan and UBSan check the aggregate programs. Each native function also has
one element-type rejection and one fatal extent check using automatic
storage. Fatal probes do not leave heap owners for a sanitizer to report.

All capacities are positive. POSIX `confstr` size-only queries require a
NULL buffer, which the current nonnullable array contract does not express.
The provider retains native `char` and `size_t` identity rather than using
byte views or a fixed-width capacity.
