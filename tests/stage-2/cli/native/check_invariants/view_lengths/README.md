<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Named view length facts

The installed-compiler manifest checks the existing extent authority through
immutable named views. `verified.wove` retains eight bounds over whole fixed
storage with runtime contents, a static table, a literal range and a shared
projection of a mutable view. `unknown.wove` keeps a dynamic range and a field
read after holder replacement unknown.

`typed-mismatch.wove` rejects a known three-element bool view passed to an exact
two-element formal. `mutable-descriptor.wove` protects the existing result-type
rule that prevents even an indirect view copy entering a mutable descriptor
binding; initializer facts therefore remain authoritative.

`runtime.wove` checks the same counts as native values, including bool and
record view formals and a holder replacement. Its deliberately too-short field
bound fails check mode at the authored value while ordinary native builds retain
the existing informational behavior and return 42. The native row uses O3,
strict warnings, ASan and UBSan.

This changes no element admission, borrow permission or runtime representation.
Shared nonbyte view fields are tracked separately in #2283.
