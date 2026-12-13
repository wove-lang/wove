<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Restartable native conversions

The complete original `mbsinit`, `mbrlen`, `mbrtowc` and `wcrtomb` calls use canonical native Char/WChar/Size and opaque `mbstate_t`. Ordinary native record construction initializes the real state; no destructor, wrapper layout or hidden operand is added.

Bundled and equivalent user declarations run the same C11/C17/C23 profile contexts with O3, strict warnings and ASan/UBSan. Independent native reference states compare original results, errno, guards and output through original fixed/owned indexed elements and named fields, including ASCII, NUL, reset with SIZE_MAX count, zero-count/incomplete and invalid input. Invalid states are replaced before reuse. UTF-8 is required, with partial continuation, independent copied/indexed states and real anonymous-state sequences. The anonymous oracle resets and replays after the Wove sequence, preserving hidden native state between actual calls. Locale setup reuses the multibyte group's owned test scope and restores locale/errno on normal and early exits.

Encoding compares original bytes, full native results, errno and the guard beyond the current live `MB_CUR_MAX`, imported through the ordinary declaring module in both providers. The same helper runs in C, UTF-8 and C again. ASCII, NUL, multibyte and invalid characters use independent explicit native states; invalid states are replaced before reuse. Null-output reset retains its ignored character argument. Anonymous encoding finishes before a separate native reset/replay.

Exact negative controls retain writable state/output, canonical nominal identity, same-operation alias conflicts and original non-null bounds. The encoding short-buffer case uses one byte less than the actual UTF-8 `MB_CUR_MAX` with ASCII input, proving the declared bound is checked even when that character would fit. The existing multibyte group's exit observer verifies no native write occurred before the fatal precondition.
