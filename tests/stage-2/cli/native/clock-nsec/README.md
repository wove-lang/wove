<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Darwin native nanosecond clock

One bundled Darwin case checks a successful CLOCK_MONOTONIC result against
adjacent native reads, then compares the invalid-selector zero/errno result.
The same program runs under macOS `leaks --atExit` and must report zero leaks.

Run `make test-native-clock-nsec` with the final compiler.
