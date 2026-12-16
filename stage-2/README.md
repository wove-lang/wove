<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Stage 2 compiler

The self-hosted compiler lives in this directory. The shared graph checker
and C emitter use the [seed language subset](LANGUAGE-SUBSET.md). For
application code, use the [Wove quick reference](../QUICK-REFERENCE.md).

## Source scanner, tree reader, and renderer

The semantic tree normalizes compact fixed-array types such as `([]u64 4)`
to the existing `([] u64 4)` form, including nested element prefixes. Raw
source trees retain the original token spelling for formatting and spans;
element identity, extent validation and storage admission remain with the
ordinary type readers.

Bracket ranges such as `bytes[start..end]` normalize to the existing
`[]:range` operation with receiver, start and end operands in source order.
The delimiter cache reserves both endpoint subtrees before construction;
quoted text, metadata and nested endpoint delimiters retain their own roles.
Raw trees and formatting keep the authored bracket spelling. Scalar planning
retains the canonical `u32`, backing, bounds, permission and lifetime rules.

Call `source_diagnostic` once on the shared byte slice before tokenization.
The admission check covers the entire view, including bytes in quoted metadata.
Pass the same bytes to `scan_token` after a successful check.

`scan_token` reads one token from a shared byte slice. Start with an `i32` cursor
of zero and use each token's `end` as the next cursor. A cursor from zero through
the slice length is valid. The runtime rejects cursors outside that range.

Each `Token` carries a `u32` kind and an `i32` half-open span, `[start, end)`,
relative to the supplied slice. The scanner uses the seed's whitespace set
for both skipping separators and ending bare atoms. Separators consume their
UTF-8 byte widths. A bare atom also stops at a parenthesis, semicolon,
apostrophe, double quote, or backtick. Bare atoms have kind 1. Opening and closing
parentheses use kinds 40 and 41. An unquoted semicolon produces a one-byte lexical
error of kind 3. End of input has kind 0 and both offsets equal to the slice
length.

A double-quoted string is kind 2. Its raw span includes both quotes and
preserves the original spelling of JSON escapes and Wove's `\0` escape.
A raw byte below `0x20`, an invalid escape, or a
missing quote gives error kind 3. The error starts at the opening quote and
ends just after the offending byte or at the view end on truncation.

String and character tokens can contain semicolons.

A raw backtick string also has kind 2. A doubled backtick belongs to the
string and a single backtick closes it. Use the opening byte to distinguish
the string spellings. The span keeps both delimiters, all doubled backticks,
and the original physical line endings. The scanner preserves literal
backslashes, quotes, and semicolons inside backticks. If the view ends
before a closing backtick, the error span starts at the opener and ends at
the view boundary.

A single-quoted character has kind 4. Its span includes both quotes. The
scanner reports an invalid payload or escape at the literal and stops an
unterminated character at the end of its line or view.

The `error` field of a token is zero on success. Error tokens use kind 3
and carry a primary span with a numeric failure code.

| Code | Failure |
| --- | --- |
| 1 | Unexpected delimiter |
| 2 | Unterminated literal |
| 3 | Invalid or incomplete escape |
| 4 | Raw control byte in a string |
| 5 | Invalid UTF-8 |
| 25 | Character payload does not represent one byte |

`source_diagnostic` reports code 5 with a one-byte span at the first
invalid sequence and code 0 for a valid view. `admit_source` exposes the
same check as a scalar offset, with `-1` on success. A stream stops at
admission failure, its first lexical error, or one EOF token.

`source_position` maps the start of a token or diagnostic to one-based
line and column. Pass the parent source, the view's starting byte offset
within it, and the view-relative span start. LF, CR, and CRLF each count
as one line break. Columns count Unicode scalar values, including tabs.
Each malformed byte in an earlier part of the parent uses one column.

The first-byte helpers `source_offset` and `source_kind` find the first
significant byte from cursor zero. `source_kind` returns 0 at EOF, 40 or 41
for a parenthesis, and 1 for every other leading byte.

`check_source_form` validates exactly one top-level tagged form. Each opener
requires a bare tag as its first token. The following children can be bare
atoms, quoted tokens, or nested forms.

The result gives the real root's span, including its closing parenthesis,
and the number of rows needed for the source tree. Count one synthetic source
root and one row for each opener, bare atom, or quoted atom.

A failed check returns zero rows and the original diagnostic span. Lexer and
admission errors retain their original codes. Structural checks use the following codes.

| Code | Failure | Primary span |
| --- | --- | --- |
| 6 | Expected a root form | The first token, or EOF for empty or whitespace-only input |
| 7 | Expected a bare tag | The significant token that followed the opener |
| 8 | Unexpected closer | The closer without a matching opener |
| 9 | Unclosed form | The innermost unmatched opener |
| 10 | Extra input after the root | The first extra significant token |

`build_source_tree` takes the same admitted source view, its successful
`FormCheck`, and a writable `(mut ([] SourceNode))`. It checks capacity
before writing. On success it fills exactly the counted rows in source
order and returns the original check. Short storage returns code 11
with the real root's span.

Row 0 is the synthetic source root and covers the entire view. Node kinds
are 0 for that root, 40 for a parenthesized form, 1 for a bare atom, 2 for
a string, and 4 for a character. Each row carries a half-open byte span and `parent`,
`first_child`, and `next_sibling` indices. An absent link is `-1`. A form
spans both parentheses and has its tag as its first child.

After building the tree, call `check_source_metadata` with the original source
view, successful check result, and shared node slice. Each metadata entry
keeps its order, parent link, spelling, and original byte span.

| Code | Failure | Primary span |
| --- | --- | --- |
| 12 | Invalid head spelling | The head atom |
| 13 | Misplaced metadata entry | The at-sign-prefixed head atom |
| 14 | Retired `with-meta` or `meta` form | The head atom |
| 19 | Missing or invalid module name | The module form or invalid name operand |
| 22 | Missing or invalid function name | The function form or invalid name operand |

`render_source_tree` takes the original byte view, its built and validated
shared node slice, and a writable byte slice. It walks the tree links in
source order and copies each token's raw bytes, including parentheses,
metadata entries, quoted escapes, physical line endings inside raw strings,
and complete bracket and receiver chains. Between those spans it keeps
existing line breaks as LF, with one tab per enclosing form. A standalone
closer aligns with its opener. On the same line it uses one space between
tokens and keeps the interior edges of parentheses tight. It joins heads
to their openers and adds one blank line before each function declaration
after the first token. Layout around the outermost tokens is discarded.

The installed formatter enables all layout rules by default; `--no-defaults`
disables the built-in baseline while explicit per-rule settings take precedence.
The raw source renderer remains independently configurable.

The renderer lives in [source/format/render.wove](source/format/render.wove),
with layout and type-spelling helpers beside it.
`render_source_tree_with_options` accepts `RenderOptions`. Its zero value keeps
the same layout as `render_source_tree`. With `metadata_lines` enabled, every
metadata entry starts on its own line and a following operand starts on the next
line. Metadata retains its authored position and payload spelling, including
unknown, nested, interleaved and trailing entries. Enclosing closers may stay attached.

With `group_uses` enabled, consecutive `use` declarations form a group in their
original order, with one
declaration per line and one blank line before and after the group. The final
group is also separated from its enclosing closer. Groups stay in their authored
declaration containers; a `use`-tagged form inside metadata is ordinary payload.

`function_lines` starts each direct field after a function name on its own line.
It preserves field order and nested layout, and applies only to actual function
declarations, including native declarations and disabled declaration groups.

`body_lines` starts each direct statement inside a Wove function, `while` or
`for` body on its own line. Nested expressions and empty bodies retain their
layout. Fields, parameters and opaque metadata with the name `body` are excluded.

`struct_lines` separates direct struct sections and entries under `fields`,
including native and disabled declarations. It preserves field order and type
spelling and ignores struct-shaped metadata payloads.

`compact_types` uses existing shared/slice prefixes in authored type positions,
preserving fixed extents, nested type structure, type metadata and value borrows.

The result contains the number of bytes written and an error code. Code 0
means the emitted prefix contains the entire source. Code 16 means the next
token and its separator could not fit. In either case the prefix ends on a
token boundary and the remaining output bytes retain their original values.

Use `decode_string` from [the string decoder](source/strings.wove) with the
original admitted byte view, a checked kind-2 token, and a writable byte slice.
It writes the string value as UTF-8 without changing the source. Double-quoted
values decode JSON escapes and combine a high and low surrogate into one
scalar. Backtick values collapse doubled backticks and normalize CRLF and lone
CR to LF.

The result gives the written byte count and a view-relative span. On success
the span covers the original token. A short output view returns code 16 and
the source span of the next scalar. An unpaired surrogate returns code 17 and
the span of its six-byte escape. In both cases the written prefix ends at a
scalar boundary and the remaining output retains its previous bytes.

The [module reader](source/module.wove) works from the original bytes and a
checked source tree. `form_parts` returns the head, optional module or
function name, metadata range, and first ordinary field. Empty views use
`-1`. Walk metadata siblings up to the first ordinary field and ordinary
fields to the end. All indices refer to existing tree rows.

`read_module` reads the name slot and writes the original indices of selected
declarations into a caller-provided record slice.
The caller chooses native, bootstrap, or test mode. `(cfg bootstrap)` selects
only in bootstrap mode. `(cfg test)` and a `(test)` directive select only in
test mode. The `not` predicate inverts either flag. The same rules apply to
the module, its groups, and its declarations. The reader flattens active
`group` in source order and retains each declaration's direct test marker.
An excluded module succeeds with its name and zero declarations. Unknown metadata and
unknown directive payloads stay opaque. Later passes resolve imports and
interpret declarations.

The result includes the module name index, whether the module is active,
the number of written declarations, and a view-relative source span. On
success the span covers the module. A failure can retain indices written
before the error. Earlier tree errors keep their original spans and codes.

| Code | Failure | Primary span |
| --- | --- | --- |
| 16 | Short declaration output view | The next selected declaration |
| 18 | Expected a module root | The root head |
| 19 | Missing or invalid module name | The module if the name is absent, otherwise its first ordinary operand |
| 20 | Expected a declaration form | The offending ordinary operand |
| 21 | Invalid selection directive | The offending directive or predicate |

Semantic passes skip `disabled` groups. The checked tree and renderer preserve
their original nodes and metadata.

## C emission and source graph

The [local C emitter](emit/c.wove) consumes a checked tree, its module result,
and the selected declaration indices to write a complete translation unit.
Local and graph probes retain this combined-C path. Installed `build` and `test`
use [module generation](driver/generation/emit.wove) to render module C/header
fragments, type-only headers, and runtime/product support from the checked graph.
[Aggregation units](emit/aggregation/plan.wove) include those inputs for native
compilation; the driver compiles the units to objects and links the ordered
objects with configured native inputs. See the
[module emission contract](emit/modules/README.md). Native pointer results into
checked terminated inputs can use the [optional offset contract](c/return-offsets.md).

The [C name generator](emit/text.wove) writes `wg<role><id>_<name>`.
IDs are unpadded [Base62](../vendor/wove-lib/base/README.md) ordinals. Unnamed symbols end
at the ordinal. `wg`, `wwg`, and longer prefixes reserve a namespace distinct
from selected native declarations. Native bridge symbols, public exports,
runtime symbols, and the ABI entry `main` use their declared spellings.

| Roles | Ordinal |
| --- | --- |
| Functions, export trampolines, worker adapters | Checked function table row |
| Record, enum, fixed-array and callable layouts, ownership helpers and worker drops | Checked layout table row |
| Aggregate fields and enum payloads | Layout row and checked member spelling within its C aggregate |
| Parameters | Parameter index within the owning function |
| Locals, captures, loop labels | Defining or capture row relative to the owning function |
| Callback adapters, module storage, native string storage and read-only native typedefs | Defining or argument row within the packed graph |
| C-string call scratch | Original file-local call row and scratch role suffix |

The emitter assigns ordinals before measuring or partitioning the C output,
so declarations and references agree in one or many translation units.
[Filename encoding](emit/naming/filename.wove) uses the library's
`base62_encode_u32` and escapes uppercase letters for case-insensitive filesystems.
[Compiler identities](emit/naming/digest.wove) frame BLAKE2b inputs and
encode the full digest as 43 Base62 digits. [FNV-1a](../vendor/wove-lib/hashing/fnv1a/fnv1a.wove) is used
for lookup fingerprints alongside exact declaration, layout, and specialization keys.
`fnv1a_span` updates an incoming state with a half-open byte span.
`fnv1a_u32_le` updates it with four little-endian bytes. Callers supply
their existing seeds and separators.

Local emission returns the written count and a view-relative span. Successful
emission spans the module. A failure preserves the destination bytes and
uses the originating span. Tree and module diagnostics keep their codes.

| Code | Failure | Primary span |
| --- | --- | --- |
| 16 | Short C output view | The selected entry |
| 22 | Missing entry or unsupported declaration | The module, first function name, or offending declaration |
| 23 | Unsupported signature or record field type, or invalid native bridge contract | The offending signature or contract form or operand |
| 24 | Invalid, unsupported, or unreachable body form, or incompatible expression type | The offending form or expression |
| 25 | Invalid scalar literal | The value or malformed literal form |
| 33 | Duplicate function, parameter, local, record, or field | The later name |
| 34 | Unavailable function, binding, record, or field | The requested name or incomplete reference |
| 35 | Wrong call arity | The call expression |
| 37 | Assignment to an immutable binding | The target name |
| 39 | `ownership.use_after_move` | The attempted use, with the original move as a related span |

The [caller inspector](source/callers.wove) uses the checked scalar plan
from before C emission. Each call records its caller and callee as a
defining file identity and declaration tree row. Its half-open byte span
is relative to the original file, including when the module is inspected
through a subrange. Records follow source order, with one per call site.
An unchecked module reports its original diagnostic. Code 36 means the
requested function is unavailable in the selected module. Code 16 reports
the first incoming call that exceeds the supplied output capacity.

The [graph resolver](source/graph.wove) reads a supplied virtual file table
and binds active functions, records, and immutable values in separate
namespaces. The table maps normalized absolute paths to defining file
identities and source ranges in a shared byte arena. Relative imports use the directory of the reached path.
Stage 2 resolves virtual paths lexically before lookup, so a directory
discarded by `..` can be absent from the graph. Stage 1 requires each
intermediate directory to exist on the host filesystem.
Several paths can refer to one identity, which the resolver reads once.
An empty `only` still visits its provider. An excluded module contributes
no names or nested imports. The resolver applies one mode across the graph,
including C header providers and their selected members. The resolved graph
retains its mode for signature checking and C emission.

Wove trusts bundled and user bridge declarations equally. It checks Wove calls,
types, arity, ownership and lifetimes against those declarations, without
comparing their native names, prototypes, constants or macro shapes with C
headers. An unused native selection can pass `check` even when its native
declaration is hidden. Clang owns native semantics when compiling emitted C.

Native queries supply facts required for lowering: the selected target,
scalar categories for otherwise unspecified native aliases, and numeric-format
capabilities. They do not prove bridge compatibility. Native record storage
uses the emitted C's size, alignment and field-offset operations.

A required fact query uses the selected build mode's C flags, definitions and
C dialect. Native builds run fact queries from the caller working directory
with the same frontend arguments and staged runtime headers used for
compilation. Probe sources and captures stay private, and queries use preceding
C includes in emission order. A missing alias needed for scalar classification can therefore fail in Clang
during `check`; this is a failed lowering observation, not bridge
admission. Failures retain the requesting selector or defining source span.
Dependency and compilation database output options apply to the final build.

| Code | Meaning |
| --- | --- |
| 72 | C header probe tool failed |
| 73 | C header probe output malformed |
| 74 | C header probe workspace exhausted |
| 75 | C header probe setup failed |

The native-admission diagnostics 71, 76, 77 and 91–93 are retired. Other
subsystems can use the same numbers, including output-protection code 71.

The standalone `query_clang_header` API in `clang/query.wove` accepts a Clang
executable, NUL-terminated target and include arguments, the header spelling,
and the originating import span. It renders the embedded C probe, captures
one AST document, and returns an index for exact `clang_declaration` lookup
with the caller's declaration rows and decoded keys. For quoted project
headers, pass the importing directory in the include options.
This standalone observation API is not a bridge-admission gate.

A successful probe distinguishes present and absent headers through the
probe's enum constant. Tool failures, truncated stdout, malformed probe
output, and insufficient AST workspace have separate result codes. The
query carries the import span for diagnostics and keeps the child status
and JSON error details available to the caller.

Each binding identifies the importing namespace and the name span in that
file. Its target is the defining file identity and declaration node index
in the defining source tree. Earlier reader diagnostics keep their codes
and add the identity of the file where they originated.

| Code | Failure | Primary span |
| --- | --- | --- |
| 16 | Short graph storage | The next row's source node, when available |
| 26 | Malformed use, selector, declaration name, or C header operand | The originating form or operand |
| 27 | Missing active provider | The importing use |
| 28 | Active import cycle | The closing use |
| 29 | Unavailable function or type | The requested name |
| 30 | Conflicting binding or C bridge declaration | The new local name or conflicting declaration |
| 31 | Excluded entry module | The entry module |

The [scalar graph compiler](emit/graph.wove) consumes the resolver's
active modules and populated bindings. It checks all reached scalar
signatures and resolves every direct call in the caller's file before
emitting C. Signatures and constructors resolve record names through
the current file's type bindings. Each record keeps one C typedef
across aliases, and each function has one symbol across aliases and
diamond edges. Its graph symbol uses the defining file's canonical virtual
path and declared module name for the namespace. Library functions
named `main` have ordinary scalar signatures. The root's `main` keeps
the executable ABI.

The graph caller inspector uses the same checked plan. Query a name
through a file's local bindings to inspect its defining declaration.
Every call site keeps the original file and declaration identities
of both endpoints. Diagnostic spans use the file where the failure
originated.

## Bootstrap build and compiler fixtures

`make` builds `build/wovec` from [the compiler root](wovec.wove). The Python
seed lowers that entry and its imports directly to C for `build/stage-1/wovec`.
That compiler runs its native `build` command on the same entry to build
`build/stage-2/wovec`, which repeats the process for the final compiler.
The Python seed compiles one C translation unit with Clang. The native
generations compile their prepared aggregation units and link the ordered objects.

Native compiler build commands enable the public `--time` report on stderr,
including `make stage-2` in CI / Zero. The report separates source loading,
required probes, checking, C emission and native compile/link wall time.
Its total also includes work outside the named phases; probe time is frontend
overhead, separate from compiling the resulting program.
The visible seed-emission and Clang command markers provide coarser boundaries
for the preceding bootstrap steps in timestamped CI logs. Those intervals include
process startup and intervening Make work, and are not child CPU measurements.

All three generations read the same live source tree and runtime.
The selected `BUILD_DIR/version.txt` supplies the same version bytes to each
compiler, including with a custom `BUILD_DIR` or version override.
`make self-host` compares their retained
C with C re-emitted by the final compiler and builds and runs a smoke
program using that compiler.

The final release compiler builds the ordinary
[Wove source transport](../tests/support/source_probe/main.wove) for general
scanner, source, supplied-graph and production inline-test checks. Run
`make test-stage-2` to compare scanner streams with the Stage 1 lexer. The
[layout fixtures](../tests/stage-2/lexer_layouts.tsv) supply indentation, line
endings, and parent view bytes. The parity check compares token kinds and raw
spellings. `make test` includes these checks.

The fixture executable accepts `--tokens FILE [START END]` to
print numeric rows with kind, start, end, error, line, and column. The span
is relative to the selected view and the coordinates use the whole file.

Use `--form FILE [START END]` to check structure. The single result row
contains the row count, start, end, error, line, and column. The same
view-relative spans and file coordinates apply.

Use `--tree FILE [START END [TREE_CAPACITY]]` to build a tree. It emits the
form check result followed by the populated nodes. When supplied, the
capacity is an element count. The fixture verifies every spare typed field
against its original sentinel. `make test-seed-source-abi` separately checks
the seed's function and record ABI, including raw unused-row storage, through
the [C ABI fixture](../tests/stage-2/source_scan.probe.c). Only that seed test
uses aliases obtained from the seed's own declaration identities.

Use `--metadata FILE [START END [TREE_CAPACITY]]` to validate the built
tree. On success it emits the same rows as `--tree`.

Use `--render FILE [START END [OUTPUT_CAPACITY]]` to render the validated
tree. The first output line contains the written byte count and error
code, separated by a tab. The remaining output is the exact written prefix.
Without an explicit capacity, the probe grows the buffer as needed.
The probe checks guard bytes around the output view and compares unwritten
bytes against their original values. The
[rendering fixtures](../tests/stage-2/source_renderings.tsv) compare the
original and reparsed trees and tokens and require byte-identical output on
a second render.

Use `--decode FILE [START END [OUTPUT_CAPACITY]]` with a view whose first
token is a string. The first output row contains the written count, span start,
span end, error, line, and column. The rest is the decoded prefix as raw bytes.
The [decode fixtures](../tests/stage-2/source_decodings.tsv) check spans,
compare successful values with Stage 1, and check the prefix on failure.

Prefix a selection, compilation, or caller inspection command with
`--mode bootstrap`, `--mode native`, or `--mode test` to choose its mode. The
probe defaults to bootstrap mode. Native mode accepts the two-parameter argv
entry. Test mode supports declaration selection and inventory discovery.

Use `--module FILE [START END [DECL_CAPACITY]]` to select a checked module.
The first row contains the selected count, start, end, error, line, and
column. The second row gives the name node index and the active flag.
When the module has a checked name, the remaining rows describe the module
and the selected declarations. Each lists the original form, head, first
metadata, first ordinary field, and name indices. The
[module fixtures](../tests/stage-2/source_modules.tsv) compare these links
and the active declarations with the Stage 1 seed.

Use `--emit-c FILE [START END [OUTPUT_CAPACITY]]` to compile a local scalar module.
The first row gives the written count, source span, error, line, and column.
On success the remaining bytes are the C translation unit. An ownership
error with related context adds a `related` row with the file identity,
span start and end, and one-based line and column. Local emission and
caller inspection use view-relative spans and parent-file coordinates.
Graph emission and inspection use spans relative to the defining file. The
[compilation fixtures](../tests/stage-2/source_compilations.tsv) compile the
emitted C with Clang, run the executable returning 42, and check the full
return values at the i32 boundaries. They also cover call binding, distinct
function identities, collision separation, ownership cleanup and source
locations for invalid calls. Successful C payloads are opaque framed bytes;
dedicated short-buffer controls derive their boundaries from actual emissions.

The [graph fixtures](../tests/stage-2/source_graphs.tsv) pass virtual paths
and raw source files to `--graph ENTRY CAPACITY (IDENTITY PATH FILE)...`.
The probe prints the reached module rows and local bindings with their
defining identities and node indices. It prints `binding` for functions
and `type-binding` for records. For a C function, `c-binding` gives the
same binding fields. The following `c-target` row gives the raw header,
native symbol, and signature span pairs in the defining file.
A failure gives the code and byte span with one-based coordinates in its
original file.

Use `--callers FILE NAME [START END [CAPACITY]]` to inspect a function by
its Wove name in a library module. Use `--callers-root` with the same
arguments for an executable root, where `main` follows the C ABI rules.
The single-file probe assigns file identity 0 to the input.
The header gives the caller count, view-relative span, error, line, and
column. A successful result contains a `declaration` form with computed
`@callers` metadata and the declaration's identity. Each `call-site` gives
caller and callee file and node identities, their source names, and the
original file-relative span. A function with no incoming calls has
`(@callers)`. The [caller fixtures](../tests/stage-2/source_callers.tsv)
check repeated sites, an empty result, bootstrap selection, and file offsets
after layout and module-name changes.

Caller write-back consumes the resolved sites from one complete checked
graph. It generates entries on each active Wove function definition,
including an empty list for an uncalled function. For example, the second
call to a callee from `dispatch` is recorded as follows.

```wove
(@callers (call-site "src/main.wove" dispatch 2))
```

The quoted path is relative to the project directory. The ordinal counts
calls to the same defining function in the caller's source order, so aliases
share a destination and reflow preserves each locator. Entries are ordered
by caller path and source position. Replacements change only the attached
`@callers` forms. A partial graph skips the rewrite and a failed check
returns its diagnostic. Both leave source and saved callers intact.

Use `--graph-caller-edits ENTRY SCRATCH PROJECT {complete|partial} BYTES EDITS (IDENTITY PATH FILE)...`
in the source probe to exercise write-back. `PROJECT` is an absolute
directory prefix ending with a slash. A successful run reports the edit
count and the resulting canonical file views as hex bytes. The
[write-back fixtures](../tests/stage-2/caller_edits.tsv) compare exact source
bytes, including repeated runs and changes in layout.

Use `--graph-receiver-edits ENTRY SCRATCH BYTES EDITS (IDENTITY PATH FILE)...`
to expand single plain receivers from one complete checked graph. For
example, `count.inc` becomes `(u32:inc count)` and `(count.ge? 1u32)`
becomes `(u32:ge? count 1u32)` when the checker resolves `count` to `u32`.
The rewrite retains attached metadata and the order of the original
operands. An active generic body whose receiver type has no checked fact
returns a diagnostic at the receiver's source span. On success the probe
reports the edit count and each resulting canonical file as hex bytes.
The [receiver fixtures](../tests/stage-2/receiver_edits.tsv) check exact
bytes, repeat runs, and native execution before and after rewriting.

Use `--emit-graph ENTRY SCRATCH CAPACITY (IDENTITY PATH FILE)...` to emit
one C translation unit from a supplied scalar graph. Use
`--graph-callers ENTRY SCRATCH FILE NAME CAPACITY (IDENTITY PATH FILE)...`
to inspect the definition selected by `NAME` in the supplied `FILE` row.
`ENTRY` and the query's `FILE` are virtual path row indices.
`SCRATCH` bounds the import-resolution tables. Output capacity counts
bytes for emission and call sites for inspection. The success header
gives the output count, defining file identity, and file-relative span.
The [scalar graph fixtures](../tests/stage-2/scalar_graphs.tsv) check the
native result, defining symbols, repeated imports, and original call spans.

`--emit-graph` uses the live combined-C writer in
[`emit/graph.wove`](emit/graph.wove). Installed `build` and `test` generation
stages [module artifacts and aggregation units](emit/modules/README.md) through
[`driver/generation/emit.wove`](driver/generation/emit.wove).

## Installed declaration queries

`build/wovec inspect declaration FILE BYTE_OFFSET [ROOT]` exposes saved authored
declarations as JSON using the existing source graph and expectation facts.
Configured roots/profile/defines use normal resolution. The query preserves
original byte spans, metadata and source snapshot identity, and reports blocked
selection or graph analysis explicitly. Resolved signatures and bodies remain
`not_analyzed` by default. `--checked` and the `references`, `callers` and `callees`
queries reuse the normal Wove checker for named-function identities, signatures,
provenance and source spans with explicit coverage gaps. `inspect function`
returns the declaration and all named-function inventories from one checked
request, sharing source and native evidence. `inspect module FILE [ROOT]`
returns active incoming/outgoing imports and selectors from the retained graph
without function analysis. See the
[interface and agent workflow](driver/inspect/README.md).

Default inspect JSON includes readable identities and bounded saved context.
Use `--context 0` to omit excerpts or `--context N` for up to eight neighboring
lines. `--evidence` exposes retained native captures and full authored/ancestor
metadata without adding analysis; these optional raw details are omitted by
default. Presentation options preserve the same snapshot and completion contract.

## Expectation inspection

Use `--graph-expect ENTRY SCRATCH FILE NAME CAPACITY (IDENTITY PATH FILE)...`
with the supplied-graph probe to read `@expect` links attached to a
selected declaration by its declared name. `FILE` selects a virtual path
row and may identify an alias of the same source file. Use
`--graph-expect-link ENTRY SCRATCH issue LINK CAPACITY (IDENTITY PATH FILE)...`
or replace `issue` with `test` to find the owners of an exact link value.
A compact `gh:` reference and its full URL are distinct link spellings.

Each link row gives the canonical file identity, file-local declaration
row, and half-open byte spans for the name, attached `@expect` form, and
link token. The row also reports the kind, name, and original token text.
The reverse query visits active files in supplied table order and
declarations in source order. A repeated link retains every occurrence.
Capacity counts link rows. Metadata inside a body does not attach to its
enclosing declaration. The [expectation fixtures](../tests/stage-2/expectations/cases.tsv)
cover both query directions and original spans across files.

## Inline test discovery

Use `--mode test --graph-tests ENTRY SCRATCH CAPACITY (IDENTITY PATH FILE)...`
with the supplied-graph probe to discover tests.

The inventory needs no `main`. It visits canonical files once in graph
discovery order and lists each file's tests in declaration order. A success
header gives the count, followed by rows of the form
`test FILE DECLARATION START END NAME PATH`. The declaration index and half-open
byte span refer to the defining source file. A wrong signature reports the
original parameter list or result type. Ordinary native and bootstrap modes

## Inline test execution

Use `--mode test --emit-graph ENTRY SCRATCH CAPACITY (IDENTITY PATH FILE)...`
to emit a test executable from the same supplied graph. The generated
entry uses the discovery order and keeps the ordinary Wove `main` as
an internal function. An empty inventory is valid.

Run inline tests through the installed compiler:

```sh
build/wovec test path/to/module.wove
build/wovec test --list path/to/module.wove
build/wovec test --recursive path/to/module.wove
```

By default, execution and listing select only tests defined in the entry
module. Imported modules still provide their `cfg test` helpers. Use
`--recursive` with either command to include tests from every active
module once, in graph discovery order.

The Wove parent captures the complete escaped inventory, runs each test in a
fresh child, drains child stdout, inherits child stderr and continues after
failures. Any failed child or report makes the aggregate status nonzero.

The generated native entry is only the shared internal child contract. It
writes the inventory for `--list` or calls one test for its canonical zero-based
decimal token. Every other invocation, including no arguments, returns 2;
there is no standalone parent or numeric parser. Labels are escaped by the
Wove emitter, and the same entry is emitted for serial and partitioned layouts.
Ordinary builds retain the source program's normal main.

## Compile-time file embeds

Only selected expressions request files. A missing, unreadable, or invalid
selected path reports error 67 on the original path token. The graph probe
accepts trailing `--asset VIRTUAL_PATH FILE` triples with raw file bytes.
Asset rows are separate from source modules and imports.

## Native tool capture

[Process capture](io/process.wove) runs one executable and returns its exit
status, the number of bytes written to a caller-owned stdout view, and an
overflow flag. Pass an executable name or path and a packed byte view of
NUL-terminated user arguments. An empty view supplies no user arguments.
Consecutive NULs preserve empty arguments. The executable name or path
becomes `argv[0]` and a bare name uses `PATH`.

The view length is the capture limit. Wove writes only the captured prefix,
drains any excess stdout, and reaps the child. A zero-length view can still
report overflow. The launcher uses close-on-exec descriptors and opens
a private FIFO under `TMPDIR` or `/tmp` when `pipe2` is unavailable. It
removes the FIFO and its directory before launch. Stdin and stderr are
inherited. The status is the normal exit code, 128 plus the terminating
signal, or -1 on host failure. Compile the Wove source with the checked-in
POSIX bridge providers and link the generated C with the Wove runtime.
Enable the GNU declarations when compiling the Linux translation unit.

## Compiler version

`wovec --version` and `wovec version` print
`wovec <major>.<minor>.YYMMDD.HHMM-<git-short-hash>`. The release components
live in [the version module](driver/version.wove). The build metadata uses
the UTC author date of Git `HEAD` and the first seven lowercase hexadecimal
digits of its revision. Git metadata must belong to the Wove source root,
which can be a linked worktree.

Make generates `build/version.txt`, or `version.txt` under the selected
`BUILD_DIR`, before compiling the native entry. Set `WOVEC_BUILD_VERSION`
to a valid `YYMMDD.HHMM-SHA` value for an explicit version or an archive
without Git metadata. Identical content keeps the asset's modification time.
The compiler embeds the generated line and reads its compiled bytes when
printing the version.

## Format a source file

```sh
build/wovec format input.wove
```

`wovec format [FILE ...]` formats explicit UTF-8 paths in operand order.
Without operands it recursively discovers regular `.wove` files below the
project directory, sorting their path spellings and avoiding directory
alias cycles. Build entry lists do not narrow formatter discovery.
`--profile NAME` selects formatter settings and diagnostic style. The
effective `format.skip` list excludes files by identity and directories by
complete path components. A named profile replaces that list when it
supplies one. `--skip PATH` appends an exclusion, and `--clear-skip`
clears inherited and earlier exclusions.
Use `wovec format -- FILE` for a filename that starts with a dash. The command
validates the whole source tree and preserves inactive forms, unresolved
import spellings, and raw literal bytes. Formatting needs no Clang.
With no explicit file operands, the formatter also attempts to refresh
`@callers` from one checked graph of all discovered roots and their active
imports. This uses the effective profile's `check` selection, including its
build-mode C flags and definitions. Calls through import aliases identify
the defining function. Caller occurrences retain
source order, stale lists are replaced, and uncalled active functions receive
`(@callers)`. Inactive declarations and unrelated metadata keep their raw
contents.

Explicit operands are a partial selection and preserve saved caller lists.
Refresh also skips if imports or semantic checks fail, a source, discovered
root inventory, or resolved project configuration changes during checking,
an active imported source falls outside the discovered writable set,
or Clang cannot establish one frontend target. Ordinary native-header graphs
are supported. Named nulls, byte macros, and fixed native operands use their declared Wove
contracts. Optional 256-bit integer uses still skip because their capability
check compiles and links a probe. A skipped refresh prints
`format: skipped caller refresh; complete checked project unavailable` after
successful raw formatting. It preserves the ordinary formatter's exit status
and per-file publication rules. Navigation refresh performs no program C
emission, object compilation, or linking.

A present `wovec.jsonc` is validated before source processing. The output
uses the source renderer's layout and ends in one LF. `format.lineWidth` controls expression wrapping, with a default target of 100
display columns. Zero disables width wrapping. The formatter uses four-column
tab stops and Unicode display cells; indivisible tokens and declaration headers
may exceed the target. `--no-defaults` disables the built-in width unless a
profile or `--line-width` supplies an explicit value.

The command follows symlinks and atomically replaces changed files on the
target filesystem, preserving permissions. A byte-identical file keeps its
inode and modification time. A changed file with more than one hard link is
refused. Syntax and filesystem failures emit JSON diagnostics on stderr and
leave the original bytes intact.

## Native source graph compilation

Run `make` to build `build/wovec` or `make stage-2` to stop at
`build/stage-2/wovec`. The repository default profile selects the live
`stage-2/wovec.wove` graph, so `build/wovec check` sees source edits
immediately and `build/wovec build --release` uses the configured final
output and release flags.

Make compiles the seed and intermediate compiler with `-O1` and
`-fno-inline-functions`, then runs `build/stage-2/wovec build --release`
for the final build. `wovec.jsonc` supplies its entry, output, and release
settings. An explicit `CFLAGS` overrides the native compilation flags,
including an empty override. `CLANG` selects the toolchain. Custom
`BUILD_DIR` builds use explicit staged source and output paths so their
version and runtime embeds stay inside that build tree. Build commands
remain visible under `make -s`, including argument quoting and the seed
C-output destination.

General test targets use the final release compiler through
`TEST_COMPILER`, whose default is `build/wovec` (or its `BUILD_DIR`
equivalent). Make builds that product once through the normal chain.
Another final release candidate can be selected explicitly, for example,
`make TEST_COMPILER=out/wovec test-native-sys_sem`.
Seed/bootstrap/intermediate and self-host stage comparisons keep their
explicit subjects. The compiler selection does not change fixture C flags,
sanitizers, profiles, diagnostics, runtime assertions, or native proofs.

The linked
executable reads host arguments, resolves command and project settings, and
reads source files through explicit checked-in POSIX C-header imports.

```sh
build/wovec check input.wove other.wove
build/wovec build input.wove -o build/input
build/input
```

`build --depfile PATH` (short form `-M PATH`) publishes Make dependencies
alongside exactly one native output. It is an invocation-only output override,
including default, debug and release builds; it is not a profile setting.
The depfile is rendered and closed privately before publication. Source,
native-tool or publication failure preserves the previous executable, depfile
and retained artifacts. The depfile must not overlap an input or another output.

Dependencies come from actual loaded disk entries, active import spellings,
selected embeds, the loaded project document, and observed user native/header
and explicit link inputs. Active aliases remain separate prerequisites.
Owned generated staging files and synthetic embedded-provider identities are
excluded. Embedded provider changes follow the compiler executable, which the
build tool must also retain as a prerequisite. This file inventory does not
describe environment/flag changes, unobserved search candidates, or native inputs
whose paths are not exposed by the existing tool facts.

The format uses literal Make escaping and empty missing-input rules, allowing
deleted inputs to reach the compiler's ordinary diagnostics. Spaces, Unicode,
`#` and `$` are supported. Control bytes, backslashes, wildcard/pattern/archive
syntax and other reserved rule bytes are rejected safely rather than emitting
ambiguous metadata. The error preserves prior outputs.

An unset or empty `wove_dep_target` uses the recorded output spelling. A build
tool may bind that public Make variable before each include to use its current
target spelling, including a relative-to-absolute output change:

```make
wove_dep_target := $(unit)
include $(unit).d
wove_dep_target :=
```

Target expansion happens while each depfile is read, so later bindings cannot
redirect an earlier file's prerequisites. Bind separately for every include and
clear the variable afterwards. The caller supplies Make target text: quote
literal spaces with backslashes, escape `#` in the assignment, and double literal
`$` in assignment text. No pathname is interpolated into a Make function.

After a successful `check`, numeric conversions to the operand's exact
resolved type report warning 1, `conversion.same_type`, on stderr. JSON includes
`"severity":"warning"` and `resolved_type`; `--human` shows the same source span
and explanation. Warnings preserve successful status and existing products.
Each root reports independently, so a shared provider can warn once per root.
These warnings do not remove conversions. Generic definitions and floating
casts receive no operand-removal advice.

Common options have case-sensitive short spellings with the same values,
defaults, profile inheritance and diagnostics as their long spellings:

| Short | Long | Commands |
| --- | --- | --- |
| `-o` | `--output PATH` | build |
| `-M` | `--depfile PATH` | build (one output) |
| `-p` | `--profile NAME` | build, check, test, format |
| `-j` | `--jobs N` | build, test |
| `-h` | `--help` | Existing leading or immediately-after-command help positions |
| `-V` | `--version` | Top-level version invocation |
| `-t` | `--time` | Global timing control |
| `-d` | `--debug` | build, check, test |
| `-r` | `--release` | build, check, test |
| `-H` | `--human` | build, check, test, format, help |
| `-J` | `--no-human` | build, check, test, format |
| `-D` | `--define NAME[=VALUE]` | build, check, test; repeatable |
| `-U` | `--clear-defines` | build, check, test; reset |
| `-f` | `--cflag FLAG` | build, check, test; repeatable |
| `-F` | `--clear-cflags` | build, check, test; reset |
| `-W` | `--ldflag FLAG` | build, test; repeatable |
| `-l` | `--ldlib LIBRARY` | build, test; repeatable |
| `-i` | `--link PATH` | build, test; repeatable |
| `-L` | `--lto off\|thin\|full` | build, test |
| `-T` | `--list` | test |

Short options take separate operands: `-j 4`, `-p fast`, `-f -O1`.
Attached values (`-j4`, `-j=4`) and grouped switches (`-dr`) are unsupported.
Long value options retain both `--option VALUE` and `--option=VALUE`.
The bare `--` keeps all remaining tokens as source paths. A value owned by
`-f`/`--cflag` or `-W`/`--ldflag` is forwarded literally, including `-t`
or `-h`; it does not enable Wove timing or help.

Formatter-specific `--skip`/`--clear-skip` remain long-only. Shared aliases
such as `-p` and `-H` apply to `check` and `format`. Formatter line width and
other config-only settings have no new command-line forms; JSONC keys stay descriptive.
There are no aliases for retired parallel controls or unsupported options.
Help accepts its existing positive human switch (`--human`/`-H`), without
adding `--no-human`/`-J` there. Version and help retain their existing entry
positions rather than becoming options accepted everywhere.

Pass `--time` or `-t` before or after `build`, `check`, `format`, or `test`
and before `--` to report monotonic wall-clock durations on stderr. The compiler prints one
report after the command, including after recoverable errors. It lists the
phases that ran and the invocation total in milliseconds. The default report
is a JSON object with `kind` set to `timing`. Commands using human diagnostics
print `time PHASE N ms` lines and a final `time total N ms` line. Stdout and
the command's exit status retain their normal meanings.

The `probe` phase collects the native target and numeric facts required for
Wove lowering. Wove parses Wove; Clang parses C. Clang JSON and structured tool
records are decoded as data. Wove does not tokenize C source, headers, or
preprocessor output, or revalidate a bridge against its header.

Wove leaves the C dialect to the configured toolchain. Select an explicit mode
with an ordinary native flag such as `--cflag=-std=c23`, or add `"-std=c17"`
to the selected build mode's `cflags`. Native compilation and capability
observations use the same effective option order. With no standard flag,
Wove adds no driver or frontend dialect override.

Every native `build` and `test` invocation emits cached-ID module C/header
files and an explicit `modules.json` inventory. Up to the effective jobs budget
of `unit-N.c` include files cover the original module and support C inputs
exactly once; each compilation produces one `unit-N.o`. One ordered Clang
invocation then links the complete object list. Jobs=1 creates one include unit;
jobs=0 selects automatic sizing. Queries, compilation and linking keep the
caller working directory, qualified private source/object paths and explicit
compile outputs. Raw relative native arguments retain their caller-relative
meaning. No generated C parser, context certifier, or compilation cache is
involved. A failed compile prevents linking, and every started child is drained
before publication. Ordinary objects remain with the retained module inventory;
debug objects use the stable paths described below.

Timing reports name the actual `compile` and `link` invocations separately.
The link invocation may include LTO and compilation of caller-owned native
sources passed through `--link` and Clang-owned symbol extraction; it is not
a measurement of pure linker CPU.
Caller-owned native inputs and opaque options keep Clang's ordinary semantics.
CFLAGS compilation-database output (`-MJ`, including response-file spelling)
describes the generated compilation. The later link adds Clang's `-MJ /dev/null`
default after CFLAGS to preserve that caller-owned file; explicit link options
follow it and can override it. The driver neither expands response files nor
promises a complete database of arbitrary foreign-source work.

Opaque link responses can contain both frontend settings and foreign inputs.
For these responses, Wove asks Clang's driver for the generated input's JSON
compilation record without compiling or linking any input. The observed
target, SDK and include context reaches object compilation while foreign
inputs remain at the ordered link. Compiler response files retain their
original words and side outputs; the final link retains its original opaque
response references. Wove does not read or expand response-file syntax.
Debug executables and libraries retain a unique build directory containing
`objects/` and `sources/`. Generated objects compile into source-adjacent
private slots, then move into their reserved final absolute paths before linking.
Darwin LTO debug-map objects also have reserved final paths. The complete flat
C/header inventory and manifest move into `sources/` before the executable or
library/header transaction commits. LLDB can read
local function, line and source information through those retained objects;
keep the complete build directory while debugging that image. Older build
directories remain available to previously copied executables and libraries.

Object-only Clang links do not automatically produce a portable dSYM bundle.
Wove launches only Clang and the linker. If a real foreign-input link lets
Clang produce a complete dSYM, Wove validates and retains it under `sources/`
without launching another tool. Such internal symbol work remains included
in link timing; there is no separate symbol-tool phase.

Failed native work or publication removes only the new debug reservation,
using captured directory identities and no-follow cleanup. Previous public
images, library headers, retained C and debug owners stay intact. A failed
first debug build also removes newly created empty cache parents. Captured
close-on-exec parent descriptors and exact entry identities anchor that
rollback; preexisting, substituted or nonempty directories grant no deletion
authority. Terminal publication or discard retires those descriptors once.
Ordinary
nondebug object/log cleanup and the seed/intermediate build recipes are unchanged.

`build` and `check` use explicit UTF-8 source paths or, when
none are supplied, the effective profile's `entry.bin` and `entry.lib`
source-to-destination maps. For example:

```json
"entry": {
  "bin": {"apps/first.wove": "products/first", "apps/second.wove": "products/second"},
  "lib": {"library.wove": "products/library"}
}
```

A string selects that entry's destination. `null` derives an executable
name by removing `.wove` from its source or a library name using the
selected target's normal library prefix and suffix. An empty destination
string is invalid. Each library derives its own public header from its
destination, and every entry derives its retained artifacts from its own
destination. Shared flags remain at profile/build-mode level.

A profile's baseline `entry` applies in every mode. `build.default.entry`,
`build.debug.entry` and `build.release.entry` accept the identical map
schema for mode-specific entries. Resolve each kind independently in this
order: selected profile's mode, selected profile's baseline, default
profile's mode, default profile's baseline. An omitted kind inherits;
a supplied kind-map replaces the inherited map in full. `{}` clears that
kind. A partial map selects only its own sources. Build flags keep their
ordinary selected-profile/default-profile precedence in the selected mode;
`--cflag` replaces inherited compiler flags and `--clear-cflags` clears
them or earlier explicit flags before later values.

Explicit source operands replace the configured root set. Each operand
retains its unambiguous configured kind and destination: an exact source
spelling takes precedence, otherwise existing file aliases and resolved
relative spellings can match. Multiple equally strong matches, including
one source configured as both an executable and a library, are errors.
Unmatched explicit sources are executables with derived destinations.
`-o` overrides the destination of exactly one effective root, including
when the configured destination would otherwise be invalid. There is no
global `build.output` field. Unselected destinations are not required.
Configured entry source and destination paths expand `$NAME` and `${NAME}`
from one environment snapshot captured for the command. Names follow ASCII
shell identifier syntax. `$$` is one literal dollar; values are inserted
without recursive substitution, word splitting or shell evaluation. Missing
names are configuration errors, except that an unset `BUILD_DIR` uses
`build`. An explicitly empty `BUILD_DIR` is an error when referenced, rather
than selecting `/wovec`. Other empty values may occur within a nonempty
path. Repeated slash boundaries join once, including a directory value
with trailing slashes. Dot and parent components retain POSIX lookup
semantics; matching and collision checks resolve filesystem aliases.
Paths remain relative to the command's working directory after expansion.
Explicit CLI source paths and `-o` are used literally. Source keys in the
effective maps resolve before operand matching, so their environment names
remain required even when explicit operands replace the root set.

The repository maps its live compiler source to `$BUILD_DIR/wovec`. Make
exports the selected directory and the absolute `WOVE_VERSION_PATH` input
for the compiler's existing environment-backed version embed. The ordinary
final command is `build/stage-2/wovec build --release`; custom-directory
builds select their entry and destination through the same configuration.
A direct invocation with `BUILD_DIR` unset resolves the destination to
`build/wovec`. `check` and unselected entries do not require configured
destinations or environment names used only in those destinations. An explicit
`-o` on a build overrides the selected destination.

`check` uses the same entry selection and checks each entry's imports, embeds,
and required native lowering facts without creating output. It checks entries in operand
order and continues after an entry fails. Within a disk import graph,
it reports primary import failures in traversal order and continues
checking independent files. A failed shared provider reports once.
Files that depend on a failed input are excluded from subsequent
semantic checks. The command exits successfully only if every entry
passes. Without explicit or configured entries, checking recursively discovers
project sources using the formatter exclusions and diagnoses an empty
selection. `check` accepts no output override.

Target-dependent source selection uses the frontend target observed from the
selected Clang and effective profile options. Failed, incomplete, ambiguous,
or overflowed observations leave target facts unresolved. A required fact
reports diagnostic 100 with its source span and the tool's executable,
arguments, output, and process outcome; it never substitutes the compiler's
host target. Negation preserves unresolved facts. A decisive known operand
of `all` or `any` can make another target fact unnecessary. Checks of genuinely
target-independent Wove code remain available when Clang is unavailable.

Ordinary native builds retain their module C/header files, include units,
objects, runtime/support inputs and `modules.json` under
`<target-parent>/.wovec-cache/<profile>/<target-name>/bin/modules/`. The manifest
records original source membership and the exact native unit/object inventory.
The driver reads `wovec.jsonc` from its working directory for profile selection. `--profile NAME` selects that
profile and uses its name in the retained path. Diagnostics go to stderr
as one JSON object per line by default. Use `--human` or set `human` in
the selected profile to show the path, one-based line and column, and a
caret for the primary source span. `--no-human` selects JSON Lines even
when the profile enables the human view.

The resolver opens only active imports under the native selection context.
`wove-file` resolves relative paths from the canonical importing file's
directory. `wove-lib` resolves aliases from the defining `wovec.jsonc`.
For example, the compiler imports `lib:hashing/fnv1a` from the pinned
`vendor/wove-lib` submodule.
The loader reads a regular file once per device and inode, so diamond,
symlink, and hard-link paths share the same defining source and emitted
functions. An unavailable provider reports the original importing use.
Selected embeds use their defining module's directory. Each selected defining
module keeps its own C/header artifacts; native include-unit membership is
recorded separately in the manifest.

`build` compiles the prepared include units, including the packaged runtime
and support inputs exactly once, then links their ordered objects through
Clang with the selected profile's native options.
It uses `clang` from PATH or the executable named by `CLANG`. After Clang
succeeds, it checks that the staged output is a regular executable before
renaming it onto the target. On tool failure it reports the status and
leaves any previous executable in place. Ordinary builds retain optional
Clang side outputs beside the retained C when possible.

A debug `build` invocation retains its complete C/header and manifest inventory,
bundled runtime/support inputs and owned Clang side outputs in `sources/`,
beside stable `objects/`, in a
per-build `.wovec-bin.*` directory under that same `bin/` cache directory.
The debug line table points to the retained C and runtime sources. LLDB
loads local function and line information through those retained objects.
If the current Clang link also produces a complete Darwin `program.dSYM`,
it remains under `sources/` and can be loaded with `target symbols add`.
Generated-only object links do not automatically provide that bundle.
A failed rebuild leaves the previous executable and its retained debug
directory intact.

Native builds check the requested target, retained C, and retained tree
against the active inputs before publishing. The check follows existing
file aliases and considers both the original input path and its canonical
ancestors. It covers the entry, transitive imports, embed requests, project
configuration, and selected local bridge headers. Binary builds check
explicit link files before invoking Clang. The same invocation streams
its resolved include graphs separately from the caller's make depfile
settings. The driver checks their paths while the binary and generated
C are still private. A collision reports
code 71 with the conflicting input path and preserves prior artifacts.
Multi-entry commands also reject overlapping targets, public headers and
retained trees before preparation, including missing destinations and
existing symlink or hard-link aliases. Destination conflicts report code
71 with `output destinations conflict`. A preparation or collision failure
preserves every entry's prior products.
An unusable dependency trace reports code 72.

### Supplied-graph scalar foreign units

The private supplied-graph probe accepts `--mode native --emit-graph-foreign`
for ordinary executable graphs with fixed, built-in scalar C calls. It
emits `program.h`, numbered Wove bodies, and `foreign.c`. The common header
contains one generated prototype per resolved native declaration. Only
`foreign.c` replays the ordered selected C headers with direct includes.
It forwards the declared arguments to the selected native symbols from one
fixed-scalar entry per declaration. Clang owns native call validation. The normal Wove
body emitter retains operand evaluation order.

The probe reports the defining span when a variadic call, macro call,
adapted ABI, C type or value selection, optional binding, or native address
needs the original context. The supplied-graph test stages the emitted units through the generic object
runner and compares them with the complete C output. This is an explicit IR
fixture, separate from the installed module/include-unit build path. There is no C-context
certificate or source-inspection override.

### Checked native dependency inventory

Set `WOVE_NATIVE_PLAN=1` to inspect a checked source graph. For example,
`WOVE_NATIVE_PLAN=1 wovec build main.wove --jobs 4 -o app`
prints a checked dependency inventory on standard error. It does not change
the module C/header inventory, native include units or normal artifacts;
`modules.json` records physical compilation-unit and object membership.

A `body` row gives the checked function row and the unit assigned by the
existing balance planner. A `unit` row reports the total number of bodies
and the number with full-context reasons. A `type` or `field` row records a
native type or declared field witness, including dependencies reached through
record fields and function signatures. Owner types also record their
potential emitted destructor. The inventory conservatively includes
declared fields reached through the checked Wove graph.

The `foreign-call`, `foreign-macro`, and `foreign-value` rows record
operations declared by Wove bridges. `retain-*` rows give the reason an operation
still needs the original native context, such as variadic arguments, a
checked adapter, or a generated release. Each `header-context` row
associates the original header spelling with an operation in the graph.
The inventory retains the resolved Wove declaration and its selected C
spelling. It does not validate bridge declarations. Clang processes the
emitted native calls and layouts in their actual compilation-unit contexts.

Rows start with `native-plan`, the row kind and the body index, followed by
the use and declaration locations. A location is a file index and two
half-open byte offsets. `file` rows map the indexes to source paths.
The trailing spelling escapes backslash, carriage return, and newline.
The `body` row uses the declaration file column for the planned unit
number. A `unit` row uses its use columns for the unit number, total
body count, and full-context count.

## Structured diagnostics

Use [the diagnostic record](diagnostics/record.wove) to retain an error's
numeric `u32` code and original location. Construct a source location with
`diagnostic_source` and an argument location with `diagnostic_argv`. Source
coordinates are half-open byte offsets in the named file. Argv positions
are zero-based and count from the first user argument after the executable.

Call [`write_diagnostic_json`](diagnostics/json.wove) with the record, its
UTF-8 message, the source name for a source location, a writable output
view, and two bytes of nesting storage. Use the returned `written` prefix
when `error` is zero. The serializer emits one compact object per call.

```jsonl
{"code":24,"message":"Unexpected expression","location":{"kind":"source","file":"example.wove","start":12,"end":24}}
{"code":7,"message":"Unknown option","location":{"kind":"argv","index":2}}
```

Errors 1 and 2 indicate output and nesting capacity. Error 3 indicates an
unknown location tag, and error 4 indicates invalid UTF-8. Discard the
output on failure.

Checked ownership failures also retain a semantic `reason`, the involved
`binding` with its declaration location, and labeled `related` source locations.
When a safe correction follows from the known facts, `help` carries that guidance.
These fields supplement the existing `code`, `message`, and primary `location`.
Code 39 can describe a moved value, a consuming native operation, or an owner
that has not been initialized; the reason distinguishes these cases.

Resolved ordinary fixed-arity Wove calls retain `reason: "call.arity_mismatch"`
with numeric `expected_arguments` and `supplied_arguments`. Zero is a valid
count; other reasons omit these fields. The message names the spelling used
at the call, including an imported alias or selected generic. Its `binding`
labels that spelling as `function called here`, and its `related` location
labels the defining name as `function declared here` in its original file.
Code 35 and the primary whole-call span stay unchanged. Native variadic,
indirect and worker call contracts use their existing diagnostics.

An assignment to an ordinary immutable lexical `let` uses
`reason: "binding.immutable_local_assignment"`. It names the resolved local,
identifies its declaration name in `binding`, and labels the original `let`
form in `related`. Code 37 and the primary assignment-target span stay unchanged;
the target is still checked before the right-hand side. The explanation does
not suggest `let-mut`, since some immutable locals, including borrowed views,
cannot use mutable bindings. Parameters, iteration and pattern bindings,
generic constants, module/native values and field-place writes retain their
existing diagnostics.

For example, a later borrow of a moved owner identifies the original move:

```jsonl
{"code":39,"message":"cannot use moved value 'data'","location":{"kind":"source","file":"borrow_after_move.wove","start":407,"end":426},"reason":"ownership.use_after_move","binding":{"name":"data","label":"binding declared here","location":{"kind":"source","file":"borrow_after_move.wove","start":320,"end":324}},"related":[{"label":"ownership transferred here","location":{"kind":"source","file":"borrow_after_move.wove","start":368,"end":379}}]}
```

A named borrow keeps its loan until its enclosing block ends, including after
its last read. A conflicting access identifies that binding and the original
loan. Its guidance describes this lexical lifetime without changing the
ownership rules or proposing an unsupported block form.

An ordinary value read that exhausts its visible scopes retains
`name.unresolved_value` and a separate `reference` subject. For example,
`cannot resolve value 'missing' in this scope` identifies the authored token
with `reference: {"name":"missing","namespace":"value"}`. It supplies no
binding declaration, related location or repair advice. Callable fallback,
named storage operations and other namespaces keep their own diagnostics.

[`DiagnosticContext`](diagnostics/context.wove) carries checked facts with each
location's original file identity. [`describe_diagnostic`](diagnostics/description.wove)
resolves the explanation and owns its text and original source snapshots in a
`DiagnosticPacket`. Both `render_packet_json` and `render_packet_human` consume
that same packet. Human output presents the reason, labeled excerpts and help;
it performs no checking or repair reasoning. Imported and specialized function
evidence keeps its defining file's coordinates and snapshot.

For bounded serialization of a prepared packet, use `write_packet_json` with
four bytes of nesting storage. The ordinary `write_diagnostic_json` adapter
continues to support plain source and argv diagnostics with two nesting bytes.
The incremental [audit inventory](diagnostics/AUDIT.md) records the remaining
error families and the facts they can preserve.
