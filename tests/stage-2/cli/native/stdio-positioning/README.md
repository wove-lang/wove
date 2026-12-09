<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The stock header runner exercises the same actual `fileno`, `fseeko` and
`ftello` declarations through bundled and equivalent project providers. Both
use the canonical stdio `File` owner and `sys/types.Offset` (`off_t`). No native
argument is supplied by the bridge.

The regular-stream case checks the descriptor against an independent native
observation, all three seek origins, negative offsets from the end, native
positions, update-stream transitions, EOF clearing and pushback discard. It
checks that lexical cleanup closes that exact descriptor on normal and early
return, before another open can reuse it. The descriptor returned by `fileno`
remains owned by the stream.

A fixture-owned pipe checks raw seek/tell failure values and `ESPIPE`, and
proves its unread input survives those failed operations. Successful descriptor
adoption gives the `File` owner responsibility for cleanup; failed adoption
releases the original descriptor explicitly.

Darwin and Linux cases retain POSIX, X/Open and extension feature contexts with
C11/C17/C23, strict warnings and ASan/UBSan. Native declaration visibility is
left to Clang; these POSIX APIs are not claimed for strict ISO contexts.

Focused rejection cases keep the exact error code, primary authored span and
diagnostic framing for a consumed stream and a null nonnullable stream. They
use the existing manifest byte anchors for both import spellings.

[Descriptor ownership](https://man7.org/linux/man-pages/man3/fileno.3.html) and
[native offset/status contracts](https://man7.org/linux/man-pages/man3/fseeko.3.html)
describe the underlying interfaces.
