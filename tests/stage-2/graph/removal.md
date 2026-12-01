<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Expectations after foreign inspection removal

Issue #1452 follows the failed actual-master CI run
[46700712438](https://github.com/wove-lang/wove/actions/runs/46700712438)
at `6f4d0f283946609029560cee9074cc8826722eae`. That tree,
`b90435084dcaea180c6419e0d52ecf6b44732233`, is exactly the reviewed
#1448 tree at `9f98680f51521119e64d66de09edc13b35e44c8b`.
Self-host, Bootstrap and Utilities passed; Runtime, Language, C Interop Native,
C Interop Headers and Native CLI failed. This was not a green master run.

The audit keeps the initial failed observations and runs every Language and
Interop graph case independently, including its original host-selected native
execution even when an earlier text expectation differs. The immediate-parent
producer at `7529aeb400bce3e52a734fc6ae7f500f654cf2a2` reproduces all 545
original oracles in the affected manifests against the same immutable input
files. Paired output observations distinguish the intended emission changes
from runtime behavior. The accompanying [table](removal.tsv) records changed
emission sizes and the unchanged source-control columns.

The changes have separate causes:

- Native type, constant, record-field and prototype proof output was deleted.
  Its corresponding expected text and byte counts change; remaining headers,
  declarations, callback names, source offsets and expressions stay checked.
  The ordered include prefixes retain the math header explicitly imported by
  the stdlib bridge dependency graph.
- Ordinary native calls now permit normal C macro expansion. Destructors use
  explicit function-call spelling, and generated name prefixes no longer come
  from inspecting words inside native type strings. Exact snapshots account
  for those spelling changes while retaining their runtime assertions.
- Four headers used sentinel macros to demand the retired macro-bypass policy.
  Forwarding macros now exercise callability and preserve the original fixed
  arguments, ownership transfers, cleanup counters and runtime traps.
- Native-rejection cases distinguish real Clang diagnostics from C-legal
  conversions or unused trusted declarations. `native-compile` retains the
  latter's compile-only purpose without executing an intentionally mismatched
  contract. Qualifier and incompatible-pointer diagnostics use Clang's own
  warnings promoted to errors; no Wove compatibility proof is restored.
- The small variadic output-capacity case keeps its exhaustion error and
  source span with a smaller buffer after the emitted program became smaller.
  Native type spelling cases now check graph selection and retain their
  declaration/source coordinates rather than demand a C spelling parser.
- Header profile cases no longer expect optional native-record completeness
  errors. Wove selection remains checked, as do the separate Wove misuse cases.
  The bin driver recipes require one exact compile/link command per entry,
  preserving flags, argument boundaries, separate staging directories, output
  preservation and real target observations. Prepared-entry cases also retain
  exact target and compile/link operands for each publication; separate stages
  remain distinct, and input-journal/publication failures stay checked. The
  string-macro constant has one evaluation occurrence after four compatibility
  proof occurrences are removed (paired C sizes 2625 → 2460, source control
  1205 unchanged).

Grouped and foreign-unit framing remains Wove graph/emitter/native-link
coverage. It keeps byte framing, serial-versus-split execution, wrapper
definitions, shared-call ownership and retention spans. Native ownership comes
from exact object symbol records, including the authored assembly link name;
no C identifier search infers which unit owns a call. Both native builds use
`-fno-builtin` so the libc call boundary remains observable in their objects.
The private foreign emitter's remaining macro rejection is removed. C-legal
wide formals, legacy prototypes and macro calls have matched behavior checks;
an invalid native arity still fails in Clang before linking.
