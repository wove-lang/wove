<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native pointer-result offsets

A fixed synchronous C function can attach `(@pragma (c-ext-return-offset input))`
to return an ordinary `(optional u32)` value. `input` names one shared,
nonnullable formal already prepared by `c-ext-cstr` or
`c-ext-terminated-array`. The latter retains every element type admitted by
that existing argument adapter. Native-only fixed operands do not consume Wove
formal positions. Argument and result pragmas may appear in either order.

The native result remains a pointer until the call completes. The compiler
captures it once and converts it before releasing any argument scratch:

| Native result | Wove value |
| --- | --- |
| `NULL` | `None` |
| The selected prepared input's first element | `Some(0)` |
| An interior element of that same copy | `Some(element_index)` |
| Its appended zero terminator | `Some(input.len)` |

An empty input still has a real terminator and can return `Some(0)`. Bytes use
byte offsets; typed inputs use their native element width and alignment.
`Some(input.len)` identifies the appended terminator, without making
`input[input.len]` a valid read of the original Wove view. Every u32 payload,
including zero and the maximum value, remains distinct from absence.

A present result must lie on an element boundary of the selected prepared
object, from its base through its appended terminator. The runtime compares
integer addresses without subtracting unrelated C pointers or dereferencing
the result. Foreign objects, other prepared inputs, original source storage,
misaligned addresses and addresses beyond the terminator fail at the selected
input expression. Equal source bytes or views grant no authority over a
different live copy.

Result conversion and every existing end-out check finish before the first
scratch release. Native errno and the existing cleanup behavior are preserved.
An unused optional binding still performs result validation. Wove's existing
standalone call form remains restricted to void results.

The result has no source loan, pointer or borrowed-result permission. It can
be copied, returned, passed to ordinary Wove optional-u32 parameters, and kept
after the source changes or is dropped. It uses the canonical ordinary option
identity and explicit presence representation.

Raw, mutable, nullable or unprepared selected inputs are rejected, as are
unknown or native-only input names, repeated/malformed contracts, incompatible
result transports, and macro or variadic prototypes. The exact result must
resolve to ordinary optional u32. An adapted native function cannot become a
function value through an unsupported pointer/option ABI. Clang remains the
native declaration and call authority; the compiler does not inspect headers
or audit prototypes. The seed does not need this form until compiler source
itself uses it.
