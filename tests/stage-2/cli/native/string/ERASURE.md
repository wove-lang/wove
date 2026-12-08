<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

`explicit_bzero` is a Linux-only optional native `<string.h>` declaration. It
borrows a mutable byte view synchronously, checks the original-width `Size`
count against that view, and returns native `void`. It uses the existing
`string.Size` identity in both bundled and equivalent user declarations.
Clang retains authority over native feature visibility; no substitute erase
implementation or declaration audit is involved.

The ordinary native declaration query selects the C consumer when the header
exposes the function. Through the public Wove library ABI it requests zero,
one, six and thirteen bytes from a thirteen-byte view inside a fifteen-byte
allocation. Known binary contents include NUL and high-bit bytes. A separate
native erase and explicit byte expectations check the erased prefix, the
untouched tail inside the supplied view, both outside guards and errno.
The zero request retains valid nonempty backing; it does not claim that a
null native pointer is valid. A subsequent Wove write proves post-call reuse.
The same native contexts use strict O3, ASan and UBSan.

Separate controls reject shared output and a native signed-size count, and
trap both an ordinary descriptor overflow and the native `size_t` high bit
before entry. Those fatal probes use automatic storage. Linux ISO, POSIX and
X/Open visibility failures remain native Clang diagnostics after a successful
Wove source check. Darwin checks the explicit platform exclusion.

The [native contract](https://man7.org/linux/man-pages/man3/explicit_bzero.3.html)
prevents the requested erase from being elided. This observation fixture proves
the requested storage was erased; output alone does not establish optimization
resistance or erasure of other copies, temporaries or registers.
