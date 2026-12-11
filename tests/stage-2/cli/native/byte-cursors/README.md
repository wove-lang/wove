<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original byte cursor construction

The native observer compares original addresses without manufacturing a cursor
or dereferencing one-past boundaries. The successful case covers imported nominal
aliases, readonly bytes and native characters, start/interior/end boundaries,
once-only index evaluation, cursor copies and declared-from helpers, both empty
backing states, position round trips, and a certified-null join.

The bounds case uses ordinary and maximum-u32 out-of-range indices. Each must
trap at its authored constructor with empty stdout before the observable native
consumer. Both builds keep strict C17 warnings and ASan/UBSan enabled.

Focused static cases preserve exact primary authored spans, diagnostic framing,
messages and ownership reasons. They check explicit opt-in, marker validity,
exact index/element/nominal types, readonly authority, retained loans and escape,
and conservative range, different-window, ambiguous-join and helper-window
boundaries. They do not freeze generated C names, byte lengths or module counts.
