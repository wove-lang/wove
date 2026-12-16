<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Saved declaration queries

For a known declaration, select its exact name and defining file:

```sh
wovec inspect function --name decode_character --file stage-2/text/character.wove stage-2/wovec.wove
wovec inspect declaration --name NAME --file FILE [ROOT]
wovec inspect callers --name NAME --file FILE [ROOT]
wovec inspect references --name NAME --file FILE [ROOT]
```

`function` returns the checked contract, references and call edges in one request.
`--file` narrows the canonical defining file. Use the declared name there;
renamed imports appear as resolved reference spellings. Normal profile roots
apply, or supply `ROOT` explicitly. With no configured roots, `--file` supplies
the saved-file root. Use `inspect symbols TEXT [ROOT]` when the name is unknown.

Multiple matches return explicit ambiguity and candidates with file, name span
and line/column locations. Reuse a returned location for a shadowed local or
other ambiguous declaration. Precise expression queries use a saved source
position, such as `inspect expression --file FILE --line LINE --column COLUMN`.
See [symbol discovery and exact names](#symbol-discovery-and-exact-names) and
[saved-source coordinates](#saved-source-coordinates) for the selector details.

Callers that already have a byte position can use:

```sh
wovec inspect declaration [OPTIONS] FILE BYTE_OFFSET [ROOT]
```

The default declaration query exposes authored declarations as JSON through the
installed compiler. `FILE` is a saved Wove file. `BYTE_OFFSET` is an unsigned,
zero-based UTF-8 byte position, not a character, line or UTF-16 position. Every
span is `[start, end)` in the original defining file. EOF selects no declaration.
The query returns the innermost active named `fn`, `struct`, `enum`, `type`,
`let`, `let-mut` or ordinary struct field containing the position. Metadata and disabled subtrees do
not introduce declarations. The default position selection identifies declarations. Checked queries below
resolve function operands to their definitions.

Configured `entry.bin` and `entry.lib` roots come from the normal selected
profile, including profile inheritance and environment expansion in source
paths. Their output paths are irrelevant. The optional `ROOT` replaces that
inventory. Without configured entries, the queried file is the sole root.
`--profile NAME`, `--define NAME[=VALUE]` and `--clear-defines` use the normal
profile and build-mode `defines` resolution. A definition with `=0` is still present.
Inspect accepts no native build flags. It uses the selected profile's normal
frontend options for target selection when needed, without compiling native
code, changing source metadata, or creating a persistent index.

Default JSON is a focused maintenance view. Exact identities, completeness,
configuration, snapshot witnesses, diagnostics and known signatures/types remain
available. Function targets and callers include their names and exact defining name spans;
selected declarations retain lexical owners.
retained function, binding, field and import roles include saved source locations.
`location.line` and `location.column` are one-based; columns count Unicode scalars
and CRLF counts as one line break. Identity rows still belong to their stated
authored or checked projection. Join projections by defining file and original
spans, never by assuming their declaration row numbers are equal.

`--context N` selects zero to eight neighboring lines on either side of a hit
(default two). Zero omits excerpt text while retaining locations; use it for large inventories
that would otherwise exceed the four-MiB response limit. Each `context`
contains its exact half-open byte extent, starting line/column and at most 2048
source bytes, with `truncated` marking a clipped long line/window. Malformed UTF-8
is explicit as `invalid_utf8:true` and `text:null`. Context comes from one prepared
index over the captured saved sources; results do not reread files. Selected
documentation and authored contract previews are also bounded to 2048 bytes and
retain the original spans and an explicit truncation flag.

`--evidence` reveals the already retained native tool/argv/captures, native
category inventory, complete authored metadata and lexical ancestor projections.
It does not perform another check or native observation. Successful raw native
captures and the `authored_metadata`/`authored_context` fields are omitted by
default; consumers of these version-1 optional details must request this flag.
Concise native failures retain their real status/error/cleanup facts and at most
2048 diagnostic bytes; explicit evidence retains the existing bounded captures.
The top-level `presentation` records the context/evidence selection. Neither
option changes graph selection, native options, snapshot identity or completeness.

The version-1 response contains the canonical defining path, snapshot-local file
and declaration row identities, kind, name and original spans. `authored_contract`
contains original signature/type/initializer fragments, with function bodies
omitted. `documentation` includes decoded `text` when a
string is available. `expectations` reuses the established provenance collector:
`value` is decoded, `source` is the original token, and both link and attachment
spans are retained. Test links describe authored expectations, not measured
coverage. Generic contracts retain their authored definition; no specialization
identity or resolved type is claimed.

`complete` describes this authored declaration query and its selected source
graph. Semantic type/ownership/body analysis is explicitly `not_analyzed`, with
`resolved_signature:null`. Existing body errors are not checked by this slice.
The default declaration response contains no reference inventory; checked
queries below add named-function navigation. Target-independent graphs perform
no native observation: `target_status` is `unavailable`,
`configuration.target` is null, and `configuration.target_observation.attempted`
is false. If graph selection reaches a target-dependent cfg predicate, inspect
uses the normal command-scoped target observation once, through the selected
single-executable `CLANG`, with the effective profile frontend options. The
bounded `-###` trace supplies the actual OS, architecture and optional deployment
version; the graph and queried module then use that same context.

`target_status:"observed"` and `configuration.target` describe selection only,
not native representation or body readiness. `target_observation` records the
child status, transport error, overflow and target-observation error.
With `--evidence` it also records the selected tool, packed arguments and bounded
captured output. Its `escaped_bytes` evidence uses
`\xHH` for non-ASCII bytes, controls other than line feed, and backslashes
(`\x5c`). Readable ASCII and line feeds remain unchanged. Errors 1 through 5 mean
argument packing, transport, child failure, output overflow and unusable target
facts respectively. A failed observation retains diagnostic 100 without guessing
a host target or retrying another tool. With the OS established but deployment
unavailable, both deployment bounds remain false under the normal selector policy. Both user and bundled bridges retain the
normal trusted-contract policy.

`snapshot` is a BLAKE2b-256 digest encoded as 43 Base62 digits. It includes exact
loaded source bytes and canonical paths (including bundled providers), ordered
roots, project config, effective frontend options, selected profile and any
retained target observation with its tool/environment/directory witnesses. The
options and defines strings contain NUL-separated normal driver arguments. A
snapshot describes only that request's captured graph; file/node identities are
not stable across edits. Every request reloads saved bytes and checks loaded
source/config snapshots and witnessed target tool/context identities before
rendering. A changed witness suppresses facts as `stale`. The normal command
contract requires implicit wrapper dependencies and the toolchain to remain
stable; opaque dependencies are not certified by an observation. Results are
ordered deterministically.
There is no cross-worktree cache or unsaved-buffer support.

`complete` or `not_found` has exit status 0. `partial` preserves an inspectable
declaration alongside graph diagnostics; `unavailable` means admission,
selection or graph membership blocked the query. These and `stale` return 1.
A response exceeding 4 MiB is replaced by a small `truncated` result with
`complete:false`, rather than malformed JSON or a successful empty inventory.
Invalid invocations/configuration use the existing stderr diagnostics. Output
write failures return 2. A missing declaration is `null`, never an invented
empty reference list.

## Saved-source coordinates

```sh
wovec inspect function --file stage-2/scalar/plan.wove --line 6902 --column 5
wovec inspect references --file hello.wove --line 6 --column 5 [ROOT]
```

`declaration`, `function`, `references`, `callers` and `callees` accept one
exclusive selector: positional `FILE BYTE_OFFSET`, exact `--name NAME`, or the
complete `--file FILE --line LINE --column COLUMN` triple. An optional positional
ROOT and the normal profile, defines and configuration controls apply to all
three modes. Coordinates refer to saved bytes, not unsaved editor buffers.

Lines and columns start at one. Lines are physical CR, LF or CRLF lines; CRLF
counts as one indivisible break. Columns count Unicode scalars, including each
combining mark separately. A tab counts as one scalar, independent of display
width. Each malformed UTF-8 byte counts once, matching diagnostic source
positions. Coordinates resolve to the scalar's leading byte or the boundary
before a line break. There is no coordinate inside a UTF-8 scalar or CRLF pair.

The boundary after the last scalar of a line is valid. EOF is valid, including
line 1 column 1 of an empty file and column 1 of an empty trailing line; normal
half-open selection returns no declaration at EOF. Zero, negative, malformed,
overflowing, missing, repeated, conflicting or out-of-range coordinates are
argument errors. Missing lines and columns are never clamped to another position.

JSON retains the requested pair as
`selector:{"kind":"line_column","line":6,"column":5}` and the resolved
zero-based `byte_offset` separately. Conversion uses the already captured file
from the selected saved-source graph, before the existing selection and checker.
A file outside that graph remains unavailable with `byte_offset:null`; no extra
file read supplies a mapping. All declaration and reference spans remain original
byte spans. Equivalent byte, coordinate and name queries share the same snapshot
and identities. The selector does not enter the snapshot digest. Partial and stale
graphs retain their existing status and coverage limits.

## Symbol discovery and exact names

```sh
wovec inspect symbols blake2b
wovec inspect declaration --name blake2b_mix
wovec inspect callers --name blake2b_mix
wovec inspect references --name blake2b_mix --file vendor/wove-lib/hashing/blake2b/blake2b.wove
```

Discovery compares a case-sensitive literal substring of declared names, rather
than source text or regular expressions. It uses the same active declaration
vocabulary as saved-position navigation: functions, structs, enums, types,
module/local values and ordinary struct fields. Indexed iteration patterns retain
both opening names. Generic instances do not become duplicate authored declarations;
checked queries retain their existing specialization and role coverage. Imported
aliases remain distinct spellings of resolved references in those semantic queries.

Name selectors compare exact declared names across the selected root forest.
`--file` narrows canonical defining-file identity. Normal profile roots apply;
an optional positional ROOT replaces them. Without configured roots or ROOT,
`--file` supplies the existing saved-file root fallback. No repository scan or
persistent index supplies an implicit root.

Multiple matches return `status:"ambiguous"`, `complete:false`, exit status 1, and bounded
`candidates`; they never select the first declaration. Discovery returns `symbols`
with defining identities, name/form spans, one-based Unicode scalar line/column,
nearest named owner and immediate lexical scope. Signature fragments and the first
direct documentation note are authored source previews, capped at 256 UTF-8 bytes
per fragment; at most four signature fragments are shown. Each clipped fragment
retains its complete original span and `truncated:true`.

At most 256 candidates are retained, while `matches` counts every matching admitted
name. Overflow reports truncation and incomplete status. Stale witnesses suppress
all candidates. A unique exact selector passes the same admitted declaration and
saved name position into normal declaration/reference/caller/callee preparation.
Authored candidate rows and checked canonical rows belong to their respective
projections. Original file/form/name spans preserve the cross-projection source
location; join checked caller identities with the checked `function` bundle,
rather than equating an authored row number with a normalized checked row.
Discovery performs no body checking; unrelated body failures do not block it.
Graph admission, cfg, target and later semantic failures retain their normal
partial/unavailable diagnostics. Existing FILE/BYTE_OFFSET forms remain supported.

## Minimal agent workflow

Start with `inspect function --name NAME --file FILE [ROOT]` for a known
function: its contract, references and call edges share one checked request.
Use `inspect symbols TEXT` to discover an unknown name, then select the exact
declaration with `--name` and optionally `--file`. Individual declaration,
reference and caller queries accept the same selector. Edit the
saved file and repeat the same name selector: the snapshot changes without
recalculating a byte position. Use `--file FILE --line LINE --column COLUMN` for a location supplied by an editor
or diagnostic in the saved file. Saved FILE/BYTE_OFFSET queries remain available
for callers that already have exact byte positions.

Run `make test-native-inspect` to exercise the interface with the final compiler.
Target-independent controls install a failing Clang trap. Observation-aware
controls record exact calls, real profile targets, failed/missing tools, deployment
facts and changed configuration/tool identities. The remaining cases cover Unicode byte positions,
same-spelled declarations, nested locals, aliases, generic contracts, profile/cfg
selection, edited sources, unrelated graph failures and bounded output.

## Active module dependencies

`wovec inspect module FILE [ROOT]` returns the selected module and direct
`incoming`/`outgoing` Wove-file imports from one saved graph, without checking
function bodies or observing scalar categories. Edges retain canonical file
identities, decoded paths plus exact authored path/use spans, and requested/local
selectors with function/type/value namespaces and alias spans.

Coverage is the active root forest under the effective profile, defines and
target. Configured roots apply unless ROOT replaces them; without either, FILE
is the sole root, so incoming edges do not cover other repository files or cfg
alternatives. Native/header operations are excluded explicitly; unresolved or
unproven virtual targets and graph failures weaken completeness. Source, config
and target staleness suppress the module and both inventories together, and the
aggregate retains the 4 MiB limit. Existing lazy target selection is the only
possible native observation for this graph-only query.

## Checked named-function queries

```sh
wovec inspect declaration --checked FILE BYTE_OFFSET [ROOT]
wovec inspect references FILE BYTE_OFFSET [ROOT]
wovec inspect callers FILE BYTE_OFFSET [ROOT]
wovec inspect callees FILE BYTE_OFFSET [ROOT]
wovec inspect function FILE BYTE_OFFSET [ROOT]
```

`function` combines the checked declaration, references, callers, callees and
indirect sites in one response, sharing the graph, observations and snapshot.
It accepts named functions; exact local/field/unsupported binding selections
return partial/null facts with `coverage.unsupported_projection:true`. The
aggregate shares the 4 MiB limit and one stale-publication decision. Existing
individual queries retain their behavior.

These queries run the normal Wove type, signature and body planners against the
same captured source graph. Target selection follows the lazy observation policy
above. Between type and signature preparation, genuinely pending native scalar
categories use the normal graph-wide filtered Clang batch: integer/default,
float, double and long double. The authored bridge remains the complete trusted
contract. This does not observe widths, signedness, layouts or bridge correctness,
and does not expand numeric, link, asset or compile-time native work. Pure graphs
retain zero native calls; authored-only queries never classify scalar categories.

`native_scalar_observation` records whether a batch was required, attempted and
completed, its error/capture/cleanup outcome and exact witness digest.
With `--evidence` it also includes actual tool/packed argv and successful category
rows. Record indices belong to this
request's type workspace. Category1 establishes an integer even though its normal
nominal sentinel remains unchanged. The request keeps the full bounded capture;
`--evidence` exposes up to 65536 bytes of each escaped stdout/trace with original lengths
and explicit truncation flags. Native stderr is not mixed into the JSON protocol.
The ordinary compiler retains its existing diagnostic forwarding behavior.

The exact-source category cache and its establishing capture outlive generic
workspace growth. A retry reuses only the same witness and invocation context;
`workspace_reuses` reports those hits. Changed options, launcher/environment/cwd
or the target owner's observed frontend decline older facts. Successful checked
snapshot identities include the stable invocation witnesses and category rows;
random private witness nonce/path spellings remain separate capture provenance.
Source/config and target witnesses are checked again before publication. Opaque
wrapper/frontend dependencies retain the normal command-stability contract.

Signatures publish only after actual classification and normal signature success.
Body/site/use facts publish only after normal body success. A failed or missing
observation preserves its real evidence and source diagnostic with
`native_facts_missing:true`; successful classification can still reach a later
concrete semantic gap. The default authored declaration query keeps its existing
selection behavior.

An exact checked target operand selects its resolved definition. The source and
local tokens of an aliased import select that same definition. A position outside
a target operand selects its containing named function; a call argument does not
select the enclosing call's callee. Declaration and reference queries additionally
select supported lexical/formal binding operands as described below. Callers and
callees retain named-function selection; indirect runtime targets remain unknown.

Checked responses identify `identity_space:"checked_source"`. Their declaration
rows refer to each file's semantic source tree, before generic clones; these can
differ from the raw rows of an authored-only response. File and row identities,
checked `instance` and `caller_instance` numbers, and nominal specialization rows
are meaningful only within the returned snapshot and identity space. Canonical
paths and original byte spans locate saved source across queries.

`declaration.resolved_signature` is an array of checked instances of that original
function definition. An uninstantiated generic has an empty instance array and
explicit incomplete template coverage. Each instance includes ordered parameter
names and canonical types, its result, and exact borrowed-result formal provenance
in `return_origin`. `return_scratch_parameter` names the formal supplying scratch
storage, or is -1. The shared type renderer projects primitives, void, array
owners, slices, place references, fixed arrays, named layouts and interned
callable parameter/result signatures.

An optional type uses `kind:"optional"` with its exact checked `payload` type.
Supported payloads include owned arrays, ordinary nominal records, borrowed
descriptors and native record loans. Array ownership, shared/mutable access and
distinct nominal identities stay on the payload. Caller-backed native records
use `kind:"buffered_record"` with their nominal `element`; the existing
`return_origin` and `return_scratch_parameter` retain their actual lifetime
context. A lexical fallible-slice binding reads its payload from the retained
checked initializer, preserving the original element type rather than assuming
bytes. Without that context its type remains unavailable. No additional language
contexts are admitted: optional array formals and the existing closed ordinary
record-option contexts retain their normal diagnostics.

An established native scalar uses `kind:"native_scalar"`, canonical Wove name,
file/declaration/specialization identity and the known finite `category` code.
`authored_c_type` retains the original opaque source literal and defining-file
byte span. Neither category1 nor C spelling establishes width, signedness, size,
layout, ABI compatibility or limits. `representation` explicitly remains
`kind:"unavailable"` with reason `native_representation_not_retained`.
Resource Owner loan/access context is a separate projection limit and stays
unavailable with reason `native_owner_access_context_not_projected`.

These additions reuse the existing checked tables and observations for function,
field and binding queries. Other type shapes remain unavailable, and
`coverage.type_projection:"partial"` continues to describe the rendering boundary
even when named-function coverage is complete.

References retain definitions, import selections, direct calls, function values,
worker handlers and worker launches as distinct roles. Both tokens of an aliased
selection are retained. `span` is the original expression or name span and
`operand_span` is only its target operand. Specialization type arguments are not
references to the specialized function. Caller and callee inventories contain
only direct calls and worker launches, preserve repeated sites, and retain each
checked instance separately. Function values and receipt-queue handlers are not
ordinary call edges. `indirect_sites` lists the selected function's indirect calls
with null targets; no runtime call graph is inferred.

`complete` describes named-function role coverage in the selected checked graph,
not local-variable, type, field or member references, arbitrary future generic
instances, target ABI facts, or complete type-shape projection. References are
ordered by resolved graph bindings and then checked function/table source order.
Uninstantiated templates, excluded generic-function operand/adapted callback
roles and missing native scalar facts have explicit coverage flags and partial
status. Coarse selector-use bits and spelling-only template mentions never become
exact references.

Signature success remains useful after a body error. Its diagnostic is retained
in `semantic_diagnostics`; body-derived inventories are null because the normal
planner does not publish a completed call array on failure. Native facts required
for planning are capability gaps, not invented types or semantic errors. Ordinary
compiler invocation performs none of the reference projection work.

`inspect references --name SourceNode --file stage-2/source/scan.wove stage-2/wovec.wove`
projects a partial inventory for ordinary nongeneric Wove structs. It includes
exact named operands in committed Wove parameters, returns and ordinary fields,
including supported array and shared/mutable reference wrappers in canonical
and shorthand forms. Imported aliases keep their canonical targets. Each
`parameter_type`, `return_type` or `field_type` row has an authored `owner`;
`span` and `operand_span` cover only the identifier inside the wrapper. Select
that identifier's returned coordinates to navigate the type. Unretained wrapper
positions, constructors, other body occurrences, generics, enum/callable/native
types and import-selector references remain excluded, so `complete` is false. Body errors preserve
independently committed signature facts and diagnostics; signature failures
leave `references` null. Refresh the saved snapshot after edits.

Checked nominal type descriptors include a compact `target` with their canonical
defining `path`, half-open `name_span` and one-based `location`. Use the returned
path and name-span start with `inspect declaration FILE BYTE_OFFSET [ROOT]`, or
pass its line/column through the existing coordinate selector. Keep the same root
and selection context; no spelling-discovery query is needed. Targets belong to
the enclosing response's saved snapshot. Refresh after source edits, and do not
assume separate query kinds have identical snapshot fingerprints.

Nested parameter, result, element and optional types share this target
projection. Callable signatures retain their existing scalar-only operand
boundary. A generic instance points to its authored generic definition while
its existing `specialization` stays separate. `target:null` means the checked
descriptor has no available authored origin; no location is inferred from a use
or a failed body. Targets add no type-use analysis or native work.

## Checked callable aliases

`inspect declaration --checked` selects callable-alias definitions and either
spelling of a published renamed type import. Byte, coordinate and exact-name
selectors share the existing source graph and ambiguity rules. The declaration
keeps its own authored type name, defining span, documentation and `namespace:"type"`;
`checked_type` exposes the normal planner's canonical callable signature.
Same-spelled functions remain distinct declarations.

`selected_binding` describes a selected published type binding. `alias_target`
identifies its actual original provider declaration when that binding proves an
import relation. Inline `fn-type` aliases have `alias_target:null`: sharing an
interned callable signature with another alias or function does not establish a
named target. Arbitrary type-use tokens and unsupported named-alias/re-export
chains receive no additional resolution.

A failed body preserves an established alias signature while making the overall
checked response partial. Failed signature preparation withholds `checked_type`;
independently admitted authored declarations and completed source-graph bindings
can remain available. Each identity states its row domain (`checked_source`,
`authored_source` or `source_graph`). Stale witnesses suppress all source-linked
alias, selected-binding and target facts. Native ABI, emitted names and runtime
behavior are outside this query.

## Checked lexical and iteration bindings

When a later body error blocks local checking, select the local's defining name
with `inspect declaration --checked --name NAME --file FILE [ROOT]`. An exact
original defining-name position works too; ambiguous names still return
candidates whose coordinates select the intended shadowed declaration.
The partial response retains `identity_space:"authored_source"`, the authored
declaration, enclosing owner, location, bounded context and original contract
spelling. `semantic_status:"not_analyzed"` and `resolved_signature:null` keep
that source information distinct from checked types or permissions. References
remain null, checked-local coverage remains unavailable, and the original body
diagnostic and snapshot remain intact. Fix and save the body, then repeat the
query to obtain current committed checked instances. Failed-body uses are not
resolved by spelling; select the declaration itself for this fallback.

`declaration --checked` and `references` also select the exact defining name or
supported use of an ordinary lexical `let`/`let-mut`, function parameter, or
immutable loop counter or admitted array item. Counter declarations have `kind:"loop_counter"` and
`rebindable:false`. Indexed-array counters retain their checked `u32` type for
shared, mutable and consuming iteration; range counters retain their actual
checked `i32`, `u32` or `u64` bound type. A single array item is not a counter.

Array items have `kind:"loop_item"` and `rebindable:false`. Both the second
name of an indexed pair and the sole name of an array loop can expose their
actual primitive scalar or ordinary Wove POD-record type. Shared iteration and
consuming iteration of these copyable values reuse the same checked value facts.
Writable items, borrowed/view items, native layouts and owning or borrow-containing
records remain excluded. No ownership or lifetime behavior is inferred.

`declaration.target` identifies the original file, declaration, defining-name and
owning-function rows in `checked_source` space. Shadowed names remain distinct.
`checked_instances` retains every checked specialization's declared `type` and
instance/formal identity; an authored generic span never chooses a single type.
`rebindable` describes replacement of the binding slot. Its type separately
records shared/mutable access to the referred value. In particular, an immutable
binding can hold a mutable slice, and a mutable scalar reference formal can write
the caller's place without replacing its own parameter descriptor.

The closed reference roles are:

| Role | Established fact |
| --- | --- |
| `definition` | Exact local/formal/counter/item defining name, per checked instance |
| `read` | Checked ordinary value or named view access |
| `whole_assignment` | Checked whole local/formal destination |
| `shared_loan`, `mutable_loan` | Explicit whole named place/view loan |
| `move` | Explicit named nonoptional Wove owner transfer |
| `callable_invocation` | Evaluated named callable binding operand |

`span` locates the checked expression/form and `operand_span` the precise name.
Incidental child reads under a write, explicit loan or move are suppressed.
An invocation's `target` is the static binding identity and `runtime_target` is
null, including when a local's initializer is a function reference. Callable
`type` values render ordered `parameters` and `result` from the checked shape.
There is no inferred runtime call graph.

Counter/item declarations and reads reuse the existing checked binder and operand
targets, including nearest lexical scope and generic source origins. Loop queries
remain partial: native/owning/borrow-containing/writable/view items and writable
loop roles remain excluded. An exact excluded item read selects a partial null
binding result, including named view/owner accesses; it never becomes a complete
enclosing-function query. Binding coverage also excludes case binders, module/global/type/member
inventories, projected/optional/native owner roles, executed paths, transitive
alias effects and lifetime timelines. Identified unsupported roles or unproven
clone-origin mappings make the result partial. `complete` covers only the closed
roles and checked instances in this saved graph, with type rendering still
explicitly partial. References retain repeated instances at shared source spans.

After a body error, established formal types remain available, while checked
local facts and references are unavailable. An admitted ordinary local's exact
defining name retains the authored declaration described above; unsupported
selections still do not substitute an enclosing function. The compiler's original
semantic diagnostic remains unchanged.

## Module constant reads

```sh
wovec inspect references --name private_function_prefix --file stage-2/emit/c.wove stage-2/wovec.wove
```

Ordinary module-level `let` definitions expose `definition` and checked `read`
references. Use the declared name and canonical defining file. A returned read
location, or an exact published import token, also selects that canonical
constant when the source uses a renamed import. Same-spelled locals remain their
own bindings; documentation and string contents are not value reads.

Each reference has the canonical definition in `target`. Read spans identify the
retained value expression, including an explicit borrowed spelling, and `caller`
identifies its containing function. `caller_instance` distinguishes concrete
checked generic instances that share one authored span.

`coverage.uses` is `checked_function_bodies`. Module initializers, import-selector
mentions, compile-time/type/metadata uses and native values are outside this
inventory. Unchecked template bodies and unproven source origins keep the result partial. Unavailable or
failed body facts yield `references:null`, preserving the original diagnostic;
they never become a complete empty read set. Checked declaration queries expose
the same canonical definition without requesting the reference array.

## Checked struct fields

Ordinary struct field declarations are selectable in authored queries, including
field documentation, their owning struct and original type spelling. Checked
`declaration` and `references` queries also resolve exact member operands to that
original field. Canonical `struct:get`, slash paths, nested paths and indexed
struct receivers use the retained checked layout/member ordinal. Equal field
spellings on unrelated structs remain separate identities.

Field references expose `definition`, `selection`, `whole_assignment` and
`initializer` roles. Only a proven final field destination is a whole-field
assignment; mutating an element of an array field retains a selection of that
field. Explicit constructor initializer names use the existing constructed
layout/member relation. Implicit/default initialization, module/global
initialization, native fields, executed paths and transitive alias effects are
excluded. `coverage.symbols` is `ordinary_struct_fields`; completeness covers
these roles in the checked bodies of the saved graph.

`declaration.owner` identifies the original defining struct. `authored_type` and
`type_span` preserve the field's syntax. `checked_instances` keeps distinct
concrete layout/specialization rows and their exact retained declared types.
Generic uses retain separate `function_instance` and `layout` context at the
same original operand span. If concrete instances at one authored operand resolve
to different original fields, the query returns `partial`, `complete:false`,
`coverage.ambiguous_field:true`, and a null declaration/reference inventory.
Specialization traversal order never chooses a target or substitutes its enclosing
function. Selecting each original declaration still exposes its own checked uses.
A field without an established selection type uses
`type_fact_available:false` and `type.kind:"unavailable"`, including an unused
field or a field seen only in constructor initializers. An initializer argument's
type never substitutes for the field's declared type. Uninstantiated templates
retain declarations and explicit incomplete coverage. After a body error,
references are null, authored field declarations remain useful, and the original
semantic diagnostic remains intact.

For a compiler maintenance query, calculate the byte position from saved bytes:

```sh
field_offset=$(python3 -c 'from pathlib import Path; source=Path("stage-2/source/scan.wove").read_bytes(); print(source.index(b"(start u32)", source.index(b"(struct SourceNode"))+1)')
wovec inspect declaration --checked stage-2/source/scan.wove "$field_offset" stage-2/wovec.wove
wovec inspect references stage-2/source/scan.wove "$field_offset" stage-2/wovec.wove
```

Read the owner and concrete type, then follow reference paths and operand spans.
Recompute the position and query again after saving an edit; snapshot-local row
IDs are not persistent symbols. The existing native observation policy remains
unchanged, and pure Wove field queries perform no native calls.

## Authored metadata and lexical context

With `--evidence`, declaration objects include `authored_metadata`: every actual metadata entry
attached to that declaration, including legal positions after ordinary operands
of named forms. Entries preserve `tag`, complete original `source`, file-relative
`span`, and ordinary operand source/spans. `attachment` identifies the owning
file, original source-tree `node`, kind, name and owning/name spans. Unknown tags
remain authored data. Existing decoded documentation, expectation links and
signature fragments keep their current fields.

`authored_context` lists relevant real lexical ancestors nearest first: the
provider module, an enclosing bridge with its opaque header source/span, and
other metadata-bearing containers. Each frame has `relation:"lexical_ancestor"`,
its own attachment, and its own metadata. The projection preserves actual
attachment rather than calculating an effective or inherited lifecycle contract.
The normal compiler owns pragma interpretation. User and bundled bridge
contracts receive the same source projection.

The metadata appears once on the selected declaration; reference and caller/callee
identities remain compact. Authored responses retain their raw source-tree
identities, and checked responses retain `checked_source` identities. Node IDs
belong to the saved snapshot. Every span is a half-open UTF-8 byte interval in the
original defining file, including packed checked field trees. Saved edits reload
metadata and refresh the snapshot. Stale or unavailable declarations and the
four-MiB output limit keep their existing behavior.

This source projection performs no native observation. Checked queries retain
their existing lazy observations and publication boundaries. Checked type objects
separate retained native identity/category and optional payloads from unavailable
native representation. Authored lifecycle pragmas do not establish native widths
or signedness.

## Checked expressions and places

`wovec inspect expression FILE BYTE_OFFSET [ROOT]` selects the innermost
established expression or accepted assignment destination at the saved position.
It uses the normal checked graph once. An enclosing function never substitutes
for a missing expression. Metadata, unevaluated heads and unsupported body
positions return a null expression with explicit unavailable coverage.
Expression queries require a source position; `--name` is rejected.
The shared `--file FILE --line LINE --column COLUMN` selector resolves the
same saved expression once, preserving its requested coordinates separately
from the mapped byte offset.

`expression.source` preserves the exact original span, a UTF-8-safe preview of
at most 256 bytes, and readable enclosing function/module identities. It uses
the shared `--context` control (default two lines, maximum eight), with a
2048-byte excerpt cap. `--context 0` omits context. `--evidence` adds the
snapshot-local checked instance identifier without changing semantic facts or
snapshot identity.

Each `expression.instances` entry carries its exact retained type and static
role. Types include nominal and concrete generic identities, fixed-array
extent/element, views, references, owners, options and callable signatures.
Direct calls/function values retain their selected definition; indirect calls
make no claim about a runtime target. Multiple generic instances return
`ambiguous` with their separate signatures and types. Discovery counts every
match but returns at most 32 instances; exceeding that bound returns
`truncated`. No first instance's type becomes the selected generic type.

`place` separates the exact original root binding and ordinary field target
from evaluated receiver/index links. `root_binding.rebindable` concerns the
binding; `referred_storage` describes its declared view/reference capability.
Neither establishes writable indexed storage. `place.writable` is null when
the existing checked place facts do not prove a Boolean answer. Normalized
paths follow retained links without evaluating receivers or indices again.

`provenance` reports explicit whole-view source bindings and direct borrowed
result source/scratch actuals only when retained by checking. Null means
unavailable, not a proof of no loans, aliases or moves. No executed lifetime,
transitive alias or release timeline is inferred.

A rejected body publishes no expression-array prefix, even from an otherwise
valid function. Independently committed enclosing signatures and the ordinary
owned `semantic_diagnostics` remain available. Uninstantiated templates have
no concrete expression type. Stale source, configuration or native witnesses
suppress expression and signature results. Pure Wove requests make no native
calls; native-dependent queries retain the shared lazy observation policy and
explicit gaps for representation facts that are not retained.
