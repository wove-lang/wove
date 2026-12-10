<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Generic native typed arrays

The user header supplies genuinely polymorphic typed-pointer copy and identity
macros. Matching concrete and generic declarations exercise mutable output and
shared input arrays of builtin i32, a nominal native double alias and a complete
native record. Native mutation reaches the caller's original backing; distinct
and repeated shared views preserve address identity. Full and compact element
spellings use the same checked specialization and descriptor transport.

Both programs also exercise an empty destination against the literal one-element
bound. Paired generic/concrete source failures protect readonly access,
overlapping exclusive/shared loans and exact native alias identity. Additional
failures keep native owners, scoped values, Wove records and the existing concrete
builtin-f64 restriction closed. A native-record macro deliberately specialized
with i32 reaches Clang and fails there, preserving native semantic validation.

All executing native controls use strict C17/O3/ASan/UBSan. They check values,
aliases, permissions and authored failure spans without inspecting generated C
names, byte lengths or module counts. No callback, collection provider,
element-size relation or callback source authority is introduced.
