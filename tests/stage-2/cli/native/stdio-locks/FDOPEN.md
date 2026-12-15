<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

`fdopen` adopts an existing descriptor without duplicating it. A successful
result is the canonical owned `stdio.File`; its ordinary explicit or lexical
`fclose` also closes that descriptor. A null result leaves descriptor cleanup
with the caller. The integer descriptor has no new compiler-tracked ownership:
after success callers must not close or reuse it independently. Native access
mode compatibility, stream positioning rules, errno and feature visibility
remain authoritative. The mode uses the existing checked call-scoped C string.

The native C consumer creates anonymous temporary files with known binary data
and actual descriptors at a nonzero offset. It calls a public Wove export for
normal lexical cleanup, early return, explicit close, failed adoption and `w+`.
The Wove stream must expose the exact adopted descriptor. A separately owned
observer checks that data/length survive `fdopen` (including `w+`, which must
not truncate), and sees the deliberate later write. Descriptor liveness is
queried before any further allocation can reuse its number. The independent
native reference follows the same operations and supplies native errno.
Failed adoption must leave a live descriptor for one caller close; successful
adoption must already have closed it when Wove returns.

Embedded-NUL and invalid-view probes borrow automatic storage. Their native
owner registers an exit handler before validation; the handler checks that the
original descriptor is live and its data unchanged, then closes it. No wrapper
intercepts `fdopen`. Native visibility probes omit this unused state owner;
runtime contexts enable it explicitly through `WOVE_TEST_FDOPEN`. The bundled
fixtures retain strict O3/ASan/UBSan, scalar descriptor/mode type checks and
existing File use-after-close rules.

Full caller-backed `fmemopen` and `setvbuf` still require generic native-owner
retention of backing loans through close. `open_memstream` also retains output
slot addresses; `getline` needs reallocating in/out buffer ownership and counted
access. They remain the separate [stdio lifetime gaps](../../../../../stage-2/llvm-libc/GAPS.md#archived-disabled-material).
