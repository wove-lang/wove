<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The header runner's existing library-consumer mode keeps the native reference
direct: `consumer.c` has only `main`, which owns two private Unix stream socket
pairs and calls native `getsockopt`/`setsockopt`. Exported Wove fixture operations
use the bundled or equivalent project byte-buffer declarations. Both routes use
the same native standard, feature profile and sanitizer flags. No external peers,
filesystem socket names, C wrapper functions or extra probe are involved.

`storage.wove` describes actual C `int`/`size_t` and binds `sizeof` as an ordinary
native macro operation. Its `memcpy` aliases discard the native pointer result;
they do not define native functions. Every scalar copy uses the actual complete
object size, and a getter result is decoded only at that exact returned length.
This consumer exercises checked `u8` views with canonical `SockLen`.

The separate `record.wove` caller lends native storage directly. On a
private socket pair it checks the returned length before reading each
value, including an imported alias of the native integer option type.

The consumer compares complete guarded reference bytes and the original native
value-result length, including empty, short and full capacities. It verifies
`SO_TYPE`, `SO_ERROR`, KEEPALIVE enable/disable, invalid descriptors, native raw
status and errno (including success with a preexisting errno), and untouched
suffix/failure bytes. Wove operand markers protect one evaluation in source
order; the original mutable length slot supplies the returned length. Setters
preserve the complete shared input. Native enabled values are compared as native
integers and tested for nonzero without assuming they equal one.

The same common cleanup epilogue closes every acquired descriptor once and
checks it is invalid before any reuse. Separate invocations cover partial setup
and early work; native calls also prove the Wove operations leave borrowed
descriptors live. Bounds failures acquire no descriptors and must trap before
the invalid descriptor reaches C. Source controls separately reject a shared
output, shared length slot, non-native count and non-byte view. Error codes in
the C consumer distinguish acquisition (1–2), setter/state (3–4), getter/parity
(5–10), cleanup (11–13), and the native zero-length setter result (14).
