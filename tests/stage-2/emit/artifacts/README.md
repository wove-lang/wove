<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The Wove writer loads and checks one graph, prepares immutable names and helper
facts, and writes one C/header pair for each reached module plus explicit
structural support when needed. It emits an explicit source manifest. The native
orchestrator compiles every manifest input and the actual runtime source serially
with explicit private object paths, then links the exact object list once. Each
command retains the original working directory. It reads no
C or header contents. Wove verifiers own the behavioral assertions.

Authored module pairs are named `<cached-module-id>.c` and
`<cached-module-id>.h`. The manifest records the matching
`<cached-module-id>.o` basename. Headers and included C fragments have no
primary object. Runtime and product files use their explicit support stems.
These names are independent of execution width, queue slots and future batches.

Both authored artifacts start with a comment naming the defining canonical Wove
path. Support artifacts retain their existing prefixes. Writer controls compare
each real module pair with that file metadata and exercise measured exact-size
and one-byte-short C/header buffers. Separate path controls cover escaped line
breaks, trailing backslashes, trigraphs, guarded output and unsigned measurement
overflow; Clang compiles the resulting comment followed by a native entry point.

Cases cover interleaved by-value generic layouts, shared Wove/native storage,
worker payload owners, generic defining modules, callback captures, snapshot
release callbacks and blocking shared-context workers. Generated programs run
under ASan/UBSan.

The native inline controls reuse the existing separately compiled fixture library
and modes 0, 1, 2 and 3. Shared ordinary native declarations acquire one pointer
slot in their authored bridge owner. The slot uses the native compiler's exact
`__typeof__(&symbol)` type and the existing cached function key in role `P`.
Importers invoke the stored pointer value through the existing argument/result
adaptation. Owner-local calls and macro/projection lowering retain their native
spelling. The selected-role control checks exact selection and ordinary collision
preflight. A combined-unit name plan is rejected by module artifact preparation.

Mode 3 remains a native fixture address control. `native-reference.wove` also
calls the authored `abs` declaration through a native function reference.
The cross-module native-reference case uses a real scalar callback to check
the original translation-local target address across aliases and returned
function values. Adapted and variadic references remain outside the callable
model's current scalar ABI.
