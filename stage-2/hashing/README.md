<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# SHA byte digests

`sha256.wove` is the SHA-2 choice for new library integrity records.
`sha1.wove` provides standard SHA-1 for explicit legacy compatibility.
These are original portable Wove implementations of [FIPS 180-4](https://csrc.nist.gov/pubs/fips/180-4/upd1/final), with fixed initialization/round constants and no native crypto or host I/O.

| Algorithm | State / constructor | Incremental input | Finish on a copy | Whole input |
| --- | --- | --- | --- | --- |
| SHA-1 | `Sha1`, `sha1` | `sha1_update` | `sha1_finish` → `[]u8{20}` | `sha1_digest` → `[]u8{20}` |
| SHA-256 | `Sha256`, `sha256` | `sha256_update` | `sha256_finish` → `[]u8{32}` | `sha256_digest` → `[]u8{32}` |

Update takes a mutable state reference and a shared byte view. Empty updates
preserve state. Finish leaves the state available for another finish or later
updates, following the existing BLAKE2b convention. Construct again to reset.
Digests are raw bytes in standard big-endian word order. Inputs are byte-oriented
messages shorter than 2^64 bits; the state retains a 64-bit byte count for the
standard length field. State, buffering and compression schedules use fixed arrays.
The shared `sha32.wove` module only encodes/decodes words and message lengths.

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
