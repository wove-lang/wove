<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Optional aggregate storage

Point, owning Box, owning enum, and optional owned-array values retain their exact existing
presence and payload representation in struct fields and heap/fixed-array
slots. The runtime controls distinguish absent, present zero/empty, and vacant
or unfilled owning slots. They cover replacement, removal, exchange, nested
storage, backing growth and early return. Exact allocation ledgers separately
check every original backing and descriptor is released once in cleanup order.

Negative controls retain exact nominal identity, forbid copying owning options
or their payloads, and reject moves while a named field/heap loan is live.
The fixed-reference control keeps the existing closed option-reference boundary;
its rejected borrow is deliberately separate from the live-loan controls.
Absent unwrap and vacant slot reads preserve their distinct runtime failures
and original source spans.

`cases.tsv` uses the ordinary final-compiler native manifest runner. The tracked
manifest uses `test-native-optional-storage-ledgers` and the shared ownership
transport with strict warnings, optimization, ASan and UBSan. No emitted C text
is interpreted. Existing record-option and optional-array-field suites keep the
closed generic, indirect, callback, worker and export boundaries covered.

The enum ledgers reuse the existing early-return and nested-field resource
graphs. Their zero-tag variant is present, and their owning variant releases
its nested Box backing through ordinary option cleanup and replacement.

The two heap fatal-exit controls use UBSan with the same strict warnings and
optimization. Runtime traps exit before normal scope cleanup, so Linux
LeakSanitizer may report their deliberately live outer arrays after the expected
diagnostic. All successful runtimes, fixed/field traps and exact cleanup ledgers
retain ASan and UBSan; no sanitizer setting changes globally.
