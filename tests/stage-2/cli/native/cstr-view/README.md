<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original-backing terminated character views

The optimized ASan/UBSan native aggregate covers builtin bytes, an imported/renamed authored native char alias, and a bundled-style string.h bridge using canonical Char. Native observations compare the actual original whole/subview address, errno and NUL prefix; the Wove source checks unchanged tail bytes, exactly one helper evaluation, native/literal null, both nullability metadata orders and mutation after the synchronous call. Checked and raw copying controls must still use detached storage and append their own terminator.

One separate build covers a NUL just outside a subview, a present empty view and a nullable present empty view. Each must trap before the callee with the exact authored input span and empty stdout. Static cases reject wide/unsupported native elements, distinct nominal char aliases with equal C spelling, macro/variadic contracts, unmarked null, moved input, escaping local storage and a real shared/exclusive overlap. A malformed callable parameter retains earlier signature-error precedence over the unsupported string-view element.

The contract admits builtin u8 or a resolved Wove native alias whose authored c-type string is exactly char. It does not infer a native typedef's width, inspect a C header, append/copy storage, grant retention or add a new native constructor.

Original mutable modes and independent byte bounds are covered by the sibling
`cstr-view-mutable` group; copying and shared modes retain these controls.
