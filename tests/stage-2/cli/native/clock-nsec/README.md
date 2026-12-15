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

Run `make test-native-clock-nsec` with the final compiler.
