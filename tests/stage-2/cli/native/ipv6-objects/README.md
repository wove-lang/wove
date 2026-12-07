<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Readonly libc IPv6 objects

Both the installed bundled provider and an equivalent custom header expose
ordinary readonly `let` declarations for `in6addr_any` and `in6addr_loopback`,
using the existing canonical opaque `IPv6` type. No constructor, getter,
initializer macro, native layout or byte view substitutes for either object.

The existing four header shards execute both origins under C11/C17/C23 and
all four feature profiles with strict O3/ASan/UBSan flags. The native oracle
compares true libc object addresses, copies complete native aggregates through
by-value arguments, and compares original integer predicate results. A Wove
helper forwards shared original storage. A mutable local copy can be replaced
without changing either native object. Shared/mutable access remains distinct;
both origins reject an exclusive global loan at its authored source span.

The optional equality program executes only where the actual native header
exposes `IN6_ARE_ADDR_EQUAL`; this is separate coverage, not an assumption that
strict feature profiles expose it. Truth uses zero/nonzero. No network socket,
process-global configuration or new environment setup is involved. Linux
execution belongs to the existing native-header CI shards.
