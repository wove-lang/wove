<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original native context experiment

This is the internal prototype for [#1099](https://github.com/wove-lang/wove/issues/1099)
and native certificate port [#1132](https://github.com/wove-lang/wove/issues/1132).
The explicit experiment remains available. Production `--jobs N` with N greater than one can now
use the same complete certificate for ordinary executable graphs, with a
private exact-input witness retained through object compilation, linking
and publication. Default, disabled-parallel and one-job builds avoid it.

The Wove planner starts with the native dependency catalogue and closes each
candidate over its exact checked signatures, layout fields/elements, ownership
helpers, and canonical module-storage declarations. Unknown requirements, native
scalar aliases, native layouts/owners and worker adapters keep a body in the
original context. Pure callers can still call a retained Wove implementation
through its checked Wove signature.

The filtered interface uses the normal type, member, function-name, signature and
ownership writers. It declares shared Wove objects and erased heap-slot callbacks;
only the original native context defines their addresses. Inline take/drop and
occupancy helpers remain local. The original native source keeps its header order
and `main.c` pathname. Body units include this interface and the embedded runtime
header, using `-ffreestanding` to obtain Clang resource declarations. Clang may
still read SDK metadata; the body include trace must contain no SDK declaration
headers.

An explicit `WOVE_CONTEXT_PLAN=1`, `WOVE_CONTEXT_UNITS=1` or `4`, and
`WOVE_CONTEXT_HEADER=build/context-experiment/context-interface.h` stages the experiment
in a caller-owned test directory. `WOVE_CONTEXT_FACTS=1` additionally requires
three bounded Clang observations: canonical serial C at the same `main.c` path,
the retained native context, and the isolated interface. One generated record
batches qualified signatures, underlying primitive types, runtime ABI, exact member types/offsets,
layout size/alignment, and owning fixed/heap-slot dimensions. The request sequence has
begin/end markers, and the reader rejects missing, extra, attributed or truncated
facts. Clang's two printed spellings of the built-in Boolean type are normalized.
The exact selected frontend option bytes are retained with the experiment.

`closure-interface` reports a completed Wove interface and, when requested, a
matching ABI batch. This report alone is not build admission. Adding
`WOVE_CONTEXT_CERTIFICATE=1` requires those same three ABI batches and runs the
complete Stage 2 Wove certificate. Its `closure-certificate` row records the
transport status and failed proof rule separately from declaration/definition
counts. Tool execution failure is status 4; unusable bounded evidence is status 5.
The independent test-only `certify.py` oracle compares the generated declarations, bodies, helper uses,
storage definitions and runtime implementation after preprocessing each actual
unit. Token boundaries, strings, literals, attributes and operative directives
are preserved. The only permitted differences are the emitter's explicit
storage/callback linkage changes, added exact prototypes, and redundant grouping
around a single integer literal. Every original storage object needs an actual
definition. Repeated static-inline helpers must have no local static/TLS objects
or string identities, and their names may only occur in direct calls. Erased
callbacks always have one definition. Body units reject untracked code/storage;
the retained native declarations and directives must remain identical. Packing and diagnostic scopes must return to their
baseline before generated declarations; unknown pragma effects and unproved
source-location or compile-time-knowledge builtins decline.

Each preprocessing capture has an EOF sentinel and rejects clock-dependent C
macros. The same preprocessing calls emit bounded dependency graphs so forced
includes cannot disappear from the header evidence. The selected Clang driver
reports both its resource directory and SDK root; only structured metadata at
that exact SDK path is exempted from the body declaration-header rule.
Dependency labels can be relative to the working directory or to Clang's
sysroot, whose default is `/`. Both existing candidates are retained, including
when stripping the default root removed an absolute path's leading slash. A
small real-Clang manifest checks these encodings and rejects missing inputs.
Source bytes and reported regular include files are checked for changes.
The native inventory retains complete file bytes and compares them exactly,
without using hashes as identity. It admits at most 4,096 distinct regular
input paths and less than 64 MiB of retained input bytes; each transport capture
must also be smaller than 64 MiB. Exhausted bounds decline the experiment.
The collection path uses native file and process bridges throughout,
and every temporary observation
restores the actual compile source. The test runner requires both ABI and
use/context evidence before compiling or linking experimental units. The normal
compiler continues publishing its canonical one-unit C and ordinary artifact set.
Failed evidence never selects the experimental objects.

Run the focused manifest with:

```sh
make test-native-context-interface
```

Inputs, C flags, expected membership, failure cases and symbol patterns live in
`cases.jsonc`. The cases use regular files with literal names. They cover nested
ownership and callable layouts, shared storage, a single native static counter
called across units, original-root/include-depth checks, pinned real native
layouts, incomplete/changed/failed ABI observations, changed pragma/counter
evidence, source-location builtins, and redirected native-owner cleanup.
The certificate manifest also checks lost definitions, cloned static state,
function-address identity and changed native declarations. A real Wove case
rejects a forced C include named `SDKSettings.json` while preserving its normal
38 result. The intentional counter extension has a fixture-local warning setting
for Clang 22.
Successful parts are linked and executed with ASan/UBSan and an allocation ledger;
the erased callbacks have exactly one definition. An invalid native declaration
keeps the ordinary diagnostic, executable and retained C; matching ABI facts
alone never mean that the native program is valid.

For compiler-build measurements, first build the compiler and copy fixed inputs,
then run the development harness:

```sh
make self-host
context_source=$(mktemp -d build/context-source.XXXXXX)
mkdir "$context_source/build"
cp -R stage-2 runtime "$context_source/"
cp build/version.txt "$context_source/build/version.txt"
python3 tests/stage-2/native_context/experiment.py \
  build/stage-2/wovec "$context_source" build/context-experiment
```

`experiment.jsonc` selects the fixed C configuration and three repetitions of one
and four body units. The runner retains command logs, sources, objects, exact
frontend/tool counts, ABI/use-proof cost, unit sizes, normal/split build times,
self-emitted C comparisons and smoke results. Object compilation is sequential;
this experiment adds no process scheduler or cache. The output directory must be
new. Results from a cross-link are not evidence that the compiler ran on that
target.

Production uses this complete gate in the existing bounded object runner, with
the original native context first and body units afterward. A private witness
retains the explicit selected launch pathname and resolved executable identity/edit
times, exact option/context bytes,
and every certified input's native identity/edit times and complete bytes.
Every certificate and staged job uses that bound pathname while retaining the
configured program in argv[0]. Bare PATH, relative components and explicit paths
use the same transport. An unlaunchable first candidate declines before admission
instead of certifying a different PATH fallback executable.
Checks before objects, after draining them, after linking, and at deferred
publication detect observed changes without repeating AST or preprocessing
observations. Real object dependency graphs must remain within that admitted
physical input inventory, including when a new include wins search order.
The jobs read live includes: before/after observations are not a
continuous filesystem snapshot guarantee. A changed input fails preparation;
an unchanged ordinary tool failure retains canonical checked C for inspection,
as the serial path does. Neither path publishes native-only C as retained C.
The `production/` manifest covers public opt-in, profile/one-job/disabled gates,
ordered objects/linking, mutations and failure cleanup. Worker adapters and
unproved source-context effects remain conservative serial fallbacks. This
partitioning work enables no additional native bridge declaration.

The pure native certificate reader lives in `stage-2/clang/context/`. It retains
byte spans in contiguous token/declaration tables, indexes complete keys with
full equality after hash lookup, and consumes each part before releasing its
scratch. It compares the complete ordered native context, every generated
observation and required definition, and permits duplicated inline helpers only
without persistent state, string identity, or address-sensitive uses. The
normalizer admits only the reference's literal grouping, object/prototype linkage,
and explicitly enumerated callback changes.

`core/check.py` builds the native readers through `wovec bin`, checks complete
token/declaration streams and certificate decisions against the independent
Python reference, and builds a shared-source smoke fixture through the Python
seed. `core/cases.jsonc` owns fixture configuration; `core/semantics.jsonc` adds
normalization, completeness, builtin, counter, and pragma cases. The core accepts
already captured bytes. `capture/check.py` checks the real default-root dependency
cases through the native collection and freshness modules. The integrated
manifest additionally exercises failed preprocessing, missing EOF evidence,
truncated DOT output, and comment-only changes to a snapshotted runtime header.
The compiler invokes Clang only; Python remains outside the installed compiler
as the independent fixture driver and oracle.

For gate-only measurements, compile `capture/replay.wove` through the ordinary
native CLI with `--cflag=-O2`. It consumes only the graph-derived staged sources
and witness already produced by the compiler experiment; it does not discover
or partition a graph. Run `measure_certificate.py REPLAY CONTEXT_HEADER 1` (or
`4`) with `CLANG` set to the selected executable. The runner gives each native
and Python gate a fresh measuring process, preserves the input hashes, checks
byte-identical preprocessing captures, records actual Clang/ABI/capture counts,
and writes `certificate-measurements.json` beside the staged inputs. Native gate
measurements include the three ABI batches; the Python reference consumes their
previously verified status. These measurements exclude object compilation, linking
and the process-scheduling work tracked separately under #218.
