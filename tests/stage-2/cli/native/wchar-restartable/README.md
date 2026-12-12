<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Restartable native conversions

The complete original `mbsinit`, `mbrlen` and `mbrtowc` calls use canonical native Char/WChar/Size and opaque `mbstate_t`. Ordinary native record construction initializes the real state; no destructor, wrapper layout or hidden operand is added.

Bundled and equivalent user declarations run the same C11/C17/C23 profile contexts with O3, strict warnings and ASan/UBSan. Independent native reference states compare original results, errno, guards and output through original fixed/owned indexed elements and named fields, including ASCII, NUL, reset with SIZE_MAX count, zero-count/incomplete and invalid input. Invalid states are replaced before reuse. UTF-8 is required, with partial continuation, independent copied/indexed states and real anonymous-state sequences. The anonymous oracle resets and replays after the Wove sequence, preserving hidden native state between actual calls. Locale setup reuses the multibyte group's owned test scope and restores locale/errno on normal and early exits.

Exact negative controls retain writable state, canonical nominal identity, same-operation alias conflicts and original non-null input bounds. `wcrtomb` remains separate, pending imported live call-bound composition in #3108.
