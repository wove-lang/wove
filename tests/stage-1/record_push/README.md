<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Owned append storage and cleanup

The original binding fixtures and the mutable-field fixtures share the same
independent allocation ledgers. Normal and early-return cases retain two
existing payloads while a moved third payload forces backing growth from two
slots to four. The normal case appends a fresh fourth record without another
growth. The ledgers require the original array descriptor, retirement of the
old backing only, and exactly one later drop of each payload and descriptor.

`field-common.wove` initializes the original array through its mutable binding,
then transfers that owner into `Store`. Helpers append through `(mut Store)`;
the caller observes the updated field and unchanged neighboring marker. Reads
lend the owning field as a view. No field is copied or moved out of its record.
The existing constructor counter checks each operand's once-only evaluation
and source order. The empty case appends into the existing initial backing.

`field-bytes.wove` covers the existing byte-row append representation separately
from owning record slots. Immutable and shared field fixtures retain the seed's
existing writable-place rejection; the seed does not add a borrow checker.

The seed manifest executes its subject directly and with the tracked runtime.
`native.tsv` runs the same binding and field behavior through the normal final
compiler and the existing public-emission allocation-ledger runner. The native
fixture assertions and tracking headers are shared unchanged.
