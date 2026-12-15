<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Unlocked bulk stream I/O

The stock header reader checks the actual optional `fread_unlocked` and
`fwrite_unlocked` APIs through bundled and project bridges. Both use canonical
stdio `Size` operands and `File` ownership with the existing checked byte-product
contract. Availability is observed by Clang in every standard and feature profile;
absent profiles must fail native compilation without publishing an executable.

Native references operate on independent fixture-owned streams under caller-held
locks. Binary data, zero operands (including native `SIZE_MAX` paired with zero),
exact-fit original subviews, short reads and real I/O errors preserve raw item
counts, errno, indicators and successful positions. Partial-item read contents
remain native-defined. Full input preservation and output canaries are checked.
The scalar result outlives buffer reuse, joined threads observe lock release,
and each stream owner closes before another allocation can reuse its descriptor.
An early return shares the same unlock and owner cleanup epilogue.

Dedicated runtime failures reject a product larger than the original subview
while still fitting its backing, and products that would overflow native Size
in either operand order. Native calls are exercised with strict warnings, O3,
ASan and UBSan wherever the actual APIs are available.
