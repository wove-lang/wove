<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compiler hashing

The [pinned library](../../vendor/wove-lib/hashing/README.md) provides
FNV-1a, BLAKE2b-256, SHA-1 and SHA-256. Import each algorithm by directory,
for example `(use wove-lib "lib:hashing/blake2b" (only blake2b_digest))`.

[`blake2b.wove`](blake2b.wove) frames compiler identity fields and converts
the raw 32-byte digest to 43 Base62 digits with [`base62.wove`](base62.wove).
[Module names](../emit/naming/token.wove) encode just the first 12 bytes
without leading zero digits. FNV-1a callers supply their own seeds and
separators for lookup fingerprints.

The [SHA probes](../../tests/stage-2/hashing/sha/) check standard byte digests
and incremental updates against independent vectors.

These functions hash exactly the supplied bytes. A Git blob object hashes
`blob <decimal byte length>` followed by NUL and the payload, so its object ID
is distinct from a raw file digest. The [Git hash transition document](https://git-scm.com/docs/hash-function-transition)
also describes different reference encodings for other object kinds. These
modules implement neither Git object conversion nor Git's hardened SHA-1
collision detection, and do not select a fetch/cache configuration.

The implementation and fixture code use this repository's MIT OR Apache-2.0
license. No third-party implementation source was copied. Tests retain the
provenance of selected numeric NIST CAVP vectors separately; passing these
fixtures is not a NIST validation claim.
