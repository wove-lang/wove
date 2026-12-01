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
producer at `7529aeb400bce3e52a734fc6ae7f500f654cf2a2` reproduces all 561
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
- Fixture headers used sentinel macros to demand the retired macro-bypass policy.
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

Numbered-unit capacity controls retain one-unit equality and native execution at
both the old successful buffer (1333) and the old failing buffer (1332), plus the
new exact-size buffer (781). The unchanged parent emits 1333 bytes; the actual
post-removal producer emits 781. A 780-byte buffer still returns the exact
exhaustion error and original span. All other capacity-bearing rejections remain
unchanged.

The numbered harness compiles every framed C source even when it has no expected
exported generated symbols. Framed headers are materialized separately. Symbol,
data, worker and import expectations must name an emitted C source; every object
still receives exact ownership checks and participates in the link. This fixes
two owning-worker cases that previously linked only their ledger source when
`symbols` was empty; their emission bytes are unchanged across the removal.
The manifests now name the exact nine and twelve exported Wove functions in
those objects.

Dependency-recovery fixtures keep the original moved-value, loan, sibling-error
and valid-provider cases. Selecting an unused trusted native declaration now
succeeds without querying its header availability. New missing-Wove-selector
cases require both the selector error and the independent sibling type error,
including exact human and JSON spans. Float macro fixtures retain the math header
and dependency order declared by their Wove bridges, including the float bridge's
`LongDouble` import, instead of requiring native-driven header pruning. Unused
hidden Darwin library-validation declarations likewise succeed; actual native calls and
instantiated layouts remain Clang's responsibility.

The broader CLI audit retains each original per-case failure rather than stopping
at a manifest's first stale oracle. Removed null/type/field/constant proof
fragments are now explicitly absent, while ordinary evaluation expressions,
offsets, runtime comparisons and Clang failure cases remain checked. C-legal
native enumerators retain the Wove range-conversion trap at its original span.
Unused malformed or hidden native type spellings remain opaque at check-only
selection; Wove ownership and pragma-shape errors keep their exact diagnostics.

Formatter caller fixtures now require the exact refreshed metadata when an
obsolete native admission requirement was the only reason refresh was skipped.
All remaining byte, mode, inode, outside-file and publication checks are retained.
Timing recipes require the ordered canonical compile-link phase and preserve
source errors, argument positions, discovery/testing phases and normal streams.
The incremental build sentinel uses the existing standalone FNV fixture after
the retired numbered-header target was removed.

Header contracts distinguish a successful unused declaration from a real Clang
failure while classifying a native alias needed for lowering. Those failures
require native error text and the exact trailing Wove tool diagnostic/span.
Optional header cases use a bounded manifest-row identity and fixture stem in
their isolated path. This prevents duplicate fixture names and long prerequisite
lists from colliding or exceeding native filename limits. The stddef macro-presence query uses the explicit identifier
`unreachable`; the Wove fixture still invokes the function-like macro normally.

The four snapshot/initializer/fixed-operand families retain all 436 original
cases and add three native bin controls. Their 439 final cases preserve all
131 explicit and 18 legacy runtime expectations, exercise 13 additional
C-legal conversions, and retain 58 real Clang failures. Their finite external
call contracts require one complete native invocation and the original flags.

Null-value fixtures keep Wove misuse diagnostics and real pointer-conversion,
missing-name and link failures. Nested null casts and a function-macro token
with a native enumerator use their ordinary C meaning. Context-dependent
native promises compile without a Wove header audit; cases that intentionally
supply an invalid pointer are not executed. The existing physical-line positive
control follows line 3 after proof rows disappear and still returns 42. A debug
success declares exactly one retained main C file and one runtime C file using
bounded filesystem patterns; duplicate or unrelated C artifacts still fail.
