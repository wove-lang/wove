<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Stage 1 seed

The Python seed directly lowers [`stage-2/wovec.wove`](../stage-2/wovec.wove)
and its imports to C. It supports the [subset](../stage-2/LANGUAGE-SUBSET.md)
needed by the compiler sources.

The seed lowers trusted repository inputs. Loan access validation belongs
to the native compiler; the seed preserves the type information, ownership
moves, cleanup and runtime checks required for correct lowering. Unsupported
syntax or missing lowering information may still fail.

```sh
make stage-1
```

The resulting `build/stage-1/wovec` uses the ordinary driver and runtime.
Make invokes its `bin` command to build the next compiler generation.
The seed's standalone lowering cases are in the [case manifest](../tests/stage-1/cases.tsv).

The compiler-needed [terminal record-field transfer](../tests/stage-1/field_move/README.md)
captures an ordinary byte-owning child record and clears only that slot. Parent
cleanup still retires its live siblings. The existing root availability guard
makes this a terminal parent use in the seed subset; it does not introduce a
general partial-move engine or native owner clearing.
