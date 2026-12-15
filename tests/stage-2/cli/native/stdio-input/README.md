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

Optional original `fgetc_unlocked`, `fputc_unlocked`, `fgets_unlocked` and
`fputs_unlocked` use their actual native names, with no getc/putc aliases or
locked fallback. Darwin currently preserves native absence in all profiles;
actual Linux execution is selected by native declaration presence.

The byte/string fixture compares full native ints (including 0xff versus EOF),
input/output failures, binary data and empty text, source reuse while scalar
results live, and valid reuse after clearing errors. Each private stream pair
has balanced locks with the existing joined-thread held/released observer,
including early work, and File-owned cleanup is observed before descriptor reuse.

The existing six input data cases also exercise native fgets_unlocked references
with capacity 0, 1, truncated and exact-fit counts. The original buffer/cursor,
null results, canaries, errno, indicators and native-defined failed interiors are
preserved. The stream is explicitly locked around the call, then closed while
the copied buffer cursor remains live; the original buffer becomes writable
only after the cursor scope ends. No new selector domain or snapshot is added.
Focused diagnostics protect native count/character types, canonical Char storage,
buffer loans and consumed streams. Runtime controls reject an oversized original
subview, negative count and embedded NUL text before native entry.
