<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Caller-owned stdio input

The four stock header shards exercise bundled and project `fgets`/`fgetws`
with original typed caller storage, explicit native int counts and owned streams.
Each executable compares its actual native result with a separate direct C read
under the same standard, feature flags, locale and initial stream contents.

Cases cover newline, truncated reads, immediate EOF, partial EOF, a read error
and embedded NUL data. The oracle checks pointer/null, errno, stream indicators,
original buffer guards and successful contents, including the complete embedded
NUL payload. Position comparisons require a native outcome with a defined
position; failed buffer interiors remain governed by the native interface.

A helper forwards the actual buffer result. The caller copies it, closes the
unrelated stream and checks that the pointer still denotes the original buffer.
The buffer becomes writable after the result scope. Focused diagnostics preserve
buffer loans, native count identity and stale-stream failures. Runtime controls
check the original array-extent boundary under the same sanitizer settings.

The canonical-character replay uses original stddef Char backing, a unistd Char
parameter and stdio Char scalar forwarding with the same original fgets/oracle
contracts. Independent user-declared plain-char storage remains incompatible,
and the providers do not export their private CanonicalChar import names.
