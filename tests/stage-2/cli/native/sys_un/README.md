<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native Unix-domain address fields

The existing header runner builds bundled and equivalent project providers
under all C11/C17/C23 and ISO/POSIX/XOpen/extensions contexts. The independent
native consumer derives the real `sun_path` capacity, reads every byte and
checks the actual family. Wove constructs the complete object, writes a short
terminated pathname, accesses the last valid byte, copies the native object and
mutates one copy while preserving the other. Helpers forward the same shared
record and exact canonical `stdio.Char` element.

Darwin's separate length fixture writes the optional native field through its
own `Length` identity. Linux instead builds an explicit missing-field control,
preserving ordinary Clang diagnostics. A length value cannot substitute for
`Family`, and a Wove `u8` cannot substitute for the native `Char` element.
Sanitizer cases use the same public compiler path and native oracle.

All capacities and native field observations belong to the native fixture.
No C text is inspected and no bridge compatibility audit is performed. The
provider contains no platform capacity, wrapper or implicit address length.
The pathname case calls `bind`, `connect` and `sendto` with an
invalid descriptor. It creates no socket or filesystem entry. A local
`getnameinfo` service query returns the pathname on glibc and `EAI_FAMILY`
on Darwin. A leading zero or an unterminated field fails before dispatch.
The first call passes the full size. The remaining consumers use the
same object's direct `SUN_LEN` measurement. A standalone scan rejects a
missing terminator before entering the macro. Another record of the
same type cannot supply the length.
