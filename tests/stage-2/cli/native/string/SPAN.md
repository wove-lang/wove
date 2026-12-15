<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Byte-prefix queries

The bundled `strspn` and `strcspn` fixture compares native `size_t` results
with independent C calls and exact byte counts. An empty set distinguishes
the two operations. A partial UTF-8 byte match and a suffix after a multibyte
character distinguish bytes from character counts. An owned buffer supplies
both shared arguments in the same call.

Two additional invocations reuse each executable to check embedded NUL rejection
in the text and set independently. Separate fixtures check moved text, a moved
set, and an exclusive/shared loan conflict with the original exact diagnostics.
Those ownership cases initialize their buffers with ordinary non-NUL bytes.
The C17 extensions profile uses strict warnings and ASan/UBSan.
