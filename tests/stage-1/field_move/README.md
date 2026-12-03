<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Terminal owning record-field transfer

The seed accepts the compiler-needed `(move source/capture)` shape: an ordinary
named Wove owner contains an owning Wove record whose members recursively use
primitive scalars and owned byte arrays. It captures the actual child value,
clears only that child's slot to its existing null-safe empty representation,
and keeps the normal unconditional parent cleanup. Native owners, optional or
indexed projections, and borrowed roots are outside this slice.

The existing root availability guard conservatively makes this a terminal use
of the containing binding. It does not add general per-field partial-move
tracking or change the native language's ownership rules. Whole-binding moves,
parameter handling, constructor/result transfer and cleanup retain their paths.

The source-loader lowering additionally accepts direct owned byte-array fields
and detached parser records containing ordinary record arrays. Those transfers
clear only the selected field, preserving unaffected siblings without adding
per-field loan validation to the trusted seed. `byte-field.wove` is an accepted
seed fixture; the retained-worker fixture exercises sibling reads, nested
parser arrays and balanced cleanup after these transfers.

`terminal.wove` uses the real source/result shape: program/arguments siblings,
a capture with output/trace owners and a nonzero scalar status. Six exercises
cover a compatibility wrapper returning the moved child, local transfers and
no-transfer branches, with both ordinary and early returns. The external C
oracle and shared allocation ledger check all 24 original descriptors/backings,
exact lengths, byte markers, scalar values, sibling lifetime and exactly-once
release order. They do not reconstruct an owner or inspect generated C.

`make test-seed-record-field-move` runs seed-built code against that ledger.
`make test-native-record-field-move` uses the same Wove fixture and ledger with
Make's normal final compiler. The complete seed suite includes the runtime
fixture and narrow rejection controls. Strict O3 ASan/UBSan runs use the same
program and oracle. The original native906/seed rejection receipts remain
separate from later candidate evidence.
