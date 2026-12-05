<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native signal messages

Darwin's psignal number is unsigned int; glibc uses int. Target-selected
MessageSignal preserves that native scalar domain for both bridge origins.
Null, empty, ASCII and UTF-8 prefixes compare complete stderr bytes and seeded
errno with independent native calls for ordinary and unrecognized signals.
Messages are not reconstructed or matched against hardcoded locale text.

The fixture temporarily redirects its own process stderr into exclusively
created relative files, restores the original descriptor and removes only its
owned captures. Normal and early-active-redirection paths share cleanup. No
signals are delivered and no handlers, masks or locale settings are changed.
Typed cases reject bad numbers and prefix element types; embedded NUL must fail
in the checked-string argument before psignal entry, without redirection.

A native value observer also checks the complete MessageSignal number, including
its upper native bound, because unknown-signal text can omit the number. Darwin
uses all four profiles; strict glibc contexts retain Clang's psignal diagnostic.
[Darwin contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/psignal.3.html) · [glibc contract](https://man7.org/linux/man-pages/man3/psignal.3.html)
