<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Byte-prefix queries

One `span.wove` executable checks `strspn` and `strcspn` together through both
the bundled and equivalent project provider. Independent native C calls supply
reference results at the real `size_t` width. Wove asserts each reference and
the expected byte count for 17 input/set pairs.
An initialized owned byte buffer also supplies both shared inputs successfully.

Cases cover empty inputs and sets, whole/no/partial matches, repeated text,
reordered and repeated set bytes, and two shared loans of the same view. UTF-8
cases prove that matching or stopping within a multibyte character returns a
byte count; the native operations do not use Unicode character boundaries or
locale state. No output storage or retained native alias is involved.

Two additional invocations reuse each executable to check embedded NUL rejection
in the text and set independently. Separate fixtures check moved text, a moved
set, and an exclusive/shared loan conflict with the original exact diagnostics.
Those ownership cases initialize their buffers with ordinary non-NUL bytes.
All cases extend the existing C11/C17/C23 and ISO/POSIX/XOpen/extensions groups
under strict warnings and ASan/UBSan, preserving the existing header/shard setup.
