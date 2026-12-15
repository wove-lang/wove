<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Descriptor duplication

The stock header runner checks both bridge origins in every C11/C17/C23 and
feature context. Clang function-address probes select actual optional dup3
execution; absent Linux contexts retain native diagnostics and no executable.
Before macOS 27, both declarations exclude dup3 at its authored Wove import.

The native oracle creates separate actual/reference pipe pairs. Wove passes the
original source, already-open target and full native flags to dup3. Native dup3
provides the reference result, errno and descriptor flags; nonblocking pipe I/O
proves replacement or preservation without using inherited descriptors. Cases
cover zero flags clearing CLOEXEC, O_CLOEXEC, an invalid O_CLOEXEC|O_NONBLOCK,
and same-descriptor rejection. Dup2 supplies the distinct-target and same-fd
baseline under the same native observation scheme.

Owned contexts close every created descriptor on setup failure, normal exit and
Wove early return. The observer never substitutes a duplication operation.
O3 ASan/UBSan and final live-resource/close-result checks protect cleanup. Two
focused type cases retain exact primary anchors and useful reasons; the arity
case retains its exact primary generic rejection.
Existing pipe2 deployment/extent controls remain in native_arrays/cases.tsv.
