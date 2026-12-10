<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native stream replacement

The four stock header shards run bundled and project `freopen` declarations
under all C11/C17/C23 and ISO/POSIX/XSI/extension contexts. Both declarations
retain the caller's filename, complete mode string and consumed old stream.
The existing nullable C-string contract admits a null filename without
conflating it with an empty filename.

The separately compiled native oracle calls raw `freopen` under the same
context with the same operands and initial EOF state. Cases exercise a named
replacement, null filename, empty filename and missing-path failure. They
compare actual null/success, captured errno, native pointer identity on success,
cleared stream indicators and write/read behavior. The null-filename outcome
follows the host C implementation rather than assuming mode changes succeed.

Test-only `fclose` instrumentation counts generated owner cleanup; `freopen`
itself stays unwrapped. Only successful replacement results are closed, once.
The original stream is never reused on failure, and the POSIX feature contexts
verify the failed old descriptor is closed before another allocation can reuse
it. Focused diagnostics retain consumed-input and active-loan failures, require
an owned stream argument and reject a null mode.

The contract follows [the C specification](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf)
and [POSIX freopen](https://man7.org/linux/man-pages/man3/freopen.3p.html).
