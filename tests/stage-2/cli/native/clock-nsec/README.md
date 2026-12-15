<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Darwin native nanosecond clocks

The shared header reader runs the same source through bundled and project
bridges, C11/C17/C23 and the audited ISO/extensions profiles, with O3 and
sanitizer variants. Each caller-selected monotonic, monotonic-raw and uptime-raw
clock brackets the Wove result between direct native reads of that same clock.
Equal adjacent values are accepted. Zero retains the native failure meaning;
errno is compared with the direct native reference. An explicit invalid caller
selector also compares the native zero/error pair. No sleeps, timing thresholds,
clock changes, native selectors baked into the binding, or replacement clock
implementation are used.

The binding uses the existing canonical Clock and UInt64 types. Its private
stdint dependency and declaration share the macOS 10.12 availability guard.
The contract, replacement-provider and deployment controls use the ordinary
CLI/graph readers; hidden native profiles remain Clang-owned.

Incomplete replacement stdint providers allow ordinary time calls and the
other time-dependent providers. Selecting the nanosecond query requires the
canonical UInt64 export, including an uncalled selection mixed with difftime
in either order. The deployment controls exclude that query at macOS 10.11
and accept it at 10.12; ordinary time calls keep working at 10.11. The header
reader checks Linux absence and Darwin POSIX/XOPEN native errors in all three
C standards and through both bridge origins. Provider context checks select
Linux-only threads and poll declarations on Linux.

Run `make test-native-clock-nsec test-native-clock-nsec-contracts` with the
final compiler.
