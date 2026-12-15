<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The bundled C17 fixtures check locked streams and character conversion on both
platforms. The Linux extensions profile exercises all eight unlocked declarations.
Strict ISO builds retain the Clang rejection for each unavailable name on both
platforms.

Strict O3 and ASan/UBSan executions retain full native Wint and signed string
results, errno comparisons against independent locked native calls, EOF/error
indicators, embedded NUL character I/O, UTF-8 characters, read-only stream errors,
original line-buffer pointer identity, terminators and both buffer guards.
A short output slice and embedded-zero string reject at their authored argument
spans before native invocation. File
arguments remain call-scoped and the returned line pointer retains only its
original output lender. Global calls use the harness's actual stdin/stdout.
Owned locale scopes restore the original locale and errno; file-taking character
fixtures run C, UTF-8 and C again and check descriptor and scope cleanup after
early returns.
