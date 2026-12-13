<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original native string copies

Both bridge origins expose the original two arguments of `strcpy` and
independently optional `stpcpy`. Destination and source use canonical native
`stddef.Char` backing. The existing typed `through-zero` relation requires a
source NUL within the original view and checks the complete NUL-inclusive prefix
against the original writable destination. The destination need not initially
terminate. Native nonoverlap and valid backing remain the caller's obligations.

One selector replay calls the selected native API on independent destination
storage using the original source. It compares the exact destination-start or
copied-NUL result pointer, every output element and suffix guard, the complete
source and native errno. The data includes a portable nonzero native Char value,
preserving the canonical native type without treating the view as builtin u8.
Source mutation and retirement remain legal while a copied result
keeps only the destination lender; destination mutation and retirement work after
that result's block ends.

The same executable covers exact/larger destination windows, an empty string
with one destination element, a short/empty destination, a source view ending
before NUL, an empty source view and a NUL outside the view. Original argument
effects occur once in destination/source order, including fatal cases. Exact
authored operand spans and the returning-call marker distinguish the outcomes.
Existing wide typed-zero controls continue to own the generic source-address,
whole-wide-element and malformed-relation contracts.

Focused diagnostics retain exclusive borrow form, actual overlap, live result
write/retirement conflicts, builtin-u8 source rejection and an independently
declared same-C-spelled character destination. Optional cases follow Clang's
actual declaration visibility in every standard/feature context, retaining both
bridge origins. The strict ISO Linux control retains the original native
undeclared-stpcpy diagnostic and final native-tool error; Darwin's actual native
visibility is preserved rather than assumed hidden. Native executions keep O3,
ASan/UBSan and strict warnings. Four stock shards own native concurrency, with
one compiler child per staged build.
