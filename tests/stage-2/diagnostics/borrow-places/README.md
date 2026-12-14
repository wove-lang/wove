<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These fixtures protect `borrow.place_required` at the existing named-place
borrow rejection. JSON and human snapshots retain the original Source24 operand
span, including compact and long borrow syntax, mutable requirements, owning
constructors and imported UTF-8/CRLF source.

The repair binds the returned value before borrowing its storage:

```wove
(let paths (call empty_library_paths))
(call consume (& paths))
```

The mutable repair uses `let-mut` and `&mut`. Both repairs build and return 42.
Earlier target, arity, borrow-opening, invalid-name and unresolved-name errors
retain their exact diagnostics. The separate array-view and computed Carrier-call
rejections retain their existing generic diagnostics.

The stock CLI recipe checks failed check/build/format publication with preserved
inputs, prior output/cache bytes and open read descriptors. A multi-file format
failure also preserves a valid selected file. Existing native Carrier temporary
and move cases retain their original fixtures, compiler flags and runtime checks.
