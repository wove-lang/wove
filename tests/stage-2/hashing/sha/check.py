# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise the Wove fixture with published answers and deterministic hashlib oracles."""

import hashlib
from pathlib import Path
import random
import subprocess
import sys


# Compare both raw algorithms, prefix snapshots, resets and incremental continuation in Wove.
def check(probe, label, data, split, chunk, expected1=None, expected256=None):
    one = hashlib.sha1(data).hexdigest()
    two = hashlib.sha256(data).hexdigest()
    assert expected1 is None or one == expected1, (label, "SHA-1 reference")
    assert expected256 is None or two == expected256, (label, "SHA-256 reference")
    prefix = data[:split]
    result = subprocess.run([str(probe), data.hex(), str(split), str(chunk),
        hashlib.sha1(prefix).hexdigest(), hashlib.sha256(prefix).hexdigest(),
        expected1 or one, expected256 or two], capture_output=True, timeout=30)
    assert (result.returncode, result.stdout, result.stderr) == (0, b"", b""), (label, split, chunk, result)


# Fixture rows keep published known answers outside the host orchestration.
def rows(path):
    for line in path.read_text().splitlines():
        if line and not line.startswith("#"):
            yield line.split("\t")


# One compiled fixture serves all vectors and chunk schedules; no native crypto is linked into it.
def main():
    probe, fixtures = Path(sys.argv[1]).resolve(), Path(sys.argv[2])
    count = 0
    for label, message, split, chunk, one, two in rows(fixtures / "cases.tsv"):
        data = bytes.fromhex(message) if message != "-" else b""
        check(probe, label, data, int(split), int(chunk), one, two)
        count += 1
    for index, (algorithm, source, bits, message, expected) in enumerate(rows(fixtures / "vectors.tsv")):
        assert algorithm in ("sha1", "sha256")
        data = bytes.fromhex(message) if message != "-" else b""
        assert len(data) * 8 == int(bits), (source, bits)
        splits = (0, 1, 55, 56, 63, 64, 65, len(data) // 2, len(data))
        split = min(len(data), splits[index % len(splits)])
        chunk = (1, 3, 7, 64, 65, 257)[index % 6]
        check(probe, f"NIST {source}/{bits}", data, split, chunk,
            expected if algorithm == "sha1" else None,
            expected if algorithm == "sha256" else None)
        count += 1
    for length in (0, 1, 2, 54, 55, 56, 57, 63, 64, 65, 119, 120, 121,
        127, 128, 129, 191, 192, 193, 255, 256, 257, 511, 512, 513, 1024, 4096):
        data = bytes((index * 73 + 19) & 255 for index in range(length))
        for split, chunk in dict.fromkeys(((0, 1), (min(length, 63), 64),
            (length // 2, 7), (length, 65))):
            check(probe, f"edge {length}", data, split, chunk)
            count += 1
    generator = random.Random(0x3280)
    for index in range(64):
        length = generator.randrange(8193)
        data = generator.randbytes(length)
        split = generator.randrange(length + 1)
        chunk = generator.choice((1, 2, 31, 63, 64, 65, 127, 257, 4096))
        check(probe, f"differential {index}", data, split, chunk)
        count += 1
    raw, framed = b"abc", b"blob 3\0abc"
    assert all(hashlib.new(name, raw).digest() != hashlib.new(name, framed).digest()
        for name in ("sha1", "sha256"))
    print(f"SHA-1/SHA-256: {count} known-answer, padding, state, chunking and differential cases passed")


if __name__ == "__main__":
    main()
