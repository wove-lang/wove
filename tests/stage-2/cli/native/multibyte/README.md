<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Whole-string multibyte conversion

Bundled and project declarations call native mbstowcs and wcstombs directly. Reuse canonical WChar/Size from stddef and Char from stdio. Count wide output in elements and narrow output in bytes; retain raw Size results, native error sentinels and errno, with no output snapshot or implicit NUL promise.

Only explicit Darwin C17 POSIX recipes execute. Each origin has one ASan/UBSan aggregate with normal/early runs, three fatal capacity/termination controls and seven exact type/null rejections. Null destinations at zero/nonzero capacities and concrete allocated output with count zero are distinct tests. Exact/larger views and truncated/non-NUL output retain both-sided guards.

The mandatory C-locale phase covers ASCII, empty and high-byte native parity plus the native invalid-wide error. Darwin C accepts byte 0xff; this is deliberately not labelled an invalid byte sequence. A separately selected UTF-8 phase proves the invalid-byte Size sentinel/errno path on this tested host. A native owned scope copies and restores LC_CTYPE/errno, with exact destruction counts on ordinary/early exits. Fatal/rejection cases never alter locale. No restartable state/reset API or ps=NULL path is used.

NULL sizing follows the documented POSIX/platform contract rather than a universal ISO C assumption. No native Linux or other-target runtime qualification is inferred from the runner's generic banner.
