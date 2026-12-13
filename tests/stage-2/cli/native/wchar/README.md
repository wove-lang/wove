<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The existing native header group keeps the locked stream and character conversion
controls. `optional.tsv` adds the eight original unlocked wide I/O declarations
for both bundled and equivalent user providers. The stock native declaration
probe selects execution in each native C11/C17/C23 feature profile; no extension
is forced into another profile. Explicit ISO native-build controls retain Clang
undeclared-function rejection for all eight names and both provider origins.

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
