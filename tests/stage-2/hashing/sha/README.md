<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# SHA-1 and SHA-256 behavior

`make test-stage-2-sha` builds one Wove fixture with the public final compiler.
`check.py` supplies external known answers and deterministic Python `hashlib`
oracles; all digest, state and chunking assertions execute in the Wove fixture.
The implementation links no native crypto library.

`vectors.tsv` retains all 65 byte-oriented ShortMsg cases for each algorithm,
plus the first and last LongMsg case for each: 134 NIST CAVP CAVS 11.0 records.
`provenance.jsonc` records the original archive URL, SHA256 and complete response
file hashes. `Len` is in bits; the zero-length `Msg=00` placeholder supplies
zero bytes. The message and expected digest values retain their original order.

`cases.tsv` adds the empty/abc and standard multi-block messages, binary 00/FF,
all byte values and explicit Git blob headers. The blob rows split at the header
boundary, so prefix then payload must match the one-shot framed digest. The raw
abc/empty cases independently establish that raw payload digests differ. This is
a blob-framing control, not a Git downloader or complete object verifier.

The deterministic cases cover padding at 55/56/63/64/65 bytes, later padding and
block boundaries, up to 8192-byte messages, single-byte and uneven fragments,
empty updates before/between/after data, independent whole-input state while
another state is active, repeated finalization, continuation after finalization
and resetting a reused state. A direct length-encoding control covers the
2^32-bit carry and the maximum byte-oriented message length without constructing
an enormous test buffer.

Fixture return codes identify the boundary: 1 length encoding, 2 prefix answer,
3 repeated finish, 4 whole-input answer, 5 continuation, 6 reset, 64 malformed
fixture invocation. All successful cases require empty stdout and stderr.
