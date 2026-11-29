<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native byte snapshots

```wove
(fn read_bytes
	(:pragma (c_snapshot bytes (until 0 CHAR_MAX) (lifetime stable)))
	(params)
	(returns (optional (owned-array u8))))
```

This contract adapts a native `char *` or `const char *` result. The bytes
are copied without text decoding or sign extension. The resulting owner
includes the first matching sentinel. `until` takes one or more decimal
byte values from 0 through 255, or `CHAR_MAX` evaluated under the native
call's target and flags. Decimal literals retain their decimal meaning
when they contain leading zeroes. Native `char` signedness remains a
separate fact; the owned representation always contains unsigned bytes.

`(lifetime stable)` is required. It promises that the source remains live,
readable and unchanged through both the scan and complete copy. The source
must be readable through a listed sentinel, or through the supplied bound
if no sentinel appears first. Neither the runtime nor compiler infers an
extent, acquires a lock, or prevents concurrent foreign mutation. The
provider and caller must arrange any necessary synchronization. Arguments,
native owners and converted argument scratch remain live through the
adapter. A Wove source loan cannot be moved or destroyed before that copy.

An optional `(bound N)` limits reads to `N` bytes, including a possible
sentinel. `N` is a decimal literal in 0 through 2147483647. With bound zero,
a present native pointer traps before its first byte is read. Without a
sentinel inside the bound, the call traps before reading the following
byte. An omitted bound requires the explicit sentinel readability promise;
it does not assume that data beyond a sentinel is readable. The adapter
checks the owned descriptor's length limit before each read and checks
allocation success before copying. A result too large to represent or
allocate traps at the original call span. An unrepresentable bound is an
invalid source contract.

A native null pointer produces `none`, including under bound zero. A
present first-element sentinel produces a present one-byte owner: its
payload is empty, and the sentinel still distinguishes the termination
form. Allocation failure is a trap, not `none`. Successful snapshots
preserve the native call's `errno`. The returned allocation has independent
ownership and remains valid after the native source changes or its owner
is released.

Only selected declarations are checked. Native result validation reuses
the complete preamble batch used for fixed operands in `cc --check` and
`bin`; it adds no per-getter frontend. A `c_macro` result is captured once
and asserted beside its actual expansion, so typed, literal, type-token
and member-token operands retain their original meaning. If byte macros
are selected, the same batch checks the ordinary serial C unit containing
those expansions; function-only contexts keep the preamble-only check.
The private validation and ordinary emission use identical macro context.
Function availability remains a separate check. Bundled and project bridges use the same parser, native
assertion, copy implementation and loan rules.
