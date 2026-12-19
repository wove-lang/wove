<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Diagnostic audit

Tracked by [#826](https://github.com/wove-lang/wove/issues/826). This first
inventory describes `938c5059`, before the evidence-preservation work in
[#1260](https://github.com/wove-lang/wove/issues/1260). Codes belong to their
originating subsystem: for example, source code 1 and argv code 1 mean different
things. A code alone cannot always identify a semantic reason.

JSON and human output must present one diagnostic with the same reason,
locations, labeled evidence, and help. Preserve the existing primary code and
byte span when adding evidence. Compute reasons where the facts are checked;
renderers must not inspect compiler graphs or infer reasons from message text.

## Existing error families

The table groups checks with the same information loss. "Available" means the
originating check has the fact; it does not mean that today's public diagnostic
already carries it. Improvements below are work items, not implemented behavior.

| Family and current code | Meaning and current public text | Available facts | Information lost | Concrete improvement |
| --- | --- | --- | --- | --- |
| Source 1–5 | Unexpected delimiter, unterminated literal, bad escape, raw control byte, or invalid UTF-8; `invalid Wove source` | Scanner failure code and exact offending token/byte span | Specific lexical reason | Report the scanner reason; identify the required delimiter or escape syntax only when known. |
| Source 6–10 | Missing root/tag, unmatched closer/opener, extra root input; `invalid Wove source` | Structural failure and original offending token or innermost opener | Expected form and delimiter role | Explain the structural requirement at that token, retaining the opener for an unclosed form. |
| Source 12–14 | Invalid head, misplaced metadata, or retired metadata wrapper; `invalid Wove source` | Head spelling, form position, metadata check | Which syntax rule failed | Name the invalid head or metadata position; explain that metadata attaches to a form. |
| Source 18–20, 22 | Module root/name, declaration, function name, or other unsupported declaration; `invalid Wove source` | Original form, name slot, declaration kind | Distinction between a missing name and unsupported declaration | Preserve a reason tag at the failing check and describe the required form/name. |
| Source 21 | Invalid cfg selection directive; `invalid Wove source` | Predicate kind, operand, effective selection context | Predicate/operand requirement | State the predicate's accepted operand and the malformed operand's span. |
| Source 26 | Malformed use, selector, declaration name, or C header operand; `invalid Wove source` | Provider kind, selected namespace, original operand | Which part of the import is malformed | Identify the required provider/path/selector shape at the existing span. |
| Source 27 | Missing active provider; `invalid Wove source` | Importing use, requested provider path, supplied-file lookup | Requested provider identity | Name the path that could not be resolved; do not claim an I/O cause the lookup did not observe. |
| Source 28 | Active import cycle; `invalid Wove source` | Closing use and active import walk | Earlier participating uses | Label the cycle-closing import and retain the active chain as related evidence. |
| Source 29 | Unavailable selected Wove function or type | Requested export, provider path, selector namespace; `selector_reports.wove` already formats missing exports | Semantic fields are flattened into message text | Preserve export and provider identity as fields; keep the existing useful wording. See #824. |
| Source 30, ordinary Wove definitions | Repeated top-level function/type/value name | Checked namespace, repeated name, original declaration | Owned name/kind and original definition are retained by #1412 | Preserve the existing graph rejection and namespace rules. |
| Other Source 30, 33 | Import/bridge conflict, parameter/field/local duplicate, export collision; `invalid Wove source` | Contract-specific name and earlier declaration, where known | Earlier definition and collision category | Keep these distinct contracts outside the ordinary declaration explanation. |
| Source 31 | Entry module excluded by selection; `invalid Wove source` | Entry module and cfg/target context | Why the entry is inactive | Explain that the selected entry is excluded; report the effective selection facts. Coordinate #1256. |
| Source 34 | Unavailable local/function/record/field; `invalid Wove source` | Requested name, lexical namespace and lookup category | Name and lookup category | Say which name cannot be resolved in which namespace; avoid suggesting a similarly spelled name without checking visibility. |
| Source 23 | Invalid signature, type, generic argument, record field, or C contract; `invalid Wove source` | Expected type/parameter kind, actual operand, defining declaration | Expected versus actual and specific reason | Preserve the failing contract and exact type identities, including defining module for nominal types. |
| Source 24 | Invalid expression/body form, incompatible type, unreachable form, or borrow conflict; `invalid Wove source` | Operation kind, expected/actual type, flow state, conflicting loan | Almost every semantic distinction | Add reasons at individual checks, beginning with named-loan evidence in #1260. Do not interpret every code 24 as a borrow conflict. |
| Source 25 | Invalid scalar or character literal; `invalid Wove source` | Required scalar type, literal bytes, parse/range failure | Literal category and representable range | Distinguish malformed spelling from a value outside the exact type's range. |
| Source 35 | Wrong call arity; `invalid Wove source` | Callee identity, formal count, actual argument count | Expected/actual counts | Report both counts and label the declaration where useful. |
| Source 37 | Assignment to immutable storage; `invalid Wove source` | Target name, original binding, mutability | Binding identity and declaration | Identify the immutable target and label its declaration; suggest `let-mut` only where changing mutability is sufficient and supported. |
| Source 39 | Unavailable owner after a move, consuming operation, or unfilled allocation; `invalid Wove source` | `ScalarStatement.move_site`, `EntryRead.related`, checked origin kind, body and graph related spans | Driver `EntryEmission` drops the origin; code alone does not distinguish a move from unfilled storage | Carry the original cause and binding identity to both renderers. Preserve the invalid-use primary span. #1260. |
| Source 24, named loans | Access conflicts with a lexical loan; `invalid Wove source` | `previous_loan` chain, exact declaration and initializer, access mode, overlapping place | Loan check returns only `bool` | Return the conflicting binding evidence from the check and explain that its loan lasts until block exit. #1260; lifetime changes belong to #1261. |
| Invariants | Bound/UTF-8 failure, invalid bound declaration | Field write, invariant declaration, checked bounds or UTF-8 result | Most texts omit the failed value/bound and declaration | Retain the proven value and violated requirement; label the field's invariant. Preserve existing specific declaration texts. |
| Compile-time constants | Cyclic binding or invalid integer operation | Binding dependency and checked arithmetic operands | Cycle path or arithmetic failure detail | Distinguish overflow, zero divisor and cycle; retain relevant binding/operand spans. |
| Retired C selection 71, 76, 77, 91–93 | Historical native-admission checks removed by #1433 | None required for bridge admission; bridge declarations are trusted | Historical observations remain in their original evidence | Do not restore availability or compatibility proofs. Clang owns native errors; Wove retains its caller, ownership and lifetime checks. Output-protection code 71 belongs to a different subsystem. |
| C probe 72–75 | Native tool failure, malformed output, exhausted workspace, or setup failure | Probe stage, captured process output, capture state | Some process outcomes are flattened into status and public text | Preserve typed launch/capture/child-status facts. Coordinate #1256; never infer tool failure from unsupported-target status. |
| Numeric target | Unsupported f16/f80/f128/i128/i256 or failed capability probe | Required representation and target observation | Effective target and observation evidence | Keep unsupported capability separate from inability to observe it; name the relevant target/capability. Coordinate #1256. |
| Argv 1–8 | Unknown option, missing/invalid value, unexpected positional, duplicate option, malformed internal spec/span, short output; `invalid command arguments` | `ArgParseResult` retains argv and spec indices; specs include value kinds | Spec identity and expected operand kind | Name the option and required kind; label an earlier duplicate when the parser retains it. Treat malformed internal specs separately from user mistakes. |
| Command 11–12 | Unknown command or missing explicit command operand | Command spelling, required operand, original argv index | Unknown spelling sometimes absent from text | Keep existing command-specific missing-source messages; show the unrecognized command and help command. |
| Config 13–17 and JSON parse errors | Wrong object/schema key/value/profile; `invalid project configuration` | JSON node kind, key/value span, schema rule, selected profile | Expected schema type/key/profile and actual JSON kind | Describe the failed schema rule using the original config span; distinguish malformed JSON from invalid configuration structure. |
| File/input 64, publication 65 | Unreadable source/asset or failed retained-C publication | Source/path and observed host operation | Path sometimes absent from text, host failure often flattened | Identify the failed operation/path and retain an observed host error if available; do not guess permission or missing-file causes. |
| Native build 68 | `clang failed with status N` | Tool/phase, actual child status, forwarded stderr, sometimes unit identity | Process facts are not semantic JSON fields | Include tool, phase and real child status in the diagnostic while preserving original native output. |
| Native publication 69–70 | Binary/library staging, changed inputs, argument packing or link-input resolution | Selected target, phase, protection result, argument/link plan | Distinct reasons share generic text and argv location | Retain the specific failing operation and known target; preserve previous outputs and report only an observed safe correction. |

## First evidence path

Source error **101** is reserved for retired C interop contract vocabulary
under [#1272](https://github.com/wove-lang/wove/issues/1272). It applies only
to an exact known old contract head on an active admitted pragma. Disabled
and cfg-unselected forms remain inert for this check; existing cfg/test
errors retain their precedence and unknown extension payloads stay opaque.
The original directive span reaches the ordinary owned diagnostic packet.
When its source is available, the driver prepares the specific old/new
spelling before either renderer runs; otherwise it supplies the truthful
generic `c-ext-*` migration rule. This allocation adds no diagnostic-context
reason or schema field. Numeric opcode 101 is a separate namespace.

In the original `938c5059` baseline, move facts traveled through `scalar/syntax.wove` (`EntryRead.related`),
`scalar/plan.wove` (`BodyPlan`), and `emit/graph.wove` (`GraphPlan` and
`GraphOutput`). They disappeared at `driver/emission/result.wove` (`EntryEmission`).
The driver then called `report_graph_source` with only code and primary span.
These statements describe the dated pre-#1260 evidence, not the current path.

In that same pre-#1260 baseline, `scalar/loans.wove`
(`has_scoped_place_loan`) visited the binding that kept an overlapping named
loan alive, but returned only `bool` and discarded that evidence. This is
historical: the current `scoped_loan_conflict` and `loan_conflict_at` retain
the binding and borrow spans. Both presentations explain that the named loan
lasts until its enclosing block ends; direct non-retaining calls and ended
inner-block loans remain legal. Last-use lifetime changes belong to #1261.

Required controls include same-file and imported-helper move failures, named
shared/mutable loan failures, a temporary call loan that has ended before a
later write, and a named loan whose enclosing block has ended. Check JSON
semantic fields, exact primary/related byte spans, and the corresponding human
labels. Include Unicode and physical line-ending positioning. Recovery after a
failed function and alternative named-borrow lifetime rules are separate work.

## Current move evidence and repair guidance

On `31541ee4`, the existing `ownership.use_after_move` reason already names the
moved binding and retains declaration, transfer and later-access locations in
both presentations. `plan_local` selects the actual transfer; `at_owner_use`
preserves the attempted borrow/move primary, and `expression_error` normalizes
the existing context. The ordinary move-then-borrow case no longer produces the
historical generic text above.

Under [#2208](https://github.com/wove-lang/wove/issues/2208), shared owned help
adds: `Use the value before moving it, or use the new owner.` It requires the
existing non-warning source-located Source39/reason1 with nonempty retained
binding and transfer locations in the diagnostic file. It does not impose
lexical ordering on a transfer from an earlier loop iteration or require source
text availability. Missing facts, wrong codes/namespaces and distinct unfilled,
consumed or loan reasons do not select this guidance. All original code, spans,
precedence and ownership/lifetime acceptance rules remain unchanged. No resolver,
checker, transport or semantic IR field is added.

## Expectation consumers

Field-assignment target failures previously discarded the ownership context
already retained by `check_statement_target`, while expression uses preserved
it. [#1642](https://github.com/wove-lang/wove/issues/1642) carries known Source
39 move/unfilled/consume and Source 24 loan contexts through the existing
`expression_error` normalization. It requires the existing cause and a reason
in the matching code namespace; unknown or absent evidence keeps the generic
fallback. Primary spans, target-before-value precedence, ownership semantics
and existing shared packet descriptions remain unchanged. No target, type or
loan check is repeated.

Changes to a prepared explanation must audit every consumer below. A suite
marker is a scheduling hint, not a complete inventory. Search every TSV JSON
column and recursively inspect JSON/JSONC records; a same-line search misses
multiline records. Classify the rejecting check and retain its code, status and
primary location. Unrelated type and shape failures keep their existing text.

| Consumer | Inputs and runner | Required checks |
| --- | --- | --- |
| Ordinary native CLI | `tests/stage-2/cli/native/**/*.tsv`, `check.py` | Exact JSON, phase stderr, publication protection and any conditional platform selection. |
| Workers | `workers/cases.tsv`, `test-stage-2-workers` | The manifest is active without a suite marker; check the tail after the first failing move or receipt case. |
| Native header profiles | `*/profile-cases.tsv`, `check_native_header.py` | Preserve origin/header substitution, source template, selected declaration, feature profile, C standard and platform. Include extra profiles and exact related-source coordinates. |
| Macro-gated CLI | `macro-modes.tsv`, `check_macro_modes.py` | Four prefix columns select the native row by the real header's macro inventory. An inactive host case is not evidence that another platform passes. |
| Parallel CLI | `parallel/cases.jsonc`, `parallel/check.py` | Message regexes and explicitly retained semantic fields must agree at serial and parallel widths, with tool traces and publication contracts intact. |
| Other structured runners | For example `library/cases.jsonc` | Inspect nested and multiline diagnostic objects even when ordinary CLI manifests have no matching case. |
| Graph and source inspection | Graph manifests, `source_scan.probe.c` | Keep numeric codes and original spans stable, including deliberately unknown target controls; check optional semantic-evidence rows separately. |
| Standalone packet utilities | `diagnostics/json.wove`, `diagnostics/packet.wove` | Preserve caller-supplied plain records and both owned JSON/human snapshots after original source buffers change. |

When a platform cannot be executed locally, distinguish recorded CI evidence
and exact source-contract correspondence from native execution. Keep that
validation boundary explicit in the review handoff. Carry this inventory into
the arity (#1277) and immutable-local (#1279) explanation work.

## Resolved fixed-call arity

[#1277](https://github.com/wove-lang/wove/issues/1277) retains named expected and
supplied argument counts at the final rejecting check for resolved ordinary
fixed-arity Wove calls. The reason `call.arity_mismatch` marks those counts as
available, including zero. The called spelling and defining name retain their
own original file identities and spans through the shared packet. JSON exposes
both counts; human output uses the same prepared explanation and declaration
label. Neither renderer resolves the call again or proposes an argument edit.

Unknown targets, earlier type failures, native variadic contracts
keep their existing diagnostics. Resolved supported indirect calls are explained
separately by #1466. This completes only the resolved
ordinary-call portion of the baseline Source 35 row above.

At master `01b892d2`, the consumer inventory above contains eight existing
code-35 JSON assertions: four indirect-call cases in `function_values/cases.tsv`
and four native-header cases in `wordexp/profile-cases.tsv` across Darwin and
Linux bundled/project origins. These keep their generic explanations. Check
the active host's header assertions in each scheduled C standard with their
original feature flags; an unexecuted platform remains a source-contract
control. Existing numeric graph/source consumers retain their codes and spans.

## Immutable lexical locals

[#1279](https://github.com/wove-lang/wove/issues/1279) retains the resolved
declaration name and original `let` form when `set` rejects an ordinary
immutable lexical local. The checker records
`binding.immutable_local_assignment` at that rejection, before checking the
right-hand side. Both presentations use the shared owned packet for its name,
declaration label and original source snapshots. Code 37 and its primary
target-name span remain unchanged, including under shadowing and in imported
generic bodies.

This explanation does not classify every code 37. Parameters, iteration and
pattern bindings, generic constants, module/native bindings and field places
keep their existing checks and diagnostics. No `let-mut` repair is offered
without retained proof that an ordinary mutable binding is supported.

At master `01b892d2`, the two existing code-37 JSON assertions are immutable
native inline-field writes in `inline-fields/cases.tsv`. Their rejecting field
access check is outside the lexical-local explanation and stays generic. Audit
all TSV JSON columns and recursive JSONC records alongside numeric graph/source
expectations; the latter continue to assert the original codes and spans.

## Unresolved ordinary values

[#1308](https://github.com/wove-lang/wove/issues/1308) records
`name.unresolved_value` only at the completed ordinary expression lookup in
`scalar/plan.wove`. The checked name has exhausted visible lexical, parameter,
generic and selected module values. Callable lookup remains a speculative
fallback; storage, assignment, type, field and variant contracts keep
their existing checks. A bare function name can be absent from the value
namespace even when calling that function succeeds.

The diagnostic's original primary token is the reference evidence. Its
normalized defining file/span reaches one owned packet, which prepares the
exact reference name and `value` namespace separately from binding evidence.
JSON and human text use the same explanation. No declaration, related span,
missing-import claim, spelling correction or repair follows from this miss.
Only this explicit reason bypasses the existing no-related-span context
fallback; other previously discarded reasons remain discarded.

At master `b0e34d9b`, all four code-34 JSON consumers are separate contracts:
an invalid borrow-head binder, an unknown `fn-ref` target, an unknown named
initializer field and an unsupported native-owner constructor type. They stay
generic. All 23 existing numeric graph consumers keep their codes and spans;
the new semantic fixtures assert the ordinary-read reason and absent
declaration/cause evidence independently. The standalone reference packet
checks both presentations after overwriting the original source and filename.

## Unresolved ordinary call targets

[#1325](https://github.com/wove-lang/wove/issues/1325) records
`name.unresolved_call` after ordinary bare-name callable-value fallback and
the final concrete function lookup fail. This describes an unavailable
concrete call target, including an unapplied generic declaration; it does
not assert that a function or name is absent. The present ABI entry,
annotated operation/specialization, indirect signature, non-callable shadow,
function-reference, type, member, constructor and invalid-name checks retain
their existing failures. Target rejection still precedes argument checking.

The original target token supplies the owned reference name and `call`
lookup context. JSON and human use the same prepared explanation, without
declaration, related location, count, help or import evidence. Imported and
specialized bodies retain their authored defining file and source base.
Only the explicit checked reference reasons survive without related evidence;
plain code-34 records and other previously discarded contexts stay generic.

At merged master `4f927108`, 33 TSV JSON code-34 assertions contain two
ordinary-call consumers: `arity-diagnostics.tsv`'s unknown target and
`unresolved-diagnostics.tsv`'s unknown callee, with one human partner. Only
these semantic expectations and the requested unknown-callee graph reason
change. Four of 43 raw code-34 graph consumers have absent ordinary targets
(two caller-edit failures, the unknown-callee context and the conditional
platform target); a fifth calls an unapplied generic. Their numeric codes
and authored primary spans stay unchanged. The other 38 raw contracts,
the other 31 JSON assertions and the plain-record packet control retain
their established behavior.

## Exact builtin scalar arguments

[#1350](https://github.com/wove-lang/wove/issues/1350) records semantic reason
12, `call.argument_type_mismatch`, at an existing code-24 rejection of an
argument root for an already selected ordinary fixed-signature Wove call.
The original primary span and rejection order remain intact. Suffixes, typed
literal forms, lexical scalar reads and scalar parameter reads (including an
implicit scalar pointee) retain canonical expected/actual builtin names.
JSON exposes `expected_type`, `actual_type`, one-based `argument_index` and,
when available, `parameter`. The called spelling and optional formal type
annotation keep their own caller/defining-file coordinates. Both renderers
consume the same owned packet; neither inspects the compiler graph.

The checker uses the published call row and one bounded sibling/formal zip
only after failure. Successful calls do not repeat resolution or walk their
arguments for diagnostics. `EntryRead` grows by 12 logical bytes and
`DiagnosticContext` by 24 logical bytes; these by-value costs also apply to
outcomes without this explanation. Closed diagnostic name keys deliberately
differ from compiler type tags. No generic type-description service is added.

Unselected targets, arity, C-frontend errors, malformed types, nested call
results, generic/substituted/specialized/indirect calls, nominal/native
aliases, permission/ownership/layout checks and unrelated operator children
retain their prior explanations. Earlier move and loan failures retain their
precedence. Parameter names are omitted when their checked snapshot is absent
or invalid. An annotation with a known path and valid span can retain its
note without fabricating an unavailable excerpt. No cast or repair is guessed.

## Lexical and delimiter failures

[#1372](https://github.com/wove-lang/wove/issues/1372) retains central reasons
13–27 at the existing scanner/form-reader failures. A numeric source code is
insufficient: code 2 covers three literal delimiters, code 3 covers two escape
contracts, and codes 7/10 also occur in postfix/index shape checks. Ordinary
configuration and argv errors use overlapping numbers and keep their own text.

| Checked failure | Reason suffix under `source.` | Existing code | Prepared expectation |
| --- | --- | --- | --- |
| Unquoted semicolon | `unexpected_delimiter` | 1 | — |
| Unclosed double quote | `unterminated_string` | 2 | `"` |
| Unclosed backtick | `unterminated_raw_string` | 2 | Backtick |
| Unclosed apostrophe | `unterminated_character` | 2 | `'` |
| Rejected double-quoted escape | `invalid_string_escape` | 3 | — |
| Rejected character escape | `invalid_character_escape` | 3 | — |
| Literal control byte in a double-quoted string | `unescaped_control_byte` | 4 | — |
| Failed whole-view UTF-8 admission | `invalid_utf8` | 5 | — |
| No document root at EOF | `missing_root_form` | 6 | `(` |
| Non-form document root | `expected_root_form` | 6 | `(` |
| Non-bare token immediately after an opener | `expected_form_tag` | 7 | Unquoted form tag |
| Unmatched closer, including a bracket beyond an index | `unmatched_closer` | 7 or 8 | — |
| Unclosed parenthesized form | `unclosed_form` | 9 | `)` |
| Additional document root input | `extra_root_input` | 10 | — |
| Unclosed attached index | `unclosed_index` | 9 | `]` |

Token failures retain their branch reason; form failures add an optional
source-relative opener. The graph preserves those facts across both fatal and
recoverable provider reads. Entry, test and formatting commands prepare the
same owned description. The closed reason supplies JSON's optional `expected`
field, and the human message states the same expectation. Renderers do not
read compiler graphs, tokenize again or classify a public code. Missing tags
can label the immediately preceding opener in its own file. For unclosed forms
and literals the original primary already retains the opening delimiter; no
duplicate note or guessed insertion is added.

UTF-8 admission still precedes every token/structure check, and encountered
lexical failures still precede tag/extra-root checks. Character payload errors
remain code 25 with no lexical explanation. The later `source/strings.wove`
unpaired-surrogate contract maps the text decoder's error 4 to **source 17**,
with its six-byte escape span. It stays generic; it is not the scanner's
source-3 escape check. Empty/multiple index expressions and other postfix
shape failures also retain their existing explanations. A standalone plain
code-3 record does not acquire a reason.

The metadata costs apply to successful reads too: Token grows by four logical
bytes; FormCheck, FileRead and GraphResult each grow by eight. IndexRegion
includes the larger FormCheck. The form reader retains one tag-opener cursor
while scanning. DiagnosticDescription gains one text range; DiagnosticContext
is unchanged. There is no additional parser pass or success-path allocation,
and no zero-overhead claim. A failure without opener evidence needs only the
primary owned source snapshot.

The consumer inventory on master `1bd107ee` has 35 Source 1–10 JSON assertions
across nine TSV manifests plus two human-only source snapshots. Thirteen rows
with 14 assertions need the new explanations; 23 configuration JSON assertions
stay unchanged. The installed formatter's two-column diagnostic table has its
own runner. Recursive inspection of 227 JSON/JSONC files finds eight further
configuration records, all unchanged; five malformed input fixtures are not
consumer manifests. Source/graph probes keep their ordinary numeric rows and
optionally expose retained source context. Packet utilities cover all reasons,
owned buffers, malformed UTF-8, unavailable/invalid opener evidence, plain
records, the actual late decoder contract and exact/short writer capacities.

## Exact integer literals

[#1384](https://github.com/wove-lang/wove/issues/1384) separates malformed
supported spelling from a complete value outside an identified exact integer
range. Reasons 28/29 and canonical integer-name keys reach the existing owned
packet from ordinary/match/module literals and identified literal failures in
computed i32 bindings. JSON's `required_type` and optional string-valued
`minimum`/`maximum` carry the same facts stated in the human message. The
validator and packet preparation share exact decimal-bound data; no renderer
reparses, queries type graphs, narrows a wide value, or invents a parsed value.

The existing Source 25 code and original primary facts stay unchanged. Unknown suffixes,
character/floating payloads, early move/type/lexical failures, arithmetic error
88, shape error 23 and unrelated extent/macro contracts remain distinct. The
new checks do not add numeric syntax, seed validation or guessed repairs.

The [integer contracts](../../tests/stage-2/diagnostics/integers/README.md)
document the 176-program baseline, 376 public cases, twelve graph cases,
packet lifetime/capacity checks, consumer inventory and representation costs.
Twenty-one independently audited existing JSON assertions and two paired
human assertions adopt the new facts; sixteen overlapping Source 25 JSON
assertions and all structured JSON/JSONC files remain unchanged.

## Generic integer arguments

[#1387](https://github.com/wove-lang/wove/issues/1387) carries the existing
reasons 28/29 through `SpecializationKey`, record registration and function
expansion into the owned packet. Only the exact i32 argument validator's
identified failures receive canonical integer-name key 3. Other generic
kind, type, arity and arithmetic failures retain their previous contract.
Normalization, exact key identity, rejection order and primary spans are
unchanged. No evaluator, success-path resolver walk or renderer parsing is
added.

At that rejecting check, the formal node and defining scope are already
available. Its whole parameter declaration is recorded in its own file with
its source base subtracted once. The existing optional related location owns
the provider path and source snapshot before workspace release, and both
presentations label it `required integer type declared here`. Missing or
invalid optional evidence is omitted; a known path remains useful when the
source snapshot is unavailable.

The [generic contracts](../../tests/stage-2/diagnostics/generic-integers/README.md)
cover the frozen parent comparison, public command and graph cases, existing
consumer adoptions, snapshot lifetime and exact/short writer capacities.
`EntryRead` and `GraphSignatures` each grow by one 12-byte logical location;
`SpecializationKey`, `SpecializationRead` and `FunctionExpansion` each grow by
two u32 facts and that location, or 20 logical bytes. Their containing records
inherit the cost. No source token, constant cache, layout row or diagnostic
context grows. The packet uses its existing related snapshot and bounded
text allowance.

## Ordinary declaration conflicts

[#1412](https://github.com/wove-lang/wove/issues/1412) verifies that ordinary
top-level duplicates reject in `source/graph.wove:collect_definition` with
Source 30, before the scalar Source 33 checks. Its existing lookup has already
matched the file, namespace and exact name. Only an earlier ordinary Wove
definition in that file produces reason 30, `duplicate_wove_declaration`;
public numeric codes alone never select this explanation.

The captured kind is the checked namespace: function, type, or value. The
type namespace includes structs, enums and callable aliases, so a struct/enum
conflict is accurately described as a duplicate type declaration. The
existing primary name span stays unchanged. A compact `DeclarationConflict`
retains the earlier name's original file and byte interval through graph
collection, recovery, and native or standalone reporting. The packet owns
the repeated name, kind and original source snapshots before either renderer
runs. JSON exposes `name`, `declaration_kind`, and related evidence labeled
`original declaration is here`; human output uses the same prepared meaning.
No renderer resolves names, parses source, or guesses a deletion or rename.

Import/bridge collisions, duplicate parameters/fields/locals, malformed
signatures and public C export/private-symbol conflicts keep their existing
contracts. Selection, shadowing, separate namespaces, generic declarations,
and bundled/user bridge rules are unchanged. Invalid or missing checked kind
facts retain the standalone generic fallback. Optional original evidence is
omitted when invalid; a known path remains useful without a source snapshot.

The [declaration contracts](../../tests/stage-2/diagnostics/declarations/README.md)
record the frozen baseline, precise consumer adoption, recovery and owned
packet tests. `GraphRead`, `FileRead`, and `GraphResult` each append 16 logical
bytes of conflict facts. `DiagnosticContext` appends one u32 kind, preserving
integer type at field 5; `DiagnosticDescription` appends two text ranges.
Containing records inherit these costs. Scanner tokens, `SourceFailure`,
`GraphBinding` and lookup caches do not grow. Only the rejecting branch
captures a conflict, and no successful resolver walk is added.

## Return-value presence

[#1443](https://github.com/wove-lang/wove/issues/1443) reserves central reason
31, `return_value_count`, with the public identifier `return.value_count`.
The two existing return checks capture expected/supplied counts of 1/0 for a
missing non-void result and 0/1 for an unwanted void result. Source code 24
and the original whole-return or supplied-operand primary span are retained.
The checker normalizes the original file coordinates through the existing
`BodyPlan.context` transport; no record grows.

`DiagnosticContext.arguments` owns these counts. Only the dedicated reason
and one of those two closed pairs make return facts available. JSON publishes
`expected_values` and `supplied_values`; plain code-24, malformed count facts,
and unrelated failures retain their generic contracts. Wrong-type values,
extra operands and earlier lexical/signature failures keep their original
checks and precedence.

The shared description owns the message and supported-form help before
rendering. Both renderers use that prepared meaning and the same original
source snapshot, including imported and recovered files. Guidance describes
one value matching the declared result or a value-less void return; it does
not invent a conversion or offer an edit that could discard effects.

## Unknown Wove struct fields

[#1447](https://github.com/wove-lang/wove/issues/1447) reserves central reason
32, `unresolved_struct_field`, with public identifier `name.unresolved_field`.
The ordinary field selector and named-initializer lookup capture this reason
only after a resolved authored Wove struct has no matching field. The source
code remains 34 and the requested field-token primary span is unchanged.
Malformed names, unresolved receivers/types, native bridge views, enum
variants, synthetic layouts, duplicate initializers and earlier type or
ownership failures retain their existing checks and precedence.

The selected `ScalarRecord` already identifies the declaration's original
file, source base and arena-wide name node. Its parent identifies the
original struct form; the nominal declaration key is file-local. Capture
that location at the failed lookup
and carry it through the existing transient declaration-location slot and
`DiagnosticContext.related`. The former `literal_declaration` field is named
`declaration_location` for both integer requirements and struct lookups;
its position, type and integer semantics are unchanged. No transient or owned
record grows, including the specialization-key record using the same name.

The existing owned reference name/namespace fields identify the requested
`field`; related evidence is labeled `struct declared here`. The shared
message and help are prepared once for JSON and human rendering. Optional
unavailable declaration evidence is omitted or shown without an excerpt;
renderers never look up fields or search the compiler graph. Help asks the
caller to inspect the selected struct's declarations without proposing a
spelling, deletion or rename. A plain numeric Source 34 never acquires the
new reason.

## Resolved indirect-call argument counts

[#1466](https://github.com/wove-lang/wove/issues/1466) reserves context reason
33, `indirect_call_arity`, and public identifier `call.indirect_arity_mismatch`.
The existing `plan_indirect_call` missing/extra checks capture expected and
supplied counts from their checked operand chains. They keep Source 35,
the whole-call missing-argument span, the first excess argument span, and
resolution/result-compatibility precedence. Accepted inline targets contribute
counts without inventing a binding name. Unknown or non-callable targets,
argument type failures, direct/native calls keep their own contracts.

A selected lexical read retains its actual parameter or local declaration.
Capture that name and the written target in the defining caller's original
file and source base; normalization never uses a structurally interned
signature's arbitrary first provider as provenance. The existing
`ResolvedCallArity` and `DiagnosticContext` count/location slots suffice.
Inline or other targets without retained declaration evidence omit it.
No transient, specialization, graph or owned record grows.

The shared owned description prepares the indirect message, called spelling,
optional `callable binding declared here` evidence, and reason once for both
presentations. JSON exposes the existing expected/supplied argument fields.
The dedicated reason requires two nonnegative unequal counts and a source
location. Plain Source 35 and unknown/malformed contexts remain generic.
Neither renderer resolves a target or signature, nor proposes adding values
or deleting potentially effectful arguments. Counts are read only at an
already rejecting check; valid calls do not traverse extra operand chains.

## Concrete scalar return types

[#1506](https://github.com/wove-lang/wove/issues/1506) reserves context reason
34, `scalar_return_type_mismatch`, and public `return.type_mismatch`. The
existing literal and lexical/parameter-read checks already retain closed
builtin expected/actual names. Only a failed expression at the actual return
operand root, with the original whole-operand span and the checked function
result confirming the expectation, acquires this explanation. Source 24 and
all rejecting checks stay in place. Nested operator/argument failures, call
results without retained type facts, nominal/native/array/callable types,
return counts, malformed forms, fallthrough and earlier failures remain on
their existing paths.

The facts reuse `DiagnosticContext.argument_types` with ordinal zero and no
parameter identity; no record grows. JSON exposes `expected_type` and
`actual_type` without inventing an argument index, parameter or called name.
The shared owned description writes the same two names for human output.
Optional `return type declared here` evidence is limited to a matching direct
builtin annotation in the actual function's original signature, normalized
through that function's file and source base. The error-only signature-field
walk never resolves another type or chooses an interned provider. Unavailable
or substituted annotation evidence remains absent. Neither renderer diagnoses
again or suggests a cast, deletion or replacement value.

## Same-type conversion warnings

Warning 1 has explicit `"severity":"warning"`, reason `conversion.same_type`
and an owned `resolved_type`. It is independent of error code 1. Omitted
severity retains the existing error meaning and byte-for-byte error JSON.
Human output uses `warning[1 conversion.same_type]` from the same packet.

Only a successful `check` root reports warnings, after native facts,
invariants and unused-selector errors have completed. Warnings use stderr,
leave successful status and invariant stdout intact, and do not consume the
error budget. Build, format and configuration policy are unchanged.
A rendering or stream failure still fails. Failed-graph retries do not warn.

The reader compares completed integer conversion 33 or floating conversion
140 rows with their evaluated operand's exact type. It does not resolve or
canonicalize types, inspect C, equate widths, change IR or remove operations.
Unvisited and unsupported forms have no warning facts. Native integer names
come from the exact defining row; unavailable labels are omitted, not guessed.
The message and type are owned before rendering. Operand guidance is limited
to ordinary nonspecialized integer function bodies; specialized definitions
and floating casts receive no rounding-sensitive or definition-wide advice.

Within each successful root, the first checked row for an exact original
file/span/type is reported in stable graph order. Distinct concrete types and
separately retained authored step spans remain distinct. Roots are independent:
a shared provider may report once per root, as with existing root reports.
No command-wide log or new warning flags are introduced.

## Exact integer operator operands

[#1546](https://github.com/wove-lang/wove/issues/1546) reserves context reason
35, `scalar_operator_operand_type_mismatch`, and public
`operator.operand_type_mismatch`. Source 24 and the rejecting operand's exact
primary byte span stay unchanged. Only a retained `BuiltinMismatchRead` at
that node can acquire the checked direct parent's exact integer arithmetic
or comparison requirement. The numeric operand requirement, rather than a
comparison's boolean result, must confirm the captured expected type.
Explicit type-operand equality, shifts, floats, unproven types and rewritten
postfix spans keep their established paths. No resolver or checker runs again.

The error-only ordinal zip follows the parent's already checked sibling order,
bounded by its completed unary or binary arity. `ArgumentTypeFacts` transports
the two closed canonical names and the one-based operand index without growing
any record. JSON exposes `expected_type`, `actual_type` and `operand_index`.
The shared owned description writes the same names and ordinal for human
output, without inventing parameter, binding or declaration provenance or
suggesting a cast. Earlier resolution, arity, move, loan, return-root and
ordinary argument failures retain precedence. Valid expressions do no extra
work. Missing, equal or unknown facts retain the generic fallback.

## Proven array index types

[#1565](https://github.com/wove-lang/wove/issues/1565) reserves context reason
36, `array_index_type_mismatch`, and public `array.index_type_mismatch`.
Only an existing `BuiltinMismatchRead` at the actual subscript of a completed
supported descriptor load/store or fixed scalar load/store can acquire this
explanation. Its captured expected type must be exact builtin u32, its actual
type a different closed builtin scalar, and its original primary span intact.
The checked row retains its receiver; the next authored sibling alone is the
subscript. Stored values, receiver failures and arbitrary nested operands
cannot acquire this reason merely because their expected type is u32.

The existing arity and receiver checks still precede subscript evaluation.
The error-only context runs after return, argument and operator explanations
have declined. Source 24, authored canonical/bracket/receiver/nested spans and
resolution, move/loan and inner-operator precedence stay unchanged. Unsupported
pending/projected rows, native/nominal or unproven mismatches, operator-result
indices without retained facts, and range/growth/allocation lengths remain
outside this slice. No new type check, lookup or accepted index rule is added.

`ArgumentTypeFacts` transports the two canonical names with index zero and no
parameter identity; no record grows. JSON exposes `expected_type` and
`actual_type` without inventing an argument/operand ordinal or declaration.
Both renderers consume the same owned message: an array index must have type
u32. No cast, native representation equivalence or replacement is inferred.

## Proven array store-value types

[#1595](https://github.com/wove-lang/wove/issues/1595) reserves context reason
37, `array_store_value_type_mismatch`, and public
`array.store_value_type_mismatch`. Only an existing exact builtin mismatch at
the actual value of a completed supported descriptor/fixed-scalar store can
acquire this explanation. The receiver's checked sibling is the subscript;
the following sibling alone is the stored value. Source 24 and that value's
authored byte span stay unchanged.

The existing planner already seeds the value with its exact receiver element
type and copies that expectation before calling the expression checker. Pass
that existing copied type on the failed path and confirm its closed canonical
name against the captured proof. The parent store result type zero is not an
element expectation. No receiver-layout lookup, spelling inference, new type
check, success-path traversal or record growth is needed.

The error-only context follows existing return, argument, operator and index
contexts. Earlier arity, receiver, index, move/loan and nested failures retain
their causes. Native/nominal or unproven identities, operator/call-result
values without retained mismatch facts, unsupported rows, field assignment,
ranges, allocation and growth remain outside this slice. Accepted storage and
value rules do not change.

The existing two-type facts use index zero and no parameter identity. JSON
exposes `expected_type` and `actual_type`; both renderers use one owned message
without inventing ordinals, declaration provenance or cast advice.

## Ordinary struct field stored-value types (#1610)

Reason 38, `struct_field_store_value_type_mismatch`, publishes
`struct.field_store_value_type_mismatch` only for an existing exact closed
builtin mismatch at the written RHS root of an admitted ordinary field place.
The supported forms are `(set (struct:get p value) rhs)` and `(set p/value rhs)`;
`struct:set` remains unsupported. The statement row is pending until the value
passes. Confirm the already checked kind-52 target, normalized operands, copied
field expectation, RHS identity/span and retained proof on the failed path.
Do not infer a completed kind-97 row or repeat field lookup or type checking.

Use the existing two-type facts with index zero and no parameter identity.
Source 24, authored spans and all earlier contexts/errors stay authoritative.
Plain scalar-reference assignments have no ordinary field-place proof. Native
records, native/nominal identities, constructors, owning replacement, unsupported
partial moves and unproven operator/call results stay outside this slice. No
record growth, ordinal, fabricated field name/declaration or cast advice.

## Exact Boolean control conditions (#1626)

Internal reason 39, `control_condition_type_mismatch`, publishes
`control.condition_type_mismatch` under Source 24. It is a different namespace
from Source 39 ownership errors. Use only a captured closed builtin mismatch
with a copied bool seed at the actual condition root: a parsed statement
if/while root, or the first child of a checked pending value-if row 203.
Statements remain pending; a completed value-if result type is not its
condition expectation. Bool-expected branches and result joins are not
conditions, even if an operand has the same two scalar keys.

Run only on the failed path after existing contexts. Preserve Source 24,
original spans, malformed shapes and earlier name/call/operator/move/loan/
return causes. Reuse two-type facts at index zero with no parameter identity.
No new semantic check, record growth, native/nominal inference, truthiness
conversion, comparison polarity, fabricated declaration or cast advice.

## Prepared generated-name collisions (#1631)

Source 102 is reserved for prepared C-name collisions. Reason 40,
`module_identity_collision`, publishes `emit.module_identity_collision`;
reason 41, `generated_name_collision`, publishes `emit.generated_name_collision`.
Only these exact reasons with Source 102 and a source location select their
fixed messages. Wrong codes, location kinds, absent reasons and unknown reasons
retain the generic packet. No new diagnostic schema, renderer graph lookup,
canonical key/path disclosure or guessed related declaration is involved.

The original preparation failure supplies the primary defining-file span before
measurement or publication. Existing native/export peer conflicts (Source 32),
reserved Wove/runtime names (Source 33), duplicate declarations (reason 30), and
Clang failures (Source 72) retain their separate meaning. Source 101 and its
retired-contract replacement guidance remain unchanged. The C-null opcode 102
belongs to an independent namespace.

## Constructor field-value projection

[#1674](https://github.com/wove-lang/wove/issues/1674) projects the existing
closed scalar mismatch only for a body value rooted directly in a checked
initializer wrapper (51), beneath a completed ordinary constructor (50).
The copied seed, exact primary and selected nominal layout must agree.
Earlier ownership, name, call, operator, shape and field failures retain
precedence. Related field evidence is an error-only ordinal translation in
the already selected declaration chain, without resolving names or types.
Native, synthetic, nominal/owning-type mismatches and unproven results keep
their fallback; static table initializers use a separate existing path.
Source 24 and current byte spans remain unchanged. Internal reason 42 is
`struct.field_initializer_type_mismatch`; naming codes/reasons remain separate.

## Direct call results at explicit return roots (#1685)

The existing failed direct-call result gate retains the selected Wove function,
expected and actual result types, original call node and containing statement.
A failure-only role check admits a closed scalar proof only for that statement's
actual direct return operand. Native, indirect, entry, provenance-bearing,
nominal and owning categories retain their existing paths. Result-before-argument
admission and the whole-call Source24 span stay unchanged. The existing return
projector confirms the exact root and caller result, then uses reason34 and the
actual caller's returns annotation. No renderer, schema or successful path grows.

## Nested direct-call argument results (#1698)

The existing result rejection carries closed builtin facts only for the exact
pending argument root of an already checked ordinary direct call. Both authored
targets must be plain names with selected body-backed signatures and no native,
entry, variadic or provenance contract. The original seed confirms expected;
the selected inner result confirms actual. Source 24, the whole-inner-call
primary and all earlier checks stay unchanged. The existing argument projector
performs its single error-only ordinal zip and publishes reason 12 with the
selected outer formal and actual written target evidence. No resolver, renderer,
schema, accepted-language or successful-path behavior changes.

## Direct call results at exact integer operand roots (#1704)

The existing failed direct-call result check can retain closed builtin facts
for the original pending operand root of a completed exact integer operator.
The selected ordinary plain Wove result confirms actual and the unchanged seed
confirms expected. The shared parent-contract reader preserves the existing
operator context's integer whitelist, result, operand and unary/binary arity
checks. Its existing projector alone walks siblings for membership and ordinal,
then publishes reason 35 without invented binding or declaration evidence.
Source 24, the whole-inner-call span, earlier operator/operand validation and
result-before-later-call-argument precedence are unchanged. Return and ordinary
argument proofs remain separate; excluded contracts and unrelated descendants
stay generic. No schema, resolver, operator support or accepted program changes.

## Ordinary field initializer value shape (#1709)

Reason 43, `struct.field_initializer_value_count`, identifies only the shared
member reader's known missing/extra-value failure when called for a concrete
ordinary Wove constructor. Source 24 and the whole-member primary are unchanged.
Field declarations pass no constructor capability; native aggregates stay on
their existing path. Missing heads and all name, cfg, lookup, duplicate, type
and ownership checks retain their original order and fallback. The reason-only
packet adds no count/type/subject/declaration fields and needs no lookup, walk
or inference. Shared description preparation requires non-warning Source 24
and removes stale optional facts before JSON or human rendering. Missing
required constructor fields and local assignment types remain separate work.
## Boolean operand type projection (#1725)

The existing reason 35 projects closed scalar facts only at the actual pending
operand of completed `bool:not`, `bool:and` or `bool:or` parents. The retained
operator identity has a dedicated internal field; zero means unavailable. It
selects a canonical name and Boolean-expression guidance in the shared owned
packet, without new public fields or renderer inference. Unknown, stale and
wrong namespace/code/warning contexts cannot produce a named Boolean message.
Ordinary direct-call results reuse the same bounded parent-contract reader;
other call contracts retain their existing paths. Source 24, exact byte spans,
earlier validation order and short-circuit lowering remain unchanged. Closed
integer operator messages retain their previous bytes and lack Boolean help.

## Writable local assignment types (#1753)

Internal reason 44, `local_assignment_type_mismatch`, renders as
`binding.assignment_type_mismatch` only for an existing non-warning Source 24
at the actual ordinary writable local's RHS. The checker transports the
already selected lexical declaration identity, preserving absence for other
roles. The failure-only projector confirms the original root/span, retained
seed and declaration type against the existing unequal closed scalar proof.
It copies only truthful authored binding coordinates, never a field or formal.
JSON and human rendering share owned expected/actual text, optional binding
and safe declared-type guidance through existing fields.

The ordinary direct-call failure gate can retain its already selected closed
result only for that same transported local identity, untouched pending seed
and immediate statement parent. Existing return, ordinary argument and operator
proofs remain first. Native, indirect, owning, provenance-bearing, substituted
and unproven categories keep their established paths. No binding/type lookup,
second resolver or role scan repeats; result-before-argument precedence, Source
24, original byte spans, accepted programs and emitted C stay unchanged.

## Resolved non-callable bindings

[#1822](https://github.com/wove-lang/wove/issues/1822), under #826, uses
centrally reserved reason 46, `non_callable_binding`, and public
`call.non_callable_binding`. The public rejection remains Source24 at the
actual written target. Only the existing local non-callable check and the
indirect target check reached after a successful bare value read capture it.
The local gate deliberately precedes availability checking, including a moved
non-callable shadow. The explanation asserts no availability. Earlier read,
loan, native or move failures and exhausted value/function fallback retain
their original contracts; inline targets do not gain this reason.

The checker copies an optional closed scalar name and exact retained local
or parameter declaration. Module/provider declarations are omitted when
source identity is not retained. Existing mismatch storage carries only an
optional actual-name key; no record grows and no argument ordinal, expected
type, signature provider, hidden function, import or repair is inferred.
Both presentations use the same owned message and snapshots.

## Unresolved explicit function references

[#1825](https://github.com/wove-lang/wove/issues/1825), under #826, uses
centrally reserved reason47 `unresolved_function_reference` and public
`name.unresolved_function_reference`. Only `read_function_reference`'s
completed bare-name concrete-function lookup failure captures it. The
original Source34 and target span remain unchanged. A selected unapplied
generic can have a binding without a concrete function row; the explanation
therefore claims no missing function or import. The actual primary token
supplies optional owned reference text and the `function` namespace.

No declaration, type, count, help or repair is inferred, and no record grows.
The registration prepass still ignores failure records and leaves diagnosis
in body order. Malformed/extra/inline operands, operation substitutions,
ABI/signature rejection, earlier specialization/type-template failures and
earlier body errors retain their contracts. Plain standalone Source34 stays
generic. Shared reference namespace writing preserves existing value, call
and field meanings independently of numeric source-code overlaps.

## Unresolved ordinary assignment targets

[#1830](https://github.com/wove-lang/wove/issues/1830), under #826, uses
centrally reserved reason48 `unresolved_assignment_target` and public
`name.unresolved_assignment_target`. Capture only the assigning
`module_binding.ltz` failure after existing shape/name/local/formal/constant
checks. Canonical `set` and exactly-one-RHS receiver `.set` use the same
ordinary assignment gate. Source34 and the precise destination token remain
unchanged, with destination failure before RHS planning.

The original name and `value` lookup namespace are owned through existing
reference fields; no record grows. Functions/types are separate namespaces,
later locals are not visible, and the message claims no absent name/import.
No declaration, type, count, help, repair or second lookup is added. Only the
explicit captured reason survives existing statement-target normalization.
Immutable/formal/module destinations, field/path failures, malformed forms,
multioperand receiver dispatch and earlier errors keep their own contracts.
Plain standalone Source34 stays generic.

## Exact array range endpoint types

[#1833](https://github.com/wove-lang/wove/issues/1833), under #826, uses
centrally reserved reason 49, `array_range_bound_type_mismatch`, and public
`array.range_bound_type_mismatch`. Only an existing Source24 mismatch at the
actual start or end root of a checked range can supply this role. The row
retains its receiver and the two endpoint sibling links; the precheck seed
and captured expected key must both be exact builtin u32, with an unequal
closed actual scalar. Canonical and existing receiver syntax keep their
original endpoint spans and first-failure order.

Existing two-type facts have index zero and no parameter identity. No record
grows, and no ordinal, declaration, native/nominal representation, cast or
repair is inferred. Projection runs only after earlier failed-path contexts;
there is no new check, lookup or successful-path traversal. Existing index
and store diagnostics, unresolved names, moved/borrowed sources, malformed
range shapes, literal range failures, and whole operator/call results without
a retained mismatch keep their contracts. Both renderers use the same owned
message and canonical type names.

## Exact runtime allocation count types

[#1838](https://github.com/wove-lang/wove/issues/1838), under #826, uses
centrally reserved reason50, `array_allocation_count_type_mismatch`, and
public `array.allocation_count_type_mismatch`. Only an existing Source24
mismatch at a checked alloc/try-alloc row's exact retained count root can
supply this role. The original source span, copied u32 seed and captured
expected key must agree, with an unequal closed actual scalar. The parent
publishes its count link after shape, element layout, owning-element and
result compatibility checks; those checks retain their original priority.

Reuse two-type facts at index zero with no parameter identity. No record
grows and no ordinal, declaration, native/nominal representation, cast or
repair is inferred. Projection runs only after earlier failed-path contexts;
there is no new check, lookup or successful-path walk. Repeat's compiletime
fixed extent and element initializer and standalone Type:alloc have separate
roles, not runtime count operands. Names, calls, moves, loans, malformed
forms, literal magnitude priority and unproved results keep their contracts.
Both output formats share the same owned message and canonical type names.

## Exact repeated element value types

[#1842](https://github.com/wove-lang/wove/issues/1842), under #826, uses
centrally reserved reason 52, `array_repeat_value_type_mismatch`, and public
`array.repeat_value_type_mismatch`. Only the single direct value root of a
completed kind-72 repeat can project its existing Source24 mismatch. The
original span, copied exact element seed and selected fixed layout's closed
builtin element code must agree with the captured unequal scalar proof.
Extent, enclosing-result, owning-repeat, arity and earlier failures retain
priority. Fixed lists, runtime allocation counts and unproved results keep
their separate contracts. Projection is failure-only and uses indexed retained
rows; no storage, resolver or traversal is added. Both renderers share the
ordinary owned two-type message without invented ordinals or provenance.

## Exact fixed-list element value types

[#1845](https://github.com/wove-lang/wove/issues/1845), under #826, uses
centrally reserved reason 53, `array_list_element_type_mismatch`, and public
`array.list_element_type_mismatch`. Only a direct value root of a completed
kind-71 list can project its existing Source24 mismatch. The direct parent,
retained first-value boundary, copied element seed and selected fixed layout's
closed builtin slot code must agree with the captured unequal scalar proof
and original span. Preorder and generic-clone link rebasing preserve direct
membership without a sibling scan or ordinal reconstruction. Earlier extent,
layout, enclosing-result, arity, move/loan and nested failures keep their order.
Repeat's reason52, allocation counts, nominal/native/owning elements and
unproved results stay separate. Projection adds no storage, resolver or
successful-path work; both formats share the ordinary owned two-type facts.

## Exact pushed value types

[#1856](https://github.com/wove-lang/wove/issues/1856), under #826, uses
centrally reserved reason 54, `array_push_value_type_mismatch`, and public
`array.push_value_type_mismatch`. Completed push261/try-push611 rows already
retain the exact value in first and checked receiver in projection. The
original span, copied element seed, canonical receiver slot code and captured
unequal closed scalar mismatch must agree. No outcome is inspected again;
shape, receiver permissions/loans, outcome and result admission retain their
priority. Later value ownership/type checks keep their existing ordering.
Other growth/count operands, native/nominal/owning values and unproved results
remain separate. Projection adds no resolver, sibling scan, storage or
successful-path work; both formats share the ordinary owned two-type facts
without invented names, declarations or ordinals.

## Exact reserve capacity types

[#1861](https://github.com/wove-lang/wove/issues/1861), under #826, uses
centrally reserved reason 55, `array_reserve_capacity_type_mismatch`, and
public `array.reserve_capacity_type_mismatch`. Only the direct capacity root
of completed reserve/try-reserve kinds 264/265 can reuse its original Source24
span, copied u32 seed and captured unequal closed scalar proof. The retained
receiver must be an owning array; its element type does not determine capacity.
Earlier shape, receiver, loan and result failures retain their order, as do
later operand effects. Getter, remove, truncate, allocation counts and pushed
values keep separate contracts. Projection is failure-only and indexed, with
no storage, resolver, sibling traversal or successful-path work. Both formats
share the ordinary owned two-type facts without invented provenance.

## Exact truncate lengths and remove indices

[#1865](https://github.com/wove-lang/wove/issues/1865), under #826, uses
centrally reserved reason 56, `array_truncate_length_type_mismatch`, and
public `array.truncate_length_type_mismatch` for a truncate length. Remove
indices reuse reason 36, `array.index_type_mismatch`, through a separate
kind-262 direct-first branch; ordinary access/replacement receiver/index
link assumptions are unchanged. Only completed kinds 263/262 with the exact
direct operand and checked owning receiver can reuse Source24, its original
span, copied u32 operand seed and captured unequal closed scalar proof.
Neither the element nor operation result supplies the operand expectation.
Distinct statement/result admission, earlier receiver/arity/loan errors,
magnitude checks and later operand effects keep their existing order.
Unproved whole results and nominal/native operands remain separate. The
failure-only indexed projection adds no resolver, walk, storage or successful
work; both formats share owned two-type facts without invented provenance.

## Exact enum payload types

[#1870](https://github.com/wove-lang/wove/issues/1870), under #826, uses
centrally reserved reason 57, `enum_payload_type_mismatch`, and public
`enum.payload_type_mismatch`. Only the direct payload root of a completed
kind-211 constructor can reuse its original Source24 span, copied declared
payload type and existing unequal closed scalar proof. Selected enum layout,
variant bounds and the retained first-value link establish membership without
member lookup or a sibling walk. Expected type is the selected payload type,
not a fixed scalar. No variant/declaration labels or argument ordinal are
inferred from the retained variant number. Nominal/result identity, variant
lookup, payload arity and later move/loan/literal/nested effects keep their
existing order; owning, native, nominal and unproved mismatches remain on
their prior paths. Projection adds no resolver, storage or successful work;
both formats share the ordinary owned two-type facts.

## Selected enum payload arity

[#1876](https://github.com/wove-lang/wove/issues/1876), under #826, uses
centrally reserved reason 58, `enum_payload_arity_mismatch`, and public
`enum.payload_arity_mismatch`. The existing selected-variant rejection sites
capture only expected shape zero or one in the cause/counts envelope, with
supplied always -1 (unavailable). A unit surplus proves at least one value;
a payload surplus proves at least two, neither an exact total. Messages state
only no payload or exactly one payload. No total, variant label, declaration
or ordinal is reconstructed. The whole-form missing/unit primary and first
excess-operand primary remain unchanged after existing result/type/variant
precedence. No lookup, member walk, operand scan, record/storage or success
work is added; payload type diagnostics remain a separate failure contract.
Both renderers share the owned categorical message and reject malformed
expected/supplied packets rather than presenting a count as exact.

## Duplicate enum match cases

[#1888](https://github.com/wove-lang/wove/issues/1888), under #826, uses
centrally reserved reason 59, `duplicate_enum_case`, and public
`match.duplicate_enum_case`. Only the ordinary enum branch's existing
`seen[ordinal] == 1` rejection sets the cause after subject type and actual
variant resolution. Source33 and the later authored pattern's byte span stay
unchanged. Both statement and value transports retain that explicit cause;
renderers accept only non-warning Source33 with a source primary and share the
owned categorical message `enum variant already has a case`. Stale type,
count, name, help and related-location evidence is discarded.

The seen table retains a bit, not an earlier arm span. No previous-arm search,
variant-declaration label, count, missing-name list, member walk or extra
resolver is added. Successful matching and its policy are unchanged. Scrutinee,
result, variant lookup, arm/binder shape and ownership checks keep their
original order. A genuine underscore variant remains an ordinary case.
Source78 coverage, integer cases and declaration duplicates remain separate;
in particular, the early no-arm value-match rejection still precedes subject
resolution and is not reclassified as proven enum coverage.

## First missing enum match variant

[#1896](https://github.com/wove-lang/wove/issues/1896), under #826, uses reason
60, `missing_enum_case`, and `match.missing_enum_case`. Only the resolved-enum
half of the existing final coverage guard records it. Source78 and the original
whole-match primary remain unchanged through both statement and value transports.
Integer fallback, unresolved and early no-arm value-match causes are untouched.

A failure-only declaration-order walk compares the checked member chain with
retained seen bits. It captures one verified original variant head using the
selected layout's file/source base; arena-wide names differ from file-local
declaration keys. JSON's singular `first_missing_variant` and the shared message
never imply a complete list. Its actual variant declaration supplies related
evidence; optional enum-definition evidence is omitted. Fixed total/covered
counts reuse the existing expected/supplied pair only under this explicit reason,
producing `missing_variant_count` rather than call/value-count fields. No owning
name list, new envelope field, resolver, successful-path scan or policy change is
added. Names and snapshots are owned before presentation, and unavailable
optional evidence is omitted without reconstructing provenance.

## Duplicate struct field initializers

[#1902](https://github.com/wove-lang/wove/issues/1902), under #826, uses reason
61, `duplicate_struct_field_initializer`, and `struct.duplicate_field_initializer`.
Only the existing constructor target-equality guard sets it. Source33 and the
later authored field-token primary remain unchanged. The guard already has the
first matching initializer row, so no search, successful-path traversal, count
or owner collection is added. The related span is that entire first authored
initializer form in the constructor/caller file, never the selected layout's
field-definition namespace. Invalid optional raw-row/source evidence is omitted.

The existing fixed original-location slot carries this reason-scoped prior site.
Ordinary expression transport and admitted typed constant-table forwarding retain
it; direct global constructor forms retain their earlier admission errors. Both
renderers share an owned primary field spelling, a precise message and the actual
first-initializer label. Only non-warning Source33 with a source primary accepts
this cause; unrelated facts and invalid/foreign/nonpreceding locations are dropped.
Existing reasons32/42/43, result/layout/scoped admission, shape/lookup order and
duplicate-before-unevaluated-value precedence remain unchanged. The admitted
project-native guard shares these Wove initializer checks without revalidating C,
adding admission or changing required native facts/error72. Missing fields and
broader type explanations remain separate.

## Generic operation signature evidence (reason 51)

`generic_operation_signature_mismatch` uses Source24 and public reason
`generic.operation_signature_mismatch`. The primary is the supplied operation
operand; binding and related evidence retain the concrete function declaration
and required signature respectively. It carries no runtime argument index,
parameter name or builtin-scalar mismatch facts.

Complete expected/actual signature text is captured while semantic tables remain
live, then copied with source snapshots into the ordinary owned diagnostic
packet. JSON and human rendering consume that same message. The separate
captured owner stores only byte ranges and owned text, never layout IDs or
source-table borrows. Malformed, incomplete or unrelated captured ranges retain
a truthful generic signature-mismatch explanation without invented type fields.
Wrong codes, argv diagnostics and warnings retain the ordinary fallback.
Existing u64 packet sizing, complete-write checks and short-output behavior
remain in force; allocation retains its existing runtime policy.

## Duplicate ordinary lexical locals

Reason 62, `duplicate_local_binding` / `binding.duplicate_local`, explains only
same-block collisions with an earlier ordinary `let` or `let-mut`. The completed
scope comparison already owns the repeated name and earlier local name. Source33,
primary bytes, outer-block shadowing and initializer-check precedence stay the
same. The owned context carries that earlier name/location; JSON and human output
share the prepared explanation and `Use a different name for the new binding.`
guidance. Parameter, iterator/payload, import and top-level collisions remain
separate contracts. Wrong-code, warning and non-source packets keep their generic
fallback; unavailable optional evidence is omitted. See the [focused controls](../../tests/stage-2/diagnostics/duplicate-locals/README.md).

## Duplicate ordinary function parameters

Under #826, reason63, `duplicate_function_parameter`, and
`binding.duplicate_parameter` explain only the existing ordinary function
parameter-name conflict. `read_parameters` already finds the earlier checked
parameter after validating the repeated declaration's shape, metadata and type.
The failure now retains that name's defining-file byte interval. Source33, the
later-name primary and every existing rejection boundary/precedence remain intact.
Native signatures, generic parameter declarations and local/header collisions
retain their separate diagnostics.

Ordinary and specialized graph-signature failures forward this reason through
existing EntryRead/GraphSignatures context and location fields. No context or IR
layout grows, no new successful-path scan occurs, and no resolver runs during
presentation. Shared owned JSON/human text names the duplicate, labels the prior
parameter and suggests a different name for each parameter. Only non-warning
Source33 with a nonempty source primary accepts this reason; unrelated facts and
foreign, late or unavailable optional evidence are omitted. The human renderer
remains unchanged. The native cases retain imported/CRLF spans, initializer and
call/type precedence, excluded generic33 cases and accepted executions; packet
controls cover lifecycle, namespace, fallback and output capacity.

## Duplicate ordinary struct field declarations

Under #826, reason 64, `duplicate_struct_field_declaration`, and
`struct.duplicate_field_declaration` explain the existing ordinary field-name
conflict in `register_nominal_type`. `find_member` already supplies the actual
first member row. At the completed rejecting guard, its original first-child name
is retained with the existing file/source base; Source 33 and the repeated name's
primary are unchanged. Enum members and C bridge declarations keep their separate
contracts. Syntax/metadata/fixed-array/type/layout ordering is preserved, including
existing duplicate-before-deferred-type, extent and initializer outcomes.

Existing EntryRead.reason/declaration_location carry the evidence unchanged through
module registration into GraphSignatures.context. The original failed-preparation
branch forwards only this explicit Source 33 reason into GraphPlan context; all
unrelated literal-only fallback construction stays intact. No record/context/IR
layout grows, no new successful-path scan or type/C admission check is added, and
the renderer performs no lookup. Shared owned text names the repeated field,
labels its earlier declaration and suggests a different name for each field.
Only non-warning Source 33 with a nonempty source primary accepts the reason;
stale counts/types/related facts and invalid or unavailable optional evidence are
omitted. JSON and human views share that packet; the human renderer is unchanged.


## Duplicate ordinary enum variant declarations

Under #826, reason 65, `duplicate_enum_variant_declaration`, and
`enum.duplicate_variant_declaration` explain the existing ordinary variant-name
conflict in `register_nominal_type`. The completed `find_member` result supplies
the actual first member row and authored name; the repeated-name Source 33 span
and all earlier shape, metadata and type/selection errors remain unchanged.
C bridge members retain their separate contract. Unsupported generic-enum syntax
remains rejected; this adds no enum, payload, layout, ordinal or match semantics.

The dependent layer extends the existing field-64 member context through
`GraphSignatures.context` and prepared-graph failure forwarding only for the
bounded 64/65 pair. No record grows and no renderer searches or resolves a name.
The shared sanitizer accepts only non-warning Source 33 with a nonempty source
primary, clears stale facts and retains an available same-file earlier name.
Owned text names the repeated variant, labels the previous declaration and
suggests a different name for each variant. Both renderers use that packet.
See the [focused controls](../../tests/stage-2/diagnostics/duplicate-enum-variants/README.md).


## Binary entry signatures

Under #826, reason 66, `binary_entry_signature_mismatch`, and
`entry.signature_mismatch` explain only completed binary-main parameter/result
rejections. The contract remains exactly one `&[]&[]u8` parameter and an `i32`
result. Root/mode selection, Source 23, primary spans, result-before-parameter
ordering and earlier malformed/unknown/provenance errors remain unchanged.
Library and test roots retain their existing main requirements and exclusions.

A small private `CheckedSignatureResult` preserves the already resolved
incompatible entry result at its original guard before the old reader zeroes
it. The existing generic-requirement caller keeps its u32 wrapper; each path
resolves once. Existing EntryRead counts/type keys and GraphSignatures context
transport the witness without growing semantic signature or diagnostic records.
Presentation accepts only explicit non-warning Source 23 source witnesses,
clears stale facts and copies the original incompatible primary into shared
owned JSON/human text. If source text is unavailable, an already captured closed
type name can supply the actual result; no renderer resolves or guesses a full
signature. See the [focused controls](../../tests/stage-2/diagnostics/binary-entry-signatures/README.md).

## Scalar operator arity (#2219)

The existing `plan_operator` guard retains its required arity and counts actual
operand siblings only on rejection. Source24 still points at the full operator
form before operand type checking; earlier result and metadata failures keep
their precedence. Reason `operator.arity_mismatch` owns the written operator,
exact expected/supplied operand counts and guidance in JSON and human output.
No function declaration, scalar type or semantic acceptance is inferred from
these counts. Invalid standalone facts retain the generic fallback; unavailable
source omits optional spelling while preserving the checked counts.

## Direct call results used as truncate lengths (#2220)

At the existing failed ordinary call-result compatibility check, a small
failure-only bridge retains closed scalar facts only for the original pending
truncate-length root. It reuses the established ordinary-contract and plain
written-target checks, then asks the existing mutation projector to confirm
the checked owning receiver, direct operand link and exact `u32` seed. Reason
`array.truncate_length_type_mismatch` explains the required and actual types
over the unchanged Source24 call span in both presentations. It precedes later
call arguments just as the original result check does.

Native, indirect, owning, nominal and provenance-bearing contracts retain their
existing fallback. Remove and range call-result roles remain separate work;
no callable syntax, resolution or semantic IR is expanded.

## Direct call results used as range bounds (#2225)

The qualified #2220 failure bridge now also delegates to the existing range
projector. The unchanged pending root, plain selected ordinary callee and
closed result facts must agree before reason49
`array.range_bound_type_mismatch` can explain either retained endpoint link.
The range projector keeps its receiver, shape and exact u32 seed proof; no
mutation-only reason is applied to a range. Earlier receiver, shape, start
bound and result-compatibility failures retain their original order and spans.

Canonical and receiver forms accept the same u32 helper results. Native,
indirect, nominal, owning and provenance-bearing results retain their existing
contracts, as do nested operands and distinct array roles. This updates the
previous call-result exclusion only for the proved start/end root slice; no
semantic IR, ownership, range conversion or lifetime rule changes.

## Selected call results in Boolean predicates (#2245)

Reuse reason 39 at the existing failed selected-result guards. Ordinary plain
Wove contracts and already-supported resolved callable layouts may retain only
closed builtin mismatches at unchanged seeds/targets/spans. The condition
projector owns the actual parsed if/while root or pending value-if first child;
branches, joins, arguments and operator operands remain separate. Deferred
callable gates/completion forward the same proof after prior contexts. Preserve
Source 24, whole-call primaries, target/provenance/ownership precedence and the
existing result-before-later-arity/argument order. No new resolver, IR, type
rule, renderer lookup, native/nominal inference, provider provenance or advice.

## Fixed-return value-if call arms (#2248)

A separate failed-path capability proves the actual return's direct pending203
value-if, exact then/else wrapper and first-child links, original call/selected
target/seed, and copied closed expectation matching the caller result. Existing
immediate-return helpers remain unchanged. Reuse reason34 return.type_mismatch
and two-type rendering, preserving absent binding/declaration evidence and exact
Source24 whole-call primaries. Forward supported deferred callable failures
after earlier contexts. Preserve shape/predicate/target/provenance/ownership,
then-before-else and result-before-later-argument order. Inferred joins, other
consumers, nested contexts and non-call arms remain separate. No new resolver,
IR, type behavior, representation inference, provider provenance or advice.

## Completed value-if branch types (#2255)

Centrally reserved reason68 control.branch_type_mismatch is captured only at
the existing completed right-arm guard after left-arm validity, for unequal
closed builtin then/else types. Reuse the two-key payload and explicit semantic
normalization; JSON names then_type/else_type, never an enclosing expected or
actual contract. Preserve Source24, original else spans/carets and absent
binding/declaration evidence. Shape, predicate, target, arity, argument and
ownership failures retain order; equal-type value failures and native/nominal/
owning keys remain generic. No record/IR/resolver/type/runtime change or advice.

### Typed array call-result diagnostics (#2264)

Selected ordinary and resolved callable result failures retain closed type facts
at the original list/repeat value root. The existing projectors corroborate the
copied seed with the explicitly selected nonowning fixed layout and direct value
link, including deferred inline target-gate and completion paths. Reasons52/53,
Source24, whole-call spans and result-before-later-argument order are preserved.
No resolver, renderer, IR or type behavior changes. Exact paired CLI and graph
cases cover supported targets and retained count, arity, argument, target,
ownership, native and nominal failure boundaries.

### Selected struct initializer call results (#2269)

The existing failed selected ordinary and checked callable result guards retain
closed facts only at the original call node/span/target/seed under a completed
ordinary constructor's exact field wrapper. Both constructor spellings share
that selected layout and ordinal. The existing reason42 projector owns types
and optional evidence from the selected field declaration; reason43 remains the
whole-member value-count owner. Both deferred inline error routes forward the
same retained proof. Earlier structural, count, ownership, target and argument
causes and result-before-later-argument order remain unchanged. No resolver,
renderer, reason, IR, record/type or successful-path behavior is added.

### Selected enum payload call results (#2271)

The existing failed selected ordinary and checked callable result guards retain
closed facts only at the original call node/span/target/seed under a completed
selected enum constructor's exact payload link. Canonical, type-receiver and
short spellings share the selected enum identity and checked variant ordinal.
The existing reason57 projector owns the closed selected payload contract, even
when another variant owns storage; reason58 keeps payload arity. Both deferred
inline error routes forward the same proof. Variant, arity, argument and move
causes and result-before-later-argument order remain unchanged. No resolver,
renderer, reason, IR, record/type or successful-path behavior is added.

### Selected array and field write-value call results (#2276)

Existing failed ordinary/plain and checked-callable result guards retain closed
facts only for the original target/node/span/seed and direct selected write
value. A shared error-only helper delegates to existing reasons37/38: array
stores require kind40/74 and the checked receiver/index/value links; fields
require existing set syntax, normalized selected target, checked projection and
exact RHS/type. No completed assignment statement is assumed. Both deferred
inline error routes forward the same proof. Local44 stays unchanged. Earlier
index36, field, immutable, move, arity/argument and provenance causes retain
their order. Replacement/exchange, nested values and unsupported struct:set
remain separate. No resolver, renderer, reason, IR, transport record, type or
successful-path behavior is added.

### Call results at checked array indices (#2293)

Selected ordinary and checked-callable result failures now delegate to the
existing exact-subscript or remove-operand projector for reason 36. They retain
the original call span, closed u32 expectation and unequal actual builtin, and
publish the same proof at both deferred exits. Receiver links distinguish index
from stored value; resolution, earlier contexts and result-before-argument
precedence remain unchanged. The existing remove-call-result consumers are
explicitly adopted. Native/nominal/owning results and unsupported parents retain
their prior failures. Paired public and graph fixtures cover supported spellings,
targets, nesting, byte coordinates, accepted u32 operations and exact exclusions.

### Call results at checked allocation counts and reserve capacities (#2295)

Selected ordinary and checked-callable result failures delegate to the
existing exact allocation-count and reservation-capacity projectors for
reasons 50/55. Completed operation links, copied u32 seeds, original call
spans and all element/layout/result or receiver/permission prerequisites
remain authoritative. Both deferred exits publish the same captured proof.
The two retained call-result pairs/graphs explicitly adopt those reasons.
The reserve call-argument pair/graph also adopts reason 55 at the original
whole-call primary, preserving its result-before-argument rejection. Other
retained expectations, earlier contexts and result-before-argument
order remain unchanged. Paired fixtures cover admitted spellings/targets,
correct-u32 acceptance, byte spans and native/nominal/ownership/other-role
exclusions without new semantic admission or diagnostic transport.

### Call results at checked pushed-element roots (#2298)

Selected ordinary/plain and checked-callable result failures delegate to the
unchanged push-value projector for reason 54. Original call/target/node/span,
copied exact closed element seed and canonical owning-slot identity remain
authoritative after receiver permission/loan, outcome and operation-result
checks. Both deferred exits publish the same proof without another lookup,
parent completion or outcome inspection. The old call-result consumers adopt
reason 54; matching-result call-argument consumers retain reason 12. Generic
slots require exact current facts, specialized target resolution stays closed,
and native/nominal/owning or unrelated failures retain their prior paths.
Paired/graph fixtures and strict native accepted-value programs protect the
bounded contract without new reason, type, admission or runtime mechanism.

### Typed for-range upper bounds (#2301)

Reason 69 retains exact upper-root mismatch facts before EntryRead becomes
BodyPlan, including selected ordinary/plain and checked-callable results at
both deferred exits. Source/header links, completed lower type and the original
primary establish the contract without a completed loop row, recheck or resolver.
Expected i32/u32/u64 and unequal closed actual types share existing two-type
transport; known original lower evidence is copied into the owned packet. The
lower expression, its arguments and its later supported-width guard keep their
priority; unsupported lower admission remains a separate issue. The one width
graph adopts context without changing code/span; nested errors, namespaces,
ownership/control cases and unknown/native/nominal identities retain their
prior outcomes. Focused loop/diagnostic fixtures, packet units and signed/
unsigned native controls validate this slice without historical array replay.

## Unsupported checked for-range lower types

Reason 70 (`control.range_type_unsupported`) explains only the existing
post-lower-expression width restriction. The completed lower row supplies its
actual canonical builtin name; the range contract supplies the real allowed
set i32/u32/u64. No single expected scalar is invented. Original Source24 spans,
full lower argument checking, lower-before-upper order and accepted widths
remain unchanged. Earlier inference, resolution, overflow, native and nominal
failures keep their existing diagnostics. Both presentations consume one owned
packet; malformed actual-only facts fall back without stale evidence or counts.
Focused CLI/graphs, packet normalization/capacity cases and supported signed/
unsigned native ranges protect the contract independently of upper reason 69.


### Combined range diagnostic controls

The upper-bound and unsupported-lower-type diagnostics compose without changing
checking order, admission, or primary spans. Two previous generic exclusion
controls now exercise the other completed diagnostic: `lower-unsupported-before-upper`
retains code 24 at 212..216 with reason `control.range_type_unsupported` and actual
`i64`; `upper-width` retains code 24 at 231..235 with reason
`control.range_bound_type_mismatch`, expected `i32`, actual `u64`, and the lower
expression at 226..230. Both paired public expectations were adopted from the
independently built original diagnostic implementations on those unchanged inputs.
The upper fixture graph adopts context 70 with no binding or related evidence;
the existing width graph already retains context 69. All other authored oracles
remain unchanged. Earlier individual receipts describe their original producers
and exclusions; these two interactions are the explicit composed exceptions.

## Unknown checked numeric receiver operations

Reason 71 (`operator.unknown_operation`) retains the exact builtin numeric type
and original operation suffix at the existing catalog failure. Scalar-family
zero alone is not evidence because native integers share it. Original primary
spans and receiver-resolution ordering stay unchanged; counts and declaration
provenance remain unavailable. JSON and human output share owned operation/type
facts and a precise suffix note. Unresolved, nominal, native and Boolean paths
retain their prior failures. Numeric record fields use the same checked type
authority; only the existing `p/value.absent` pair adopts this reason. Packet
normalization rejects malformed namespace/type/spelling facts without searching
for another operation. The qualified-prefix layer is a separate dependent part.

## Unknown qualified numeric operations

The dependent reason-71 layer retains the original integer/floating catalog's
exact builtin type and suffix interval before keyword/colon fallback. The
source-reader out-parameter is diagnostic evidence, not a semantic opcode or
IR row. Existing callers still use the same catalogs once, and later recognized
checks/conversions retain precedence. Only the original unknown inline enum
qualifier rejection can reuse the retained proof, after original metadata and
nominal checks. Generic enum failures without that proof remain unchanged. The
old i32:missing pair and graph adopt this explanation at their exact original
Source24 primary. No fuzzy lookup, speculative replacement or new operation is
introduced. Shared packet contracts remain owned by the lower layer.

### Ordinary function sections

The original shared signature guard now retains which direct ordinary sections
are absent, selecting `function.missing_section` (72) at the same Source23 primary.
`FunctionSectionFacts` stores explicit `NoFacts`, `Missing` or `Duplicate`
alternatives. The missing payload names params, returns, both signature sections,
or the later body-only absence; the duplicate payload is the shared ordinary
`FunctionSection` identity. No numeric masks, parallel tags or conversion tables
remain in fields, helper parameters, results or private probes. Valid empty
`(params)` is never inferred from arity. Normalization requires a valid error namespace and disjoint closed
facts, clears unrelated evidence, and suggests only the proved missing sections.
Shared packet, source-reader, graph and paired public fixtures retain original
spans, metadata/order behavior and earlier parser/type/foreign boundaries. The
original accepted order fixture retains strict native execution and sanitizers.

The existing occupied-slot collector guard separately captures a repeated
`params` or `returns` tag and its actual previous source row. Only ordinary
signature failures expose `function.duplicate_section` (73), preserving the
second form's original Source23 primary. Its optional first-form note is
normalized from that retained row, never found by a renderer scan. Closed
section identities and same-file earlier nonempty bounds reject stale facts;
missing/foreign/truncated provenance omits the note without losing the useful
explanation. Duplicate-before-missing/type, direct metadata, body and foreign
boundaries retain the original checking order and behavior in matched views.

## Recursive by-value layout cause

Reason84 `layout.recursive_by_value` belongs only to the existing
`walk_record_layouts` visiting-child (`mark == 1`) rejection. It keeps Source23,
the original closing member type operand, defining file and wrapper unwinding.
Other field-type/layout errors remain generic; traversal and validation order
are unchanged. Fixed and optional-record wrappers retain inline dependencies;
accepted references and heap descriptors keep their existing layout authority.

`LayoutCheck` retains an explicit cause and optional selected repeated type
name location before complete layouts, ownership or signatures exist. Graph
signature errors forward a fresh context; standalone declaration preparation
uses its existing reason/declaration-location slots. The active stack's field
cursors have advanced, so it is not a retained source-edge cycle path. No new
cycle detector, path claim or renderer traversal is added.

The shared owned packet explains the cause without requiring a type name.
An available canonical definition supplies only the optional note “recursive
type declared here”; missing or synthetic provenance omits it. Normalization
requires the explicit nonwarning Source23 cause and a valid original source
primary, clears unrelated facts and checks the optional definition's own path
and source bounds. Both renderers use the packet after caller buffers are gone.

## Match subject and payload-leading forms

#2370 under #826 reserves reason85 `match.invalid_subject_type` only at the
existing noninteger/nonenum subject guard. It explains the built-in integer or
enum categories without inventing an expected enum name. Reason86
`match.payload_binding_required` belongs only to the nonzero-payload arm's
original missing-first check and failed expected-let tag check. Each preserves
Source24 and its exact original node: a whole empty case, or the rejected first
form. Guidance uses the already supported `(let name)` and `(let _)` syntax.

The reason-aware form-reader entry shares the existing tag comparison and
metadata reader. Ordinary callers pass zero; metadata failures after a matched
let head keep their own unchanged result. No tag check, metadata check or
resolver is repeated to reconstruct diagnostic authority. Later pattern-name,
unit/fallback, ownership, unknown-variant, duplicate and coverage checks are
unchanged. Earlier expression, no-arm and owning-value-match failures keep their
original precedence and causes.

Both statement and value completion paths project only an explicit Source24
match-form reason into a fresh context. Closed normalization discards unrelated
counts, names, declarations, type, configuration and argv facts before the
ordinary owned packet serves JSON and human output. No new facts envelope,
type printer, enum lookup, variant provenance or acceptance rule is added.

## Selected enum variant membership

Reason87 `enum.unknown_variant` belongs only to the existing rejected
`find_member` results in `plan_enum_make`, `plan_match_cases` and the selected
function generic enum-constant argument reader. Source34 constructor/match and
Source23 generic-argument errors, the
requested scalar token and every earlier/later guard retain their original
order. The separate underscore fallback probe remains successful wildcard
selection when no underscore variant exists.

The already selected canonical enum row can supply its original defining name
through `EntryRead.declaration_location`, normalized once using that row's
defining file/base. Its name indexes the flattened arena; its declaration key
is file-local. No nonexistent variant row, ordinary-struct gate, resolver or
completed-plan provenance is used. Missing optional provenance keeps the cause.

Fresh explicit Source34 projections serve constructor, statement and value
paths; the function specialization key projects only its retained Source23
membership miss. Closed normalization retains only the reason and a bounded optional
definition in its own snapshot; unrelated names/counts/types/config/argv facts
are cleared. Both renderers use the owned primary excerpt and constant
explanation/help. No selector-name role, parsing or suggestions are added.
## Shared nominal constructor result mismatch

Reason83 now uses the single canonical spelling
`constructor.result_type_mismatch`. Both existing struct and enum result
compatibility guards retain the same canonical declaration pair. The capture
selector admits only original named nongeneric Wove structs and both enum
storage kinds, including cross-category pairs; unrelated ordinary struct
reference admission is unchanged. Native, scalar, specialized, synthetic,
missing and equal identities keep the original generic rejection.

Each original Source24 whole-constructor primary and every validation step
remain in place. Enum result incompatibility still precedes variant shape,
membership and payload arity/type. The two exact original definition snapshots
and owned names remain mandatory; no partial name, alias lookup, type printer,
new fact envelope or legacy reason alias is introduced. Existing normalization
and both serializers share the same reason83 authority and declaration notes.

## Explicit generic-function argument counts (#2453)

Reason 88, `generic.application_arity_mismatch`, explains only the existing
Source23 missing/extra explicit function-specialization exits. Complete parsed
formal and supplied sibling totals are captured only after that failure;
invalid chains retain the generic fallback. A shortage keeps the application
primary and an excess keeps its first unexpected operand. Selected template,
metadata, required layouts and preceding kind/type/constant failures retain
priority; record applications and runtime calls keep their existing contracts.

The existing count transport and shared arity writer feed one owned packet for
JSON and human output. Optional evidence names the actually selected defining
template, including imports; unavailable evidence is omitted. No type printer,
source-spelling inference or additional resolution is involved. Focused public
fixtures retain counts, spans and precedence, a native specialization succeeds,
and packet controls protect normalization, owned bytes and output capacities.

## Required generic type arguments (#2468)

Reason 89, `generic.type_argument_required`, explains only an existing Source23
rejection for a selected type formal at an explicit function application. It
states the required supported concrete type, without inventing an actual type,
value kind or undefined-name cause. Record applications retain their existing
contract. Earlier template, composite/extent, preceding-argument and native
capability diagnostics keep their code, primary and precedence.

The selected formal and template locations travel through the specialization
context and existing owned source snapshots. JSON and human rendering consume
the same expected-only message and optional evidence. Namespace guards discard
unrelated actual/type/count facts; absent or malformed optional evidence is
omitted. Literal, unknown-name and resolved-ineligible operands share this
truthful requirement, while builtin, nominal, native and composite admission
remain unchanged. No additional lookup, type printer or success-path scan is
introduced.

## Required generic i32 constants (#2473)

Reason 90, `generic.constant_argument_required`, retains only an existing
required-i32 type-tag rejection at an explicit function's selected constant
formal. It states the required i32 constant without inferring an actual checked
type/value or requiring a particular spelling. Named bounds and forwarded
checked constants retain their existing acceptance.

The literal reader carries a separate narrow cause through specialization
context; malformed metadata/forms, unknown tags and precise literal/range
failures keep their prior diagnostics. Record applications remain excluded.
Original Source23 primaries and earlier template, composite and argument
priority stay unchanged. One owned packet serves JSON/human output and optional
selected formal/template evidence; unrelated type/count facts are cleared.
No extra lookup, type printer or success-path scan is introduced.

## Outer cfg predicate counts (#2535)

Reason94 `cfg.predicate_count_mismatch` belongs only to the existing
`select_directive` missing-predicate and extra-predicate guards. Both retain
Source21 and the whole original cfg directive primary. No predicate is
reevaluated or counted to explain a failure: the guard proves the requirement
of exactly one predicate, without establishing a total supplied count.

The existing source-failure transport and shared owned packet retain this
explicit cause through module and imported-source checks. Closed normalization
requires the original nonwarning source namespace and valid primary interval,
clears unrelated evidence and shares constant requirement/help in JSON and
human output. Unary reason93, selection-placement checks, test markers,
unknown directives and provider-specific errors retain their own authority.

Focused public cases preserve imported UTF-8/CRLF spans, count-before-predicate
and exclusion precedence, exact output framing and existing artifacts. Packet
controls retain owned snapshots, capacity boundaries and malformed-context
fallbacks; existing semantic controls retain valid all/any and test selection.

## Unsupported cfg predicates (#2539)

Reason95 `cfg.unknown_predicate` belongs only to the two existing
`cfg_selection` rejections for an unsupported bare predicate or unsupported
list operator. Source21 and the whole original predicate primary are retained,
including a nested predicate returned through Boolean evaluation. Unsupported
operators still fail before their operands are inspected; inactive alternatives
still undergo validation. Valid selection and unknown pragma opacity are unchanged.

The producer supplies an explicit cause through existing source-failure transport.
Shared closed cfg normalization retains only that cause and valid original source
bounds, clearing unrelated names, counts, types and optional evidence. The owned
packet provides the same supported-form help in JSON and human output, without
source parsing, guessed names or fabricated counts. Target operands, flag names,
depth limits, test markers and malformed directive guards retain their own causes.

Public fixtures preserve imported UTF-8/CRLF locations, precedence, framing and
previous outputs. Neighboring generic guards and an opaque unknown pragma remain
controls; packet tests protect owned bytes, namespace and capacity boundaries.

## Invalid cfg operand requirements (#2544)

Reasons96 `cfg.invalid_flag_name`,97 `cfg.invalid_target_operand` and98
`cfg.invalid_deployment_limit` belong only to the existing flag value/kind/name,
negative target-name reader and negative deployment-limit reader guards.
Source21, the original operand primary and checking order are unchanged.
Flags require unquoted definition names; OS/architecture operands require
quoted nonempty portable ASCII identifiers; deployment limits require unquoted
decimal atoms from0 through2147483647. Well-formed unknown target names remain
valid false selections, and unavailable target facts retain Source100.

The existing source-failure transport carries only an explicit producer cause.
Shared closed cfg normalization clears unrelated facts and one owned packet
serves both renderers. Constant requirement/help does not infer a type, name,
actual value or count. Public fixtures retain original operand spans, imported
UTF-8/CRLF locations, inactive-alternative validation and existing artifacts.
Packet controls retain namespace/bounds/capacity ownership; supplied selection
contexts protect valid unknown names, both decimal bounds and Source100.
Earlier unary/outer counts, unknown predicates and pragma opacity stay separate.

## Pragma directive forms and test markers (#2548)

Reason99 `pragma.directive_form_required` belongs only to select_directive's
existing non-form-node rejection. Reason100 `test.invalid_marker` belongs only
to the recognized test marker's existing joint failure: ordinary operands or
a form where selection is unavailable. Both retain Source21, original node
spans and checking order. The explanation states the joint requirement without
claiming which condition failed. Module roots, selected declarations and group
groups retain their existing placement and mode behavior; metadata operands
and unknown pragma payloads retain their original interpretation.

Shared source-failure transport and closed selection normalization retain only
an explicit cause in its original Source21 namespace. Source error100 for
unavailable target facts remains independent of owned reason100. One owned
packet serves JSON and human output, clearing unrelated facts without source
interpretation, inferred counts or guessed placement evidence.

Paired public fixtures cover declaration/module failures and imported UTF-8/CRLF
locations. Producer/packet tests separately cover selectable=false and all
existing selection modes. Public nonselectable body/type/import/native metadata
adapters can still discard Selection.failure; preserving those owned causes is
tracked next in #2549. Current public-path coverage does not claim that missing
transport, and the temporary generic controls are not a permanent constraint.


## Metadata selection transport (#2549)

Body statements and expressions, signature wrappers and nested type shapes,
selective imports and aliases, specialization metadata, native c-name/c-type/
field readers, and snapshot schemas retain their captured selection causes.
Completion adapters carry those causes through parameter, bridge and graph
results, including deferred disk edges and selectors. They preserve the original
public code, primary span, defining file and rejection order. Specialization
metadata rejection precedes completed-arity evidence and has no invented
selected-template declaration.

Only an explicit selection reason under Source21 becomes a fresh diagnostic
context. No reason IDs, accepted forms, native compatibility checks, resolver
searches or renderer inference are added. Missing providers and unrelated
source errors retain their existing contract. The earlier #2548 transport-gap
controls now exercise the explained public path.

Paired public JSON/human fixtures cover each confirmed transport, signature
wrappers, cached aliases, missing-provider precedence and an imported UTF-8/CRLF
native declaration. Existing packet guards retain namespace, bounds, capacity
and owned-evidence checks. Native assets are reused without source inspection.


## Named-declaration first-name admission (#2557)

Reason101 `declaration.name_required` belongs only to the existing absent
first ordinary name-slot rejection. Reason102 `declaration.invalid_name`
belongs only to the existing first-slot `is_wove_name` rejection. Both are
limited to the shared named-declaration modes1–4 and7: modules, Wove/native
functions and declarations, and generic parameters. Local/indexed-pattern
names and parameter/field heads retain their separate diagnostics. No causes
are assigned from a numeric error code or a guessed later spelling.

Original Source19/22/23/26 codes, whole-form or token primaries and checking
order remain unchanged. The shared reader still skips attached metadata,
keeps names in the first ordinary slots, and applies the same ASCII identifier
grammar. A malformed name still rejects before selection, including excluded
declarations. Existing missing-section, duplicate-declaration and unresolved
name explanations retain their own guards.

The existing FormCheck.failure packet survives module admission completion
and both formatter metadata-report adapters. Closed normalization admits only
the captured cause's original source code pair, known file and primary bounds,
with no warning or argv context; it clears stale declaration, count, type and
related facts. Messages state the required slot and identifier form without
inventing a replacement spelling. No carrier schema or renderer source search
is added; reserved IDs103–104 are unused.

Paired public fixtures cover missing/invalid slots, metadata-only and
form-valued slots, Wove/native/generic contexts, imported UTF-8/CRLF defining
files, selection precedence and unchanged local/head controls. Dedicated build
and format cases preserve the prior output and authored input bytes. Owned
packet checks cover source availability, code/category boundaries, stale facts,
primary bounds and exact/short publication capacity.


Required canonical formatting of the touched formatter exposed two trusted-seed
compatibility gaps. The seed now admits the two inferred optional binding heads
and selects their types through the same binding lookup as explicit receivers;
existing presence, unwrap and move lowerers remain unchanged. The formatted
outer-array allocation head wraps an already parsed constructor receiver with
the existing type-prefix wrapper before the same allocation dispatch. Separate
native bootstrap fixtures exercise inferred/canonical optional operations and
formatted/compact empty/populated nested allocations; no type or representation
model is added.


## Parameter and field child-head identifiers (#2561)

Reason103 `parameter.invalid_name` belongs to the existing parameter
`is_value_name` guard and the ordinary native formal identifier guard.
Reason104 `field.invalid_name` belongs to the existing ordinary field-head
and native record field-name guards. Parameters exclude Boolean literal
keywords; fields retain the existing ASCII grammar, including `true` and
`false`. Field help applies to both declarations and initializers without
claiming that every field operand is a type. Fixed native operand forms,
lexical heads, indexed patterns and declaration-tag name slots are separate.

Original Source23/24 codes, token primaries and checking order are unchanged.
Earlier missing/extra operands and native type failures keep precedence;
unknown types, duplicate names and unresolved fields keep their own outcomes.
Existing reason fields carry the causes through signature, record, expression
and native graph completion. Closed normalization accepts only explicit
parameter Source23 and field Source23/24 pairs with nonwarning source
locations, known files and usable original bounds. It clears unrelated
binding, count, type and related evidence. No source recovery, native proof,
new syntax or carrier schema is added.

Public fixtures compare exact JSON/human explanations with retained baseline
primaries and neighboring generic, lexical and accepted metadata controls.
Owned packet checks cover both roles, native/ordinary field code pairs,
namespace and code mismatch, stale facts, unavailable source, primary bounds
and exact/short publication capacity.

The emitter's type-preparation completion retains the captured child-name
context before literal fallback. Canonical formatting retains only these
closed child-name causes from the same semantic plan, with its canonical file
path and source bounds; unrelated unavailable-plan diagnostics stay unchanged.
Imported UTF-8/CRLF provider controls exercise file-relative normalization;
a build rejection preserves the existing executable and retained artifacts.
Paired formatter controls preserve every input and compare all explanation
fields plus the complete human frame independently of the temporary path.


## Lexical binding-introduction identifiers (#2563)

Reason105 `binding.invalid_name` belongs to the existing invalid local
let/let-mut name guards. Reason106 `iteration.invalid_binding_name` belongs
to the existing canonical for item's or array index/item name guards. Early
source admission rejects malformed ASCII spellings; later semantic guards
reject Boolean names only after their established shape checks. Each cause
retains Source34 and its exact original token span. Missing names, initializer
and loop shapes, range pair restrictions, duplicate lexical names, assignment
targets, unresolved references and match-payload binders keep their contracts.

The first active case operand is ambiguous before enum/type checking. Its
early malformed-name failures, and names through disabled case forms, remain
unclassified. Later ordinary case statements and already proved semantic local
declarations use their own introduction cause. No name or type search is added
to renderers, and the admission helper uses only existing name modes and
ordinary source-node slots. Shadowing and valid metadata remain unchanged.

Existing source-failure and entry/context carriers retain each explicit cause
through graph, body-target, loop and formatter completion. Closed Source34
normalization requires a nonwarning source location, known file and usable
bounds, clearing unrelated binding, count, type and related evidence. Help
identifies the actual let/let-mut or canonical for name slots and existing
ASCII/Boolean rules without inventing a replacement spelling.

Paired public fixtures preserve original primaries, lexical versus semantic
shape precedence, accepted shadowing/metadata and case-pattern exclusions.
Owned packet fixtures protect both roles, source availability, namespace/code
mismatches, stale facts, bounds and exact/short publication capacity.


## Named parameter-entry forms (#2569)

Reason107 `parameter.invalid_form` belongs only to existing named-entry
admission: missing head/type in the ordinary parameter reader, its later
extra-sibling rejection for an already checked nonpairable ordinary type,
and the equivalent ordinary native missing-type guard. Each retains Source23
and the original whole entry or bare-entry span. IDs108–109 remain unused.

Name/type/result/body precedence is unchanged. Unknown first types and invalid
parameter names keep their earlier diagnostics; supported descriptor pairing,
fixed/native marker forms, and native extra-entry descriptor/type failures stay
separate. Callable signatures retain unnamed parameter types, and discovered
tests retain their earlier empty-params requirement. Empty params, metadata
leniency and section reordering remain accepted. Returns still require their
actual type operand and permit from only in the reader modes that support it;
returns/body/type/value failures acquire no parameter-form cause.

Existing reason fields carry the explicit cause through signature and native
graph completion. The native unavailable-plan adapter retains only this closed
cause before formatter/inspection reporting. Fresh Source23 normalization
requires the original nonwarning source category, known file and usable span,
clearing unrelated counts, type, name, section and related evidence. Neither
presentation reparses syntax or fabricates cardinality facts. Help shows the
named entry and empty-list forms proved by the guards.

Exact public and graph fixtures preserve original primaries and neighboring
precedence/acceptance contracts. Owned packet checks cover source availability,
namespace/code boundaries, unused IDs, stale evidence, bounds and exact/short
publication capacity.


### #2573 — missing named returns result type

- Reserved108 `returns_missing_type` / `returns.missing_type` belongs only to
  the existing missing-result operand guards. Reserved109 remains unused.
- `scalar/signatures::read_signature_head` captures it only when its existing
  named-function `allow_from` mode is true, after returns form/metadata checks.
  `source/c_headers::read_c_function` captures the equivalent native missing
  result operand after its import-form/metadata checks. Both retain Source23
  and the complete original returns-section interval; no rejecting guard changes.
- Existing EntryRead/SignatureHead/ScalarSignature/CMemberRead reasons carry the
  cause through closed source admission and explicit native failed-plan/format
  completion. Owned normalization clears unrelated facts and rejects wrong
  namespaces/codes, warnings, unknown files and invalid available-source bounds.
  Rendering does no source parsing, name resolution or reason inference.
- `(returns Type)` and supported `(returns Type (from parameter_name))` keep
  metadata leniency. Explicit void is the empty result; an empty void body is
  accepted. Unknown result-type precedence, extra operands, malformed from
  clauses, origin names/type/loan checks, callable/test restrictions, missing or
  duplicate sections, empty nonvoid bodies and owned missing-return91 remain
  separate. The help does not propose changing those contracts.
- Paired parent JSON/human baselines reuse the genuine normal final69abdca,
  whose complete tree equals actual da7ea70; no attribution-only parent build.
  Dedicated check/build/format, imported UTF-8/CRLF, source graph and owned packet
  namespace/stale-facts/bounds/publication controls retain exact primaries.


### #2579 — result-origin form and owning-parameter admission

- 109 `return_origin_invalid_form` / `returns.invalid_origin` captures only the
  existing `source/functions::read_return_origin` missing/wrong head, name
  cardinality/final-operand, and `is_wove_name` guards. Original Source23 whole
  returns/clause/name intervals remain unchanged. Metadata keeps its existing
  branch and cause. The local ReturnOrigin reason field retains this evidence;
  only ordinary named and native result paths forward it. Descriptor-formal
  pairing callers keep their generic outcomes and never acquire a result cause.
- 110 `return_origin_unresolved_parameter` / `returns.unresolved_origin` is set
  only at the two existing negative find_parameter guards in scalar/plan and
  scalar/graph result registration. The complete owning Wove formal interval
  proves absence before later known-name type/mode/lifetime/loan checks.
- Existing EntryRead/CMemberRead/DiagnosticContext reasons carry closed Source23
  projections. Owned normalization clears unrelated facts and rejects wrong
  namespaces/codes, warnings, unknown files and invalid available-source bounds.
  Static help owns no fabricated declaration, count or type evidence and does no
  renderer-side parsing or lookup. Public JSON schema stays unchanged.
- A final ordinary `(from parameter_name)` clause follows the result type and
  permits supported metadata around its one bare name. Boolean words retain
  the existing name grammar and may later fail real parameter lookup. Callable
  and discovered-test mode restrictions, separate native snapshot/offset
  grammars, unknown result/type/parameter precedence, missing result108,
  missing-return91, metadata errors and every ownership/loan proof stay intact.
- 43 paired parent baselines reuse genuine0b4165e, whose full tree equals actual
  master8deec64. Native fixtures are reused through their existing setup; no
  attribution-only parent pipeline or foreign-source inspection is required.
  All-alias exact/focused/regex consumers and selected/unselected native pairing
  controls prevent blanket Source23 decoration or weakening of prior contracts.

## Unknown bool and array operations

Reason 71 (`operator.unknown_operation`) now also retains the already checked bool
identity at the same unsupported receiver and canonical bool catalog failures.
The internal builtin name replaces the old numeric-only name; numeric behavior
and public reason remain unchanged. The source lookup result is diagnostic-only.

Reason 111 (`array.unknown_operation`) captures only an original array catalog
failure: canonical `[]:` heads, normalized complete array type heads, or the
array family selected by the completed receiver lookup. The authored operation
suffix is mandatory; no complete scalar/element type, expected type, call count
or declaration is invented. Existing type/metadata gates and whole-form,
whole-head or chain-suffix primaries stay where they were. Known operations keep
their arity/type/move/loan failures. Unresolved receivers, ordinary names/fields,
native/nominal namespaces and malformed source keep their prior outcomes.

Both presentations own the validated original suffix bytes. Closed packet
normalization requires nonwarning Source24, an original same-file contained
suffix and available spelling, then clears unrelated evidence. Array packets
reject scalar/type/argument identities instead of treating a family number as a
builtin type. No renderer performs a lookup or invents a suggested operation.
Reason 112 remains unassigned.

The formatter now projects these captured Source24 operation facts through its
failed-plan reporting path with the original same-file suffix snapshot. It still
blocks every source publication. Inspector semantic diagnostics retain their
existing primary-only structured contract.

## Extra returns operands in one-result signatures

Reason 112 (`returns.unexpected_operand`) belongs only to the existing
`allow_from=false` rejection after the first result operand and returns metadata
have been read. Reached callable and discovered-test contexts retain their
complete authored returns primary and Source23. The earlier source guards for missing or extra results in generic operation
requirements also retain these same checked returns-form causes (#3800). Help states the
one-result `(returns Type)` shape in this context; named borrowed-return modes
keep their permitted from clauses and completed reasons 108–110 unchanged.

Only the captured reason crosses local callable syntax/shape/read records and
test discovery results. Deferred callable failures keep that cause in their closed
nonemitting failure row, keyed by the original written signature; canonical
callable identities and successful layouts remain unchanged. No renderer looks
up a signature, reparses a clause, infers a count/type or borrows provenance from
an interned layout's arbitrary provider. Closed returns-form normalization clears
unrelated evidence and preserves its existing namespace/location/bounds rules.

## Direct cfg-excluded executable entries (#2605)

Reason 113 `entry.cfg_excluded` belongs only to the existing public Source22
missing executable entry guard. Successful cfg evaluation retains a separate
positive exclusion witness, and module selection captures the first directly
visited fn main name in source order. The selected declaration list, signature
checking, whole-module primary and rejection order remain unchanged. No disabled
group/module contents are traversed and test-only exclusion supplies no cause.

An optional captured same-file name inside the module labels one excluded main;
wording does not claim uniqueness or promise that changing one flag will make
the program valid. Library acceptance, selected-entry checks and malformed cfg
causes retain their existing contracts. Closed normalization clears unrelated
context and namespace/location/bounds mismatches; renderers perform no search,
source reparse, target inference or flag-value recommendation.

## Verified imported-source read failures (#2626)

Reason 114 `source.import_read_failed` belongs only to the existing failed
verified-read guard that already reserved its canonical-path prefix. The failed
path is copied once into that owned prefix and retained by POD ranges through
DiskRead and the existing error edge. Check-only advances its initialized byte
prefix before deferring the same error; ordinary growth preserves it. Existing
matched reporting and duplicate suppression retain their order and identity.

The shared owned message includes the actual attempted UTF-8 canonical path.
Source27 and its entire authored importer primary remain unchanged. Root read,
resolve/stat failures, earlier errors and unrelated process/publication failures
keep their original contracts. No errno or missing/permission cause is inferred;
the producer knows only a failed verified-read attempt. No additional graph
lookup, source reparse, filesystem operation, success-path path copy/allocation
or growth-forwarding framework is introduced.


### #2639 — unknown Wove bridge directive parameter names

Reason 115 `bridge.unknown_parameter` belongs only to the existing exhausted
bare-name lookup for `c-ext-cstr`, `c-ext-array` data formals and
`c-ext-nullable`. The recognized directive head and actual Wove function name
are retained as POD source bounds; the primary remains the original Source23
operand. A resolved but incompatible formal, quoted/malformed operand, array
count/native-constant path and earlier parameter/type/pragma failures retain
their original checks, spans and precedence.

The selected physical owner from the existing C-scope error path rebases this
one witness. Existing graph/source-failure transport keeps it through recovery.
The shared packet owns the bounded directive/operand text and function note;
renderers do not reparse metadata, rescan signatures, resolve another function,
or consult foreign headers or prototypes. Missing snapshots use static wording
and absent optional evidence is omitted without inventing parameter names.


### #2644 — incompatible copying-cstr formal shape

Reason 116 `bridge.cstr_parameter_shape` belongs only to the existing false
`accepts_c_formal` result for a matched `c-ext-cstr` parameter. The predicate
requires an ordinary shared or mutable view of built-in u8 with no fixed extent.
The successful lookup's already-read declaration bounds and matched-shape proof
join the existing POD directive witness; the original Source23 type interval,
physical owner, error order and acceptance are preserved without another search.

The shared packet owns the parameter name, recognized directive and exact written
type text, with a static expected Wove shape. Native aliases are never classified
from their displayed spelling. Unknown-formal reason115, earlier native-parameter
admission and unknown types, malformed/count paths, raw copying, and original-
backing view/alias contracts retain their distinct existing behavior. Renderers
copy bounded snapshots only; no native type/header/prototype validation, source
reparse or signature rescan is introduced.


### #2650 — incompatible c-ext-array DATA formal shape

Reason 117 `bridge.array_parameter_shape` belongs only to the existing false
`accepts_c_formal` result retained by the recognized `c-ext-array` DATA dispatcher.
Its array predicate requires an ordinary shared or mutable view without a fixed
extent and excludes owned byte rows. Existing native element admission, scalar
alias identity and complete-record handling remain separate authorities; no
native compatibility is reconstructed from a displayed alias name.

The successful lookup's already-read declaration bounds and original type span
reuse the existing POD directive witness, selected physical owner and source
failure route. The owned packet states the static array-view requirement and
copies only bounded written type, parameter and directive snapshots. Source23,
its primary and all acceptance and first-failure order remain unchanged.

Unknown-formal115, copying-cstr116, earlier malformed/name/type/count failures,
later count-formal/native-constant checks, nullable composition, typed caller
element identity and other bridge modes keep their existing contracts. No new
formal search, native lookup, renderer parse or broad bridge-mode framework is
introduced.


### #2658 — incompatible existing c-ext-array COUNT formal

Reason 118 `bridge.array_count_parameter_type` belongs only to the existing
matched COUNT predicate in `read_c_array_extent`: the formal's admitted integer
classification and either value access, or mutable reference access with mutable
DATA. It does not claim that every integer spelling/width or native alias is an
admitted count. Builtin 256-bit integers remain distinct from the existing
through-128-bit flag; native/deferred classification remains the original
authority, without reconstructing typedef semantics from native spelling.

The same successful COUNT lookup already read its declaration and type bounds.
Its original Source23 type primary and already-computed DATA access class join
the existing POD witness and selected-owner/source-failure route. A focused
ArrayCountFacts field distinguishes unavailable, shared and mutable DATA; no
unrelated arity or integer-literal field is reused. Owned messages and expected
type text select the actual value-only or value-or-mutable-reference contract
from that fact. Actual type and optional COUNT/directive evidence are copied
from bounded snapshots without another lookup or renderer parse.

DATA117, unknown-formal115, earlier arity/type/name/nullable errors, literals,
missing-formal native-constant requests, selected constants, imports/visibility
and later native scalar/lowering failures retain their existing behavior. No
acceptance predicate, count conversion, foreign proof or broad bridge-mode
framework is added.


### #2664 — positively resolved native null values and fixed arguments

Reason 119 `value.native_null_context` belongs only to the existing
`plan_local` rejection after the selected declaration has proved
`c_null_value_binding`, with lexical shadows and earlier failures unchanged.
It is a standalone leaf for ordinary values, stores, returns, nested uses and
variadic positions; spelling or numeric Source24/34 never proves this cause.

Reason 120 `call.native_null_argument` enriches only that same exact failed
argument root against an already published fixed-native direct-call parent,
its selected callable and its checked visible ScalarParameter interval. The
existing parameter registration omits hidden const C operands, so an error-only
ordinal zip cannot accidentally select a hidden operand or native c-name alias.
The original Source24 primary and arity/result/type/ownership precedence remain
unchanged. No call-frame redesign, new binding/signature search or graph rescan
is added.

Existing EntryRead.reason and owned call/formal roles carry the closed proof,
ordinal, optional written callee/formal names and bounded raw declaration type.
Canonical scalar-name keys remain unavailable under this dedicated reason; no
native/ref type is assigned a guessed scalar ID. Dedicated normalization clears
wrong namespaces, invalid required facts and unrelated data; unavailable optional
snapshots never invent text. Both presentations own their bytes. Help requires
the selected Wove declaration without claiming native API nullability or
recommending adding nullable. Pre-resolution view/ref borrow-shape errors and
unbound literal-null Source34 remain outside this slice and open in #2664.

## Exhausted storage-role value lookup (#2666)

- Reserved reason 121 `storage_value_unresolved` / `name.unresolved_storage_value`
  for the existing non-warning Source34 miss after `plan_local` has exhausted its
  local, parameter and selected module values in `storage_value_lookup` mode.
  The actual namespace remains `value`; the role is not limited to native calls.
- Retain only the existing authored primary and explicit reason through fresh
  context transport. Own its bounded spelling before renderer use. Malformed
  code/location/file/bounds or warning packets fall back to their generic form;
  unavailable snapshots retain the cause without inventing a name. Clear stale
  declaration, argument, type, count and other evidence. No lookup is repeated.
- Wove view borrows, and named embeds share this cause
  with native owner/storage lookups. Selected wrong kinds, earlier borrow-shape
  and ownership failures, selected native null aliases and nullable call slots,
  ordinary/field receiver resolution and callable fallback keep their existing
  precedence, codes and spans. Help qualifies type, storage and ownership needs;
  an unbound `null` spelling establishes no native-null acceptance claim.
- Dedicated paired CLI controls cover exact JSON/human output, original imported
  provenance with quoted UTF-8/CRLF, lexical/parameter shadows and separate call,
  type and ownership contracts. Owned packet controls protect snapshot release,
  strict namespace/bounds normalization and exact/short writer capacities. The
  wider pre-resolution/nullability family in #2664 remains open.

## Exhausted ordinary parameter type lookup (#2671)

- Reason 122 `unresolved_type` / `name.unresolved_type` belongs only to a
  completed namespace-one lookup miss at an ordinary Wove bare function
  parameter type. The producer requires a valid unsubstituted identifier and a
  complete nonempty published BindingView. It never interprets a zero layout,
  native representation failure or generic template as an absent type.
- Existing ParameterTypeRead retains the exact original name span and Source23
  through parameter_type_diagnostic and the closed admission projection. Legacy
  identity-only, result, native and storage readers keep their separate outcomes.
  No renderer lookup, new provenance record or guessed declaration is added.
- Strict nonwarning Source23/source-primary normalization clears unrelated facts.
  Both owned presentations use the original bounded spelling and the `type`
  reference namespace. Unavailable source retains the cause without inventing
  text. Help asks for the intended declaration or explicit module selection,
  without implying that valid forward declarations require textual ordering.
- Exact paired CLI controls preserve forward/import-renamed/generic successes,
  missing-export Source29, earlier metadata/name/shape failures, nonconcrete
  generic templates, unknown return/field/body/nested types and genuine Clang72.
  Graph controls retain reason122 and original imported UTF-8/CRLF primaries
  without inventing binding or declaration evidence. Producer/packet controls
  distinguish empty/incomplete views, selected zero layouts, invalid/substituted
  names, code namespaces, unavailable snapshots and exact/short writer capacity.
  The broader #2664 family and unrelated type-reader roles remain outside this
  bounded diagnostic.

The first focused qualification caught an extra-type ordering exclusion: a
completed type miss does not decorate a parameter that still has another ordinary
type operand. Its original earlier type rejection, code and exact primary stay
generic; only complete single-operand forms consume the new witness. Four existing
ordinary parameter leaves in child-name, parameter-form, duplicate-parameter and
return-origin suites gain this explanation; their earlier/later structural,
metadata, ownership and result-origin precedence remains unchanged.


## Fixed argument borrow forms (#2664)

- Reason 123 `argument_borrow_form` / `call.argument_borrow_form` marks only
  the existing plan_view borrow opening or exactly-one-storage-operand rejection.
  Other read_borrow_source callers, metadata failures and later storage/type
  checks keep their separate causes and original primaries. No operand lookup
  completes merely because this pre-resolution shape guard rejected it.
- A dedicated fieldless BorrowPermission (None/Shared/Exclusive) adds one
  four-byte nonowning field to EntryRead and DiagnosticContext. The actual
  rejecting shared/exclusive guard captures this fact; fresh constructors use
  None, and the two real EntryRead copy adapters preserve it. Scalar keys,
  counts, byte offsets and numeric diagnostic codes never encode permission.
- An error-only bounded zip enriches only the exact argument root of an already
  published ordinary/native fixed direct-call row and its canonical visible
  ScalarParameter interval. It retains the actual ordinal, optional written
  call/formal names and raw Wove annotation. Nested, indirect, variadic,
  missing/extra-arity and earlier-argument failures supply no borrowed evidence.
- Fresh nonwarning Source24 normalization requires the selected ordinal and a
  known typed permission. It clears stale counts, types and unrelated facts;
  forged reason123 with None stays generic. Optional original snapshots are
  copied into the owned packet, without a renderer lookup or invented type.
- Shared advice uses (& value); exclusive advice uses (&mut value). These are
  existing value forms, independent of the (mut T) type form. The explanation
  makes no NULL provenance, native compatibility or nullability claim. Completed
  reasons119/120/121 remain separate; broader #2664 stays open for its remaining
  non-borrow-form boundaries.


## Declared literal-only argument (#2664)

- Reason124 ArgumentNullLiteral / call.argument_null_literal marks only the
  existing selected fixed-native is_c_null_mode && !literal rejection in
  plan_call. It stays at the immediate pre-publication point: a nonliteral
  can reject before extra arity and before an earlier deferred scalar error.
  Unknown-target and result-compatibility precedence, exact Source24 root spans
  and nested/variadic exclusions remain unchanged.
- Existing EntryRead.reason transports the cause. The already selected formal's
  own parent can retain a physical SourceLocation in declaration_location;
  DiagnosticContext.related carries only that optional parameter declaration.
  It is not a recovered directive span. No new fields, record, lookup, scan,
  early call-row publication or reuse of scalar/count/permission payloads occurs.
- Both owned presentations state the declared Wove literal requirement and show
  null. They infer no native null identity or native API nullability and offer
  no c-ext-nullable advice. Fresh nonwarning Source24/source-primary bounds
  normalization clears stale facts and retains only bounded optional declaration
  evidence. Other reasons and wrong namespaces remain separate.


## Active Wove import cycles (#2716)

- Reason125 ImportCycle / import.cycle marks only the existing canonical Wove
  state==1 guard after target resolution. Source28, the original closing-use
  primary, traversal/recovery and error precedence stay unchanged. C prerequisite
  cycles remain a distinct generic Source28 producer.
- GraphResult.dependency_entry is one nonowning SourceLocation (12 bytes). Three
  fresh constructors explicitly use no_source_location; the one explicit copy
  preserves it. SourceFailure retains only the closed cause, without a wider
  representation migration or an unrelated payload overload.
- The rejecting guard snapshots the known active parent's next_use-1 before
  recovery mutates frames. Checked table/source bounds and canonical parent
  identity admit only an optional entry import; self cycles omit this note.
  The label identifies entry into the current module, not a complete cycle path.
- Fresh Source28 normalization clears stale names, types, counts and permissions.
  Owned JSON/human output uses captured snapshots without graph traversal, name
  search or native compatibility checks. Dedicated exact fixtures own explanation
  presentation; ordinary graph/API controls retain their original primary, code,
  framing, behavior and unrelated causes.


## Fixed native builtin arguments (#2720)

- Reuse reason12 ScalarArgumentTypeMismatch / call.argument_type_mismatch only
  for the existing exact EntryRead.mismatch builtin proof at an already resolved
  fixed native direct-call row. No cause, payload, record or resolver is added.
- The error-only helper admits a non-entry, nonvariadic native signature only
  after validating its canonical visible formal interval and complete bounded
  sibling order, exact failed argument root, distinct known builtin names and
  the selected formal's builtin type. Hidden native-only const operands do not
  consume visible ordinals. The ordinary argument loop is structurally unchanged.
- Existing result/target resolution, arity, guards and row publication remain in
  their original order. Native aliases and context markers, nominal types,
  nested/operator/result failures, variadic and indirect calls retain
  their existing causes or generic diagnostics. Reasons119–125 stay independent.
- Written native aliases and optional selected formal annotations use existing
  physical source evidence. Renderers perform no native lookup, compatibility
  proof or reconstruction. Exact public snapshots include imported bundled and
  project origins, hidden formals, builtin families and quoted UTF-8/CRLF notes.
- The expectation inventory covers 1,090 header profile rows / 438 distinct
  authored input captures, 1,053 reasonless Source24 CLI rows (401 call-enclosed
  or uncertain staged/wrapper candidates executed), and 410 literal generic24
  human rows (41 direct-root candidates plus seven encoded-input controls).
  Only 114 header rows in eight manifests and two dedicated JSON/one human
  snapshots change. API rows retain count/framing, code, useful type facts and
  unique staged main.wove primary anchors; the shared header runner is unchanged.
  The 56 Linux rows are supported by authored Wove contracts and retained exact
  primary spans; they are not claimed as Linux execution. All 142 affected
  Darwin origin/profile/standard checks pass through the stock header runner.
  Both Linux strict-ISO termios type-sid Clang72 alternatives remain unchanged.
- Genuine normal seed → stage 1 → stage 2 → final build and paired status/code/
  primary controls pass. Dedicated public rows run on the actual seed-built and
  final compiler; existing argument packet, borrow-form/native-null precedence,
  callable, malformed-proof, exact-span and build-publication controls remain.


## Linux strfrom floating argument expectation repair (#2720)

- Actual master 500f24ad6 failed each Headers shard at its first bundled c11
  strfrom-f32 row. The original fixture intentionally passes f64 to strfromf's
  declared f32 formal; reason12 now correctly explains that existing Source24
  rejection. The adjacent strfrom-f64 fixture has the opposite builtin mismatch.
- Adopt only these two labels across ISO, POSIX, XOPEN and extensions, for both
  bundled and project origins: 16 manifest rows, each retaining c11/c17/c23.
  Focused checks require one diagnostic, Source24, reason12, both builtin names,
  visible ordinal4, selected parameter value and unique staged main.wove primary
  anchors. Dedicated native builtin JSON/human fixtures retain exact wording.
- The earlier Darwin inventory reached the Linux declarations' cfg-hidden import
  error29 and therefore did not exercise these type checks. Reproduce the real
  failure with the existing qualified master-equivalent compiler and actual
  Clang Linux-target facts from an opaquely copied glibc SDK. This cross-target
  check is not claimed as execution on the Linux CI host or a native runtime run.
- Size, LongDouble, native Float32 and Other remain distinct nominal guards.
  Shared-borrow and overlapping-loan precedence, Darwin cfg-hidden availability,
  exit status, empty stdout and LF framing retain their owning contracts. No
  compiler, provider, fixture source, runner or anchor resolver changes.


## Named fixed argument type descriptions (#2728)

- Reuse reason12 only after the existing unequal-type guard records an exact
  argument-root proof. Keep semantic IDs in ResolvedTypeMismatchRead within the
  checker; display TypeDescription uses a tagged builtin key or canonical Wove
  name SourceLocation. Record IDs never become scalar-name keys. Original owner
  qualification is captured before lowering to the handle context marker;
  TypeQualifier remains independent of the borrow-form permission witness.
- Admit only fully published fixed direct calls with complete bounded actual /
  visible-formal order, the original primary bytes, and matching selected formal
  and seed type. Preserve target/result resolution, arity, ownership and borrow
  precedence. Indirect, variadic, nested/result and unsupported native or
  structural families retain their existing explanations or generic failure.
- Support original nongeneric named structs/enums, native nullptr values and
  native owners in this bounded display slice. Copy both selected canonical
  names into existing owned captured-fact bytes while their sources remain live.
  The expected/actual providers, call site and raw annotation can all differ.
  Renderers use owned bytes without graph, alias or C-spelling lookup. Missing,
  partial or homonymous equal-display names fall back to the existing generic
  message rather than inventing qualification or misleading type equality.
- Fresh EntryRead and DiagnosticContext constructors explicitly default the new
  fields; the existing receiver failure copy preserves the proof. Other failure
  remaps clear it. Existing builtin proof success and scalar-name protocol stay
  unchanged. No reason, syntax, native compatibility check or public JSON field
  is added; expected_type / actual_type reuse their existing owned string fields.
- The inventory covers 976 header rows / 410 authored-input captures, 1,056
  reasonless Source24 CLI rows with 403 call-enclosed or uncertain candidates,
  and 410 literal generic human rows with 41 direct candidates and seven encoded
  controls. Adopt five dedicated JSON, three dedicated human and two focused API
  expectations, preserving their original status/code/primary and artifact
  contracts. No header expectation or shared runner changes in this feature.
  Linux-only native aliases hidden by Darwin cfg are outside the admitted type
  families; 20 paired real Linux-target controls retain exact original Source24
  output. Cross-target checks are not claimed as execution on the Linux CI host.
- Exact public controls cover the three demonstrated mismatch families, imported
  canonical aliases with independent UTF-8/CRLF providers, generic homonymous
  fallback and negative resolution/borrow/ownership/variadic/indirect cases.
  The packet unit overwrites canonical provider bytes before description and all
  borrowed source/captured bytes before rendering, checks exact JSON and derived
  exact-fit/short buffers, and rejects incomplete or unrelated proof contexts.
  Existing moved/uninitialized/loan and encoded lexical controls remain exact on
  both genuine parent and current products. New public rows pass on both actual
  seed-built and final products from the retained normal pipeline.


## Resolved local subjects at temporary loans (#2736)

- The current inventory has 635 existing ownership snapshots: 149 moves and
  173 named loans already retain their subject/keeper, cause and help. The
  bounded missing detail is the accessed local name at an existing Source24 /
  reason3 temporary-loan rejection, not a missing move or lifetime checker.
- At plan_local's completed find_conflicting_loan guard, retain only the
  already resolved declaration/target through EntryRead.binding. The adapter
  first delegates to loan_conflict_at, then admits that local subject only for
  TemporaryLoanConflict with an earlier site and no existing named keeper.
  Missing provenance and named/possible/iteration roles remain unchanged.
  No lookup, graph walk, semantic IR field, diagnostic schema or cause is added.
- Existing expression-error normalization and owned binding snapshots carry the
  name to the shared description. Its named access message uses owned text;
  unavailable names retain the original unnamed message. Original code, primary
  and earlier-loan spans, separate-operation advice and rejection order remain.
- The genuine current final compiler reproduces the gap in canonical i32:inc
  and supported postfix forms. Exact JSON/human fixtures cover both, an earlier
  unresolved-borrow error and failed-build preservation. A real compiled repair
  hoists the read before the loan and observes the resulting stored value42.
  The actual seed-built compiler runs these same public controls.
- The affected-cause audit executes 77 CLI and 164 header profile rows through
  the stock runners, using actual host or real Linux-target facts as selected.
  Ten JSON packets change only their message and added binding; eight exact
  human counterparts follow. Two API rows retain focused name, reason, exact
  primary/binding/loan anchors, framing, help and preservation checks. All 164
  header expectations remain unchanged; cross-target checks are not Linux-host
  CI execution. Remaining human-only controls preserve exact output.
- The packet unit checks unavailable loan/name authority and distinct keeper
  roles, owns exact JSON and human data after overwriting the original source,
  derives exact-fit/short buffers from the serialized packet, and preserves the
  unnamed unavailable-evidence fallback. Existing ownership, assignment, keeper,
  borrow-form and named-type suites pass without changing their other causes.


## Local loan graph binding expectations (#2736)

- Actual master 48e27ba82 failed seven graph-language manifests after #2737:
  the local-loan subject is now retained, while the full diagnostic frames still
  expected an absent binding. The Source24 primary, reason3 and earlier-loan
  evidence are unchanged; the compiler's new subject is the intended contract.
- Inventory all graph fixtures in this Source24 / TemporaryLoanConflict frame
  namespace. Exactly seven cases retain the stale absence expectation, matching
  every failure in the actual Linux Language job. Their actual Linux frames and
  current qualified final-compiler probe frames agree byte for byte.
- Replace only each case's binding coordinates with the proved local declaration
  span. Keep all other rows, flags, modes, assets, environment selection and full
  framing exact. Reuse the stock Make runner and the existing qualified compiler;
  no product/runner change, matcher weakening, blanket regeneration, attribution
  build or broad CI retry is needed. The ordinary field audit stays separate.
- The same actual master run also fails three CLI shards: focused message
  assertions in scoped-native-outputs/address-then-read,
  scoped-native-maybe-outputs/address-then-read and
  mutable-holder-formals/stale_owner still require the generic wording. The
  actual qualified compiler retains cursor, cursor and holder respectively.
- Audit all 13 focused CLI rows requiring that generic temporary-loan message.
  Exactly those three change; the other ten retain their existing explanations.
  Updating only the message assertion makes every original count, framing,
  Source24, reason, primary span and other selected evidence check pass. All
  eleven other focused ownership consumers retain no packet-wide equality
  assertion affected by the new optional binding. Keep dedicated exact packet
  and human wording coverage in local-loan-subject-diagnostics.tsv.


## Canonical owners in ordinary field lookup messages (#2746)

- A working field renamed from value to payload leaves a rejected old use in
  canonical access, path/receiver access, named constructors and imported forms.
  All six maintenance baselines pass before the rename and after repair. Their
  completed Source34 / UnresolvedStructField rejection already retains the
  selected canonical struct-name interval through declaration_location and
  context.related; the prior message only says "this struct".
- Prepare the optional owner spelling from that interval's own available related
  snapshot. Require the exact non-warning Source34 source role, a real related
  path and bounded nonempty interval. Copy the name into the existing owned
  message with u64 capacity accounting; unavailable provenance keeps the existing
  wording. No checker, cause, schema, semantic pass or renderer lookup changes.
- Audit all 45 exact JSON and 41 exact human wording consumers. Actual captures
  prove message-only updates for 42 JSON and 40 human rows; three JSON and one
  human unavailable-owner controls remain byte-identical. Recovery's unrelated
  return-type error, primary spans, related declaration locations, reference
  namespace, status, framing, help, input preservation and other causes remain
  exact. No other structured or focused wording consumer was found. All eleven
  Source34 / serialized reason32 graph frames keep their existing contracts.
- Retain the existing owned packet checks after overwriting caller and provider
  sources, malformed/unavailable declaration and path bounds, unknown reasons,
  argv namespace, long field/path strings and derived exact-fit/short buffers.
  Add a distinct long canonical owner to exercise the additional message copy.
- Four exact JSON/human maintenance controls distinguish imported canonical
  Ledger from its Account alias after a field rename, for path access and a named
  constructor. Both failures preserve prior output and inventory bytes; the real
  repaired program returns 42 through the stock native runner. Derive intentional
  rejected field spellings from the formatter's valid repaired fixture, since
  canonical semantic formatting correctly rejects the unknown field itself.


## Selected fn-ref declaration evidence at arity failures (#2750)

- Ordinary direct and checked lexical-binding arity explanations already retain
  useful counts and declarations: the source inventory has 44 direct and 60
  indirect JSON records. Six generic native Source35 controls and sixteen header
  profile rows remain separate native contracts. All 131 public baseline outcomes
  pass before changing any expectation; invalid UTF-8 loader controls remain
  earlier failures outside this scope.
- Accepted inline fn-ref calls already retain exact counts but omit the selected
  signature's declaration. Their completed fn_ref_kind expression owns the actual
  ScalarFunction index. Use that selected row's own name node, file and source
  base only at the two existing missing/extra rejections. An interned layout's
  first provider, a returned callable's producing function and dynamic expression
  targets supply no such authority. Missing or malformed optional authority keeps
  the existing counts-only result.
- Pass the existing function table through all three indirect-call callers. Reuse
  reason33, counts/location transport and owned related evidence; keep the inline
  message unnamed and lexical declarations unchanged. No new cause, payload,
  resolver search, renderer lookup, native compatibility check or evaluation pass
  is introduced. Source35, original spans, first-error and ownership order remain.
- Actual captures prove exactly thirteen JSON declaration-note additions and
  eleven human note additions, preserving every old message, count, primary and
  other record. Two Source35/reason33 graph evidence rows change; the other 42
  complete Source35 frames remain exact. Native minimum/extra argument rules and
  genuine missing-name/type/null errors keep their previous diagnostics.
- Four exact imported-alias outcomes select the right provider despite an earlier
  same-signature reference to the left provider. A returned-callable control with
  a valid producing-function index keeps its original counts-only output. Five
  real native programs return 42: both callable repairs, a fixed native fn-ref,
  and native variadic minimum/extra-argument comparisons with exact output.
- The existing indirect packet utility adds an unnamed call with a retained
  declaration, overwrites every input snapshot before rendering, and derives its
  exact-fit/short buffers. Existing unavailable/malformed provenance, conditional
  targets, UTF-8/physical CRLF and earlier result/name/type/ownership controls stay
  on their original paths. New rejection fixtures derive from formatted valid
  programs; the stock runners and artifact/publication contracts are unchanged.


## Empty prefixed integer magnitudes (#2755)

- At the existing `plan_suffixed_number` empty-prefixed-digit rejection, retain
  the exact built-in integer identified by the already isolated suffix. Reuse
  Source 25, reason 28 and the owned spelling/type message. No validator runs
  again, expected-type checks do not move, and no renderer resolves a type.
- The read-only audit classified 309 structured Source 25 records, including
  existing informative range/spelling reasons and separate generic character,
  float, suffix, macro and form failures. The unchanged stock baseline passed
  231 commands. The current consumer audit passed 396 exact JSON/human commands,
  adopting only five JSON and two human explanatory additions. All fifty full
  Source 25 graph frames remain unchanged. Structured JSON/JSONC fixtures use
  the existing reader; malformed fixtures remain outside the audit's parser.
- Twenty dedicated stock rows retain exact JSON/human output, original primary
  intervals and failed-publication/input preservation. They cover uppercase and
  signed prefixes, optional wide spelling without native capability claims,
  existing type/resolution precedence, unknown/float/absent suffix fallback and
  an aliased provider's physical UTF-8/CRLF positions. Two repaired programs
  execute natively and return 42 while retaining signed minima and separators.
- Existing integer packet tests cover all twelve type keys, unavailable and
  malformed facts, owned snapshots, capacity boundaries and parser controls.
  They are reused unchanged; no diagnostic schema, C-alias proof, accepted
  literal spelling or conversion/wrapping behavior changes.


## Unknown c-ext-nonnull parameters (#2764)

- The recognized nonnull dispatcher now retains only the original exhausted
  formal lookup's directive witness through the existing helper. Reuse reason
  115 `bridge.unknown_parameter`, Source23, original operand, actual Wove function
  and owned packet/help roles. No extra lookup, validation, reason, schema,
  native signature comparison or renderer resolution is added.
- The read-only audit classifies 619 exact source-kind Source23 records, including
  59 bridge-cause records across four cause families, 89 focused declaration
  contracts, two platform-profile rejections and all sixteen nonnull negatives.
  Checked semantic inspect is complete/checked/observed. All 193 original stock
  outcomes pass; exactly one JSON packet gains the existing explanatory cause,
  parameter reference, directive binding, function note and help. The other
  192 outcomes retain their complete original contracts.
- Thirteen new stock rows retain exact JSON/human output and failed-publication
  preservation. They cover later-name lookup, an aliased provider's physical
  UTF-8/CRLF positions, unknown-name before a later shape failure, earlier formal
  and repeated-fact errors, the original rejection's human counterpart and two
  user/bundled native repairs returning 42. Two graph rows keep exact primaries
  and add only independently anchored context in the original physical owner.
- Missing/malformed authority, quoting, repeated name/fact, incompatible types,
  nullable/extent/macro/variadic contracts and optional-platform selection stay on
  their existing paths. The fresh general packet root already owns bridge
  reference snapshots/capacities and array-count producer controls; native
  assets remain opaque and authored Wove contracts remain trusted.


## Enum payload binding name counts (#2768)

- At the existing typed `read_single_pattern_name` exact-one-name guard, retain
  Source24 and the whole binder primary with nominal reason126
  `match.payload_binding_name_count`. The already selected variant arena row,
  file and source base supply its optional original name location on failure;
  no extra membership/type lookup or arbitrary interned provider is used.
- Public extra-name patterns reach this guard. Zero-name `(let)` rejects earlier
  during source-name admission, before payload versus ordinary unit-arm role is
  known. Its exact generic error stays unchanged. No source admission, accepted
  syntax, ownership, exhaustiveness, warning or first-error rule changes.
- Four extra-name JSON/human pairs cover statement/value matches, an imported
  alias with a different enum registered first, and physical UTF-8/CRLF bytes.
  Two zero-name pairs keep their earlier generic Source24 boundary. Six exact
  graph frames retain the same primaries and add only captured variant evidence
  for the four typed failures. Local and aliased valid repairs check successfully
  and execute with sanitizers, returning 42. Existing named/discard repairs stay.
- The full seven native and six graph owning manifests retain their original
  contracts, including all 415 previously captured outcomes, reason86/85 evidence
  clearing, malformed names, metadata, ordinary unit-arm lets, resolution,
  duplicate/unknown variants, constructor type/arity and coverage precedence.
  No original expectation is regenerated or converted to a weaker matcher.
- The general packet root calls an owned-input helper for reason126: source/path
  buffers are overwritten and released before exact JSON/human rendering;
  unavailable, empty-path, negative-file, out-of-bounds and reversed optional
  evidence omit the note. Wrong codes, warnings, argv, bad primaries and absent
  authority stay generic; old reason86 still clears injected related evidence.
  Exact/short JSON capacities derive from fixture bytes. The nominal encoder and
  checked test boundary explicitly retain wire 126 without ordinal conversion.


## Floating operator operand types (#2781)

- Extend only the diagnostic shared completed-parent whitelist to the existing
  width-generic floating opcode decoder. Preserve its checked result, unary or
  binary arity, exact failed node, expected-type proof and bounded ordinal zip.
  Reuse reason35 and owned closed expected/actual/operand facts. No admission,
  conversion/overload policy, semantic pass, renderer lookup or schema changes.
- Original canonical/inferred/receiver/head-chain integer and Boolean edits
  already explain their operands. Corresponding floating arithmetic/comparison
  edits and all five language float widths expose the proved generic gap.
  Matching syntax neighbors pass. All eight integer/Boolean form pairs retain
  their exact original JSON/human bytes with the new compiler.
- All 365 original outcomes pass through the complete four stock owning suites:
  359 remain byte-identical; only float-control, direct float-call result and
  callable float-parent JSON/human pairs gain the existing explanation. Their
  three graph rows retain exact primaries and absent binding/declaration roles,
  changing only context 0 to 35. No other original expectation is regenerated.
- Eighteen new negative programs preserve their original physical primaries:
  fifteen typed floating failures and three byte-identical earlier name, move
  and named-loan failures. Exact public and graph frames cover current forms,
  unary/first operands, all widths, aliases/imported bodies and UTF-8/CRLF bytes.
  One ordinary build preserves previous opaque output. Two strict sanitized
  native repairs return 42, including a call evaluated once; check-only wide
  failures make no guessed native capability claim.
- The existing operator packet root owns generic all-width arithmetic/unary/
  comparison parent checks, invalid-result and conversion exclusions, and three
  exact owned float packets covering all five scalar names. Existing copied
  source/path lifetime, malformed/unavailable facts, warning/argv boundaries,
  exact/short/zero writes and Boolean short-circuit controls are reused.
- Four targeted transitive source consumers retain exact original outcomes at
  earlier assignment or excluded conversion guards. The eighty float-bearing
  header/profile negatives are native parameter/result/alias/overlap contracts;
  the changed float-parent predicate does not admit those paths. The structured
  library's generic records use other source codes. No native header parsing,
  compatibility reconstruction, broad duplicate header execution or blanket
  expectation refresh is used.

### Repeated command options (#2787, under #826)

- Actual-master `38c7c4a97` profile audit: missing/empty values, unknown options
  and absent selected profiles already retain their own causes. The existing
  single-use guard still returned generic argv5 for a second valid occurrence.
- Capture command, written second option and its original option-token index at
  that guard after value validation. Reason127 `argv.repeated_option` explains
  the existing once-only rule through the owned ArgvOptionFacts packet; no
  renderer lookup, value-grammar inference or prior-occurrence reconstruction.
- Preserve argv5/exit1, alias/polarity grouping, accepted diagnostic polarity,
  profile/config ordering, repeatable/reset forms and separate mode-conflict10.
  Exact JSON/human CLI fixtures and parser/owned-packet controls protect original
  indices, released/overwritten input, serialization capacity and malformed,
  unavailable, foreign-code/source/warning evidence fallbacks.
- Existing focused baseline: 87 complete stock profile/option/configuration rows;
  retained exact public captures and the namespace-specific expectation inventory
  live under `build/cli-profile-diagnostic-audit/`. No existing exact argv5 native
  manifest expectation was found; unrelated numeric namespaces remain unchanged.
- Validation: 119 complete CLI contracts pass, with all 87 original public
  outcomes byte-identical; six fresh diagnostic/argv units and all 225 existing
  command-resolver cases pass. Success controls use real native target facts
  without asserting private launch counts; rejected rows retain zero-native-work
  assertions. The current final release comes from the normal seed-to-final
  pipeline, with literal version/hash and immutable delivery evidence under
  `build/cli-profile-diagnostics/`.

### Short canonical floating operation failures (#2792, under #826)

- Actual green master `23ea85344` explains unknown numeric/Boolean receivers and
  canonical integer/Boolean/long floating heads. The minimum-width guard still
  loses the explicit family for one-byte canonical f16/f32/f64/f80 suffixes;
  f128 reaches the existing exact namespace proof because its prefix is longer.
- Retain the same exact type/colon and nonempty suffix at that existing rejection,
  reusing reason71 `operator.unknown_operation` and its owned packet. Preserve the
  historical zero opcode for every short head without dispatching newly accepted
  shorthand, changing operation policy or resolving a type in a renderer.
- Before captures retain all 147 existing complete CLI outcomes and 29 graph
  contracts. Precisely adopt the existing short-f32 JSON/human packet and graph
  context; add width-edge, receiver, unknown-family, earlier name/type and malformed
  controls. Valid formatted value/binding repairs compute and execute 42 under
  strict warnings and sanitizers. Direct source-reader controls protect zero
  opcodes, reset/unavailable facts, exact offset/type domains and empty suffixes.
- Wrong struct fields, unresolved families, original parse/order/span contracts
  and genuine native f80/f128 capability failures remain separate. Audit evidence
  lives under `build/unknown-short-float-operation-audit/`.
- Validation: 175 complete CLI cases, 39 graph cases and both fresh source-scan /
  unknown-operation units pass. Of 147 prior CLI outcomes, 145 contracts remain
  unchanged: 141 streams are byte-identical and four existing formatter cases
  differ only in their documented per-run absolute workspace paths. The two
  short-f32 presentations receive only the precise explanation/suffix addition.
  Both real native f80/f128 capability failures remain byte-identical in JSON and
  human output. Formatter coverage uses the same reason and preserves its input.

### Ordinary named Wove value returns (#2801, under #826)

- Actual green master `691688e1d` still gives generic Source24 for ordinary
  struct/enum parameter or local returns after a declared result type changes.
  The existing read rejection retains exact unequal semantic type identities;
  the checked caller result confirms the expected identity at the return root.
- Reuse reason34 `return.type_mismatch` and the existing owned tagged type-text
  pair. Select original nongeneric Wove nominal declarations or closed builtin
  names, with no alias inference, semantic pass or renderer lookup. Optional
  annotation evidence comes from this actual function's authored result operand.
  Keep code, span, ownership, borrow and first-error behavior unchanged.
- Exact JSON/human controls cover struct locals/parameters, both enum storage
  kinds, builtin/nominal pairs, multiple returns, canonical imported aliases and
  physical CRLF/UTF-8 quoted paths. Missing/ambiguous names, borrowed origins,
  native/scoped types, specializations, calls and constructor failures keep their
  existing paths. Owned-packet controls release/overwrite source and captured
  storage and protect complete capture, reason tags and JSON capacities.
- Validation retains all 638 complete owning CLI contracts: 624 public streams
  are byte-identical and 14 existing formatter cases differ only in their actual
  per-run absolute source paths. Add 32 focused CLI rows, including two strict
  sanitized native programs computing 42 and two unchanged formatter fallbacks.
  All 168 owning graph cases and both fresh return/argument units pass. The two
  surviving exact native/borrow escape primaries also pass their full original
  stock contracts with before and after compilers. No old expectation changes.
- The genuine after release comes from normal self-host source `2df28febb`,
  literal `wovec 0.0.261210.1418-2df28fe`, SHA256
  `92ab3a7feed57b334e180a8585ff852f848f55180f59cd796f0d8419d9948259`.
  Source/manifest audit, public captures and delivery evidence live under
  `build/named-return-type-diagnostic-audit/` and
  `build/named-return-type-diagnostics/`.

### Ordinary named mutable-local assignments (#2806, under #826)

- Actual green master `117eeb821` explains primitive assignments but still gives
  generic Source24 for ordinary named struct/enum values assigned after a local
  binding's inferred type changes. The existing read rejection retains exact
  unequal semantic identities; the planner retains the actual selected lexical
  let-mut declaration and copied expected seed. All three authorities must agree.
- Reuse reason44 `binding.assignment_type_mismatch` and independently owned
  canonical type-name capture. Select only original nongeneric Wove nominal
  declarations or closed builtin names; retain optional binding evidence from the
  actual selected declaration. No acceptance, assignment, mutability, ownership,
  borrowing, target resolution or renderer lookup changes.
- Exact JSON/human controls cover parameter/local values, both enum storage
  kinds, builtin/nominal mixed pairs, shadowed locals and imported canonical
  aliases with physical CRLF/UTF-8 quoted files. Two matching programs compute42
  through the assigned struct field or enum payload under strict sanitizers.
  Readonly, unresolved, moved-value, constructor, field and unsupported-target
  failures retain their existing explanations and exact primaries. Homonymous or
  missing evidence stays generic; formatter retains its existing fallback.
- The complete Wove-only exact Source24 expectation audit identifies two external
  writable-C-string assignment roots as native module bindings; both complete
  stock contracts pass before and after. No foreign-source inspection or blanket
  expectation regeneration is used.
- Validation: 561 original complete CLI contracts unchanged (559 byte-identical
  public streams; two only actual formatter workspace paths normalized), 42 new
  complete CLI contracts, two external native-module controls, 210 graph cases
  and four fresh assignment/field/argument/return units. Owned-packet controls
  cover original seed/declaration agreement, unavailable/foreign authority,
  optional evidence, independent reason tags, released/overwritten storage and
  exact/short JSON capacities. No existing expectation edits.
- Genuine normal release producer `42695ae48`, literal
  `wovec 0.0.261210.1515-42695ae`, SHA256
  `7f422defa5e956666acfcd0f39f72faa4f07cf5fa13def19f512bd3addb24ad6`.
  Before captures and delivery evidence live under
  `build/named-assignment-type-diagnostic-audit/` and
  `build/named-assignment-type-diagnostics/`.

## Nominal command option forms (#2672)

`OptionForm` carries unmatched, switch, single-value, repeatable-value and reset
contracts directly through command descriptors, selected options/values and
`ArgvOptionFacts`. Single-use and value-taking membership names its alternatives;
there is no numeric form codec. Unmatched still cannot authorize a recognized
option diagnostic, while out-of-domain integer/foreign-enum inputs are static
type refusals. Original argv views, value presence, reasons, precedence and exact
JSON/human text remain independent evidence.

`CommandArgument` also carries materialized inputs, so its `ArgumentForm` sum
retains the same `OptionForm` payload for named options, distinct unmatched and
mapped-input states, and a project-entry JSON row as identity data. This removes
the old marker/row-index overload without deriving a form from byte offsets.
The generic `ArgSpec.form` flag/value/positional domain is separate.

Existing alias, command-resolution, owned diagnostic packet and native option/
profile/entry fixtures cover this transport. Added source refusals protect both
nominal storage boundaries, and a standalone fixture distinguishes default
absence, named reset, mapped input and project row zero.

## Generic argv parser outcomes (#2672)

`ArgParseError` stays nominal through `ArgParseResult`, `ArgSelection`, parser
helper parameters and the standalone options resolver. `OptionsOutcome` carries
the same actual argv failure, success, missing output, or a separate existing
configuration-code payload. It replaces the mixed numeric source/error pair;
there is no argv error-number adapter. Success is checked before any argv
failure is wrapped. Configuration-code migration is a separate family.

`FlagSelection` distinguishes absent implicit flag evidence from the actual
Boolean payload, including false. The distinct `BooleanWord` decoder returns
invalid spelling or a Boolean directly. Neither uses numeric polarity; argv/spec
indices, original byte spans and parsed value presence remain independent data.
The terminal host-entry fixture still reports its actual unknown-option argv
index, selected by the named outcome. Private parser assertions use named
outcomes rather than decoding numbers.

## Retained configuration causes (#2672)

`ConfigFailureCause` is the actual closed authority domain throughout
`ProjectValue`, `ConfigFailureFacts`, schema-failure helpers, result envelopes,
expectation capture and diagnostic consumers. `None` carries no rejection
authority; the original unknown-key, kind, value or syntax guard supplies its
named alternative. No cause-number adapter or reconstruction from scope, rule,
expected kind, actual kind or diagnostic code remains.

The general configuration result/error family and the JSON reader's separate
syntax-detail codes remain outside this migration. Syntax facts retain the
actual upstream reader detail as separate data; authored rows, spans and
requirements stay unchanged. Named fixture expectations preserve generic
fallbacks, mismatched facts, exact JSON/human output and capacities. Raw and
foreign cause values are rejected at the two real stored-field boundaries.

## Shared JSON syntax-detail authority (#2672)

`JsonParseResult.error` carries a single `JsonError`. The reader emits
`ExpectedColon` at the object-key delimiter guard. Project configuration
retains reader failures in `ConfigFailureFacts.syntax` independently of
schema codes. Only `ExpectedColon` supplies the colon-specific wording.
The compiler uses the zero-based declaration position of `JsonError` at
numeric diagnostic boundaries. Keep the existing variants in order and
append new ones only. Check additions against schema and AST workspace
codes before publishing them. A numeric code alone cannot establish the
expected-colon cause.

Expected-colon token/EOF spans, other malformed JSON behavior and exact owned
JSON/human packets remain covered. A missing-authority refusal replaces the
artificial detail-two value; cross-reason and raw/foreign stored-field controls
retain the actual rejection boundaries. Clang's empty result has no syntax
authority and preserves its original general error identity.

### #3394 — missing active Wove C bridge provider

`BridgeProviderMissing / import.bridge_provider_missing` belongs only to two
completed, error-free C provider lookups with no selected Wove provider: the
module import and a selected bridge-local prerequisite. The direct full-use
primary and nested quoted-key primary retain their original Source27 spans.
The authored key travels as explicit original-file byte bounds through the
existing graph failure path; a different first failure cannot inherit it.

Shared normalization retains only the original cause and an optional bounded
key inside that primary. The message uses its authored spelling, with unnamed
wording when source or evidence is unavailable. It supplies no invented value
reference, namespace, provider declaration or native-header absence claim.
Loading the matching Wove provider module is a tested repair. An inactive
provider remains unavailable in the active selection.

Ordinary Wove resolution and verified source-read failures, earlier import and
cfg errors, bridge cycles28, export misses29 and native Clang72 keep their own
contracts. Module-level empty selections still require their provider; legal
private include-only uses and native includes remain provider-free. There is
no new traversal, filesystem operation, provider search in a renderer or native
validation. Exact owned JSON/human, fallback and graph-provenance controls use
the existing aggregate diagnostic packet.

## Unavailable ordinary Wove imports and formatter failure transport (#3399)

`source.import_unavailable` is captured only at the existing canonical-path,
expanded directory-entry and nonregular-source guards for selected `wove-file`
and `wove-lib` imports. Source27 and its full importing-use primary stay intact.
The shared message owns the already validated authored request spelling and gives
conditional path, library-root and directory-entry guidance. It does not claim a
missing file, permission failure or errno. Unknown aliases retain Source26 and
actual failed verified reads retain `source.import_read_failed`.

The project snapshot retains the exact completed loader failure in its already
reserved edge row and advances only the loader's initialized byte prefix. Format
reports it only after owned-cause precedence, when code, file and both primary
bounds match the failed plan and edge, without repeating resolver, deduplication
or filesystem work. Unrelated edges and missing native facts retain their prior
fallback. No failed provider file is published and no source is rewritten.

## Requested root module excluded by cfg (#3402)

`entry.module_cfg_excluded` belongs only to the existing graph rejection of an
inactive requested root under Source31. The selector's already evaluated positive
cfg exclusion is retained through ModuleRead and FileRead. It is consumed only
when the same graph frame is the requested root and no earlier error exists.
Malformed cfg, opaque directives and unrelated inactive dependencies keep their
existing behavior. No excluded declaration is visited or main definition inferred.

The whole-module primary, Source31 and rejection order remain unchanged. The shared
owned packet explains the module exclusion and suggests checking authored module
conditions and active flags or target. It invents no required flag value or
selected target fact. Direct-main Source22 and its existing witness remain intact.
Normalization requires the explicit cause, nonwarning source namespace and usable
original primary; unrelated semantic fields and stale notes are cleared.

## Cfg predicate nesting limit (#3405)

`cfg.nesting_limit_exceeded` belongs only to the existing cfg_selection depth64
rejection, before inspecting its current operand. Source21, that operand's exact
primary, the depth63 boundary, cap precedence over unknown or malformed operands
and validation after earlier false conditions stay unchanged. The guard reuses
selection_error and the existing owned selection transport and normalization.
No extra traversal, evaluation, count inference or syntax change is introduced.

The shared JSON/human packet asks for a shallower predicate. Shallow arity,
unsupported predicates, invalid target/flag operands, forbidden placement and
opaque directives retain their own paths. The two existing direct depth64 unit
controls now identify the cap instead of interpreting their unvisited operands.
Exact owned UTF-8/CRLF packets protect normalization and serializer capacities.

The focused CLI owner retains exact JSON/human output through check, build and
format for the cap and an earlier-false condition. Rejected commands preserve
source, configuration, prior executable/retained-C bytes and open descriptors.
The depth63 boundary and simplified repair build with strict C17 flags and run
to42; the accepted boundary also retains canonical formatting. The bounded
original-reader audit runs the conservative existing controls before adoption;
no generic fixture is reclassified solely from its numeric Source21 code.


## Cfg placement (#3413)

`cfg.invalid_placement` belongs only to select_directive's existing nonselectable
owner guard after successful or unresolved-target predicate evaluation. It keeps
Source21 and the whole original cfg directive. Malformed predicates and test
markers retain their earlier reasons and spans; a false predicate does not make
unsupported placement valid. The cause does not claim an owner identity or a
missing target, including mode-only metadata adapters that lack target facts.

The shared owned packet shows the supported surrounding group spelling. Existing
selection transport and normalization clear unrelated facts and perform no extra
selection, target lookup, syntax traversal or validation. Exact JSON/human packet
controls reuse the established directive ownership, namespace and capacity tests.

The bounded original-reader audit qualifies all91 conservative controls before
adoption. Only150 proven explanation cells change across27 existing manifests
(10 native rows and35 host cases); all status, primary locations, framing,
artifact/input/open-view guarantees and unrelated metadata/test errors remain
intact. All21 graph and2 source-protocol controls stay unchanged. Dedicated
check/build/format JSON/human fixtures cover true, false and unresolved-target
placement. Surrounding-group repairs visibly select a mutation (43) or exclude
it (42), using strict C17 native builds.


## Statement cfg placement transport (#3415)

The statement control-block and match-arm readers already return EntryRead with
cfg.invalid_placement captured by the existing nonselectable-owner guard. Their
statement planner error branches previously projected only selected grammar
causes and then called body_error, dropping the retained selection cause.

At those two fallback boundaries only, the planner now projects the existing
Source21 selection context and forwards it only when its nominal reason is
CfgInvalidPlacement. Existing EntryRead.reason and BodyPlan.context suffice; no
carrier schema, producer guard or validation order changes. Malformed predicates,
test markers, earlier Source24 outcomes and unrelated causes retain their exact
existing paths. Source code and primary spans are never inspected to infer a
cause, and no selector, target lookup or syntax traversal is repeated.


The original-reader audit qualifies all 46 conservative controls before adopting
26 proven explanation cells: the six statement recipes and the existing native
match-binder JSON/human pair. Graph and source protocol expectations stay exact.
All 64 paired views retain original codes, spans and precedence, including their
already-explained expression controls. Dedicated CLI fixtures cover true and
unresolved-target placement at both boundaries, imported UTF-8/CRLF defining-file
transport through check/build/format, and unchanged malformed/test/Source24
failures. Source, configuration, prior outputs and open descriptors survive.

## Source module root (#3419)

`module.root_form_required` belongs only to `select_module_root`'s existing
checked head guard, `source_keyword(head) != module`. It preserves Source18 and
the original head span. Lexical root/tag/unclosed/extra-input errors, module-name
errors and selected ordinary-declaration errors retain their own causes and
precedence. No source spelling, module name or declaration is inferred.

The existing ModuleRead/SourceFailure and graph/formatter admission paths carry
only the captured nominal cause. Closed Source18 normalization clears stale
related, provider, name, argument and type evidence before both owned renderers.
Packet controls retain exact JSON/human UTF-8/CRLF snapshots, unavailable-source
behavior, namespace/bounds exclusions, and exact-fit/short JSON capacities.

The evaluated Make/reader audit includes both header bridge origins, Linux/Darwin
alternatives and generated standard/feature phases: 146 owners and 48,857 header
contexts contain no generic Source18 expectation. The source module protocol's
`wrong module head` row and the conservative formatter code24 control remain
unchanged. Dedicated CLI controls retain exact output and source/configuration,
prior artifact and open-descriptor preservation across check/build/format, with
lexical/name precedence exclusions and an imported UTF-8/CRLF wrong root. The
valid module wrapper builds under strict C17 and runs with result42.

## Inferred array-owner copies (#3425)

The existing `ownership.implicit_copy` cause also describes an ordinary inferred
local initializer read of an already resolved array owner when `plan_local` has
rejected its original contextual match. Expected42 alone also serves conditional
arm inference, so the existing `local_initializer` parent/statement predicate
restricts this cause to direct let/let-mut values. Conditional arms remain generic;
explicit borrows, storage/field receivers, callable lookup and moves keep their
original roles and expectations. The existing array-owner predicate is retained at its
original evaluation point. The original mismatch result and evidence are built
once, then only its nominal cause is attached to this proven subset.

Lookup, availability, explicit type mismatches and applicable loan failures keep
their original checks, precedence and operand spans. No ownership permission,
name, declaration or extra type evidence is inferred; existing cause-only
transport, normalization, message and conditional help remain unchanged.

Dedicated cases reuse the aggregate provenance fixture for exact check/format
JSON/human output, original input/open-view preservation, ordinary byte arrays,
explicit scalar mismatch and moved-binding precedence. A blind move still fails
at the later original read. The shared alias repair reads through both names,
builds under strict C17 and runs42.

## Program entry calls and references (#3695)

`call.entry_target_unavailable` belongs only to the actual resolved function's
entry flag in `plan_call` and `read_function_reference`. Direct calls preserve
Source34, while fn-ref preserves Source24; both retain the authored target span.
Unresolved annotated targets retain their original failures, and
fn-ref form, lookup and output-source checks retain their original precedence.
No name spelling, declaration, signature or argument evidence is inferred.

The existing EntryRead cause is projected before surrounding value-role
explanations. Closed normalization admits only these two source codes and a
usable primary, clearing stale names, types, declarations and counts. Both owned
renderers share the static restriction and a repair that moves shared work to an
ordinary function. A function named main in an imported module and a lexical
callable named main remain ordinary selected targets. Native callback formal
requirements still precede checking their fn-ref argument.

Formatter module checking does not select the executable ABI entry. The existing
shared-argument-borrow rejection in the forbidden-entry fixture therefore keeps
its own Source24 reason and exact location in format; it is not relabelled as an
entry error. The dedicated host recipe retains this mode-specific precedence
alongside both check/build entry explanations and open-file preservation.

## Imported local-name collisions (#3703)

`import.local_name_conflict` belongs only to `publish_binding_from` after its
existing namespace lookup selects a real previous local name. Source30 and the
new selector's primary remain unchanged. The retained original uses the selected
binding's owner and local-name span, never its canonical provider declaration.
Both import/local and import/alias conflicts share the static explanation, a
previous-name note and an explicit as/rename repair. Reserved type names, missing
exports, invalid selectors, ordinary duplicate declarations and table capacity
retain their separate guards and precedence.

The existing GraphRead reason and DeclarationConflict carry the evidence. Only a
matching first failure transfers both sites through graph completion; import
projection precedes ordinary declaration-conflict projection. At the existing
private C arena-to-file boundary, the prior name is rebased through its already
known owner range once. No name lookup, source traversal or native validation is
repeated. Closed owned normalization keeps only the cause and prior local-name
location, clearing stale namespace, provider, type, binding and argument data.

## Required generic operation arguments (#3723)

`generic.operation_argument_required` explains the existing Source23 rejection
when an explicit ordinary function application's selected `fn` formal does not
receive a resolved concrete Wove operation. It states the required function-name
form and suggests a non-generic Wove function with the declared parameter and
result contracts. It does not infer a supplied type, an unresolved-name cause or
an unavailable declaration from unsuccessful operation resolution.

The original operand interval, selected formal and actual defining template
travel through existing specialization context and the shared owned packet.
Normalization rejects unrelated namespaces, warnings and invalid primaries and
clears unrelated type/count facts. Record applications, earlier selection and
argument failures, missing/extra counts and resolved operation-signature
mismatches retain their existing contracts. No resolver or type checker runs in
the renderer, and no new argument syntax or native admission is introduced.

The evaluated-reader inventory selected seven conservative native consumers
from 1,407 Source23 expectation candidates; only the existing unresolved
operation snapshot changed. Header profile alternatives contain no matching
Source23 expectations. The existing generic operation source protocol retains
all seven cases. Exact check/format JSON and human recipes cover an unknown
name and an imported inline expression, selected formal/template evidence,
UTF-8 provider paths, unchanged inputs, open descriptors and failed publication.
A concrete-function repair executes with result 42. Check treats the host entry
as unavailable for this role; formatting's ordinary-function interpretation
continues reporting its existing checked signature mismatch.

## Generic Boolean argument failures (#3729)

`generic.boolean_argument_required` retains the existing Source23 rejection
for a selected ordinary function's Boolean constant formal at the wrong-form
or kind guards. It states the bool constant requirement and suggests true,
false or forwarding a Boolean generic constant. It does not infer a supplied
type, resolve an argument name or reinterpret an error number.

The Boolean reader also retains `literal.boolean_value_invalid` at its existing
Source25 non-Atom and unrecognized-word payload guards. Function specialization
uses the existing literal-cause transport and owned literal renderer; record
applications keep their prior contract. Original code/operand spans, missing
and extra literal values, metadata, earlier arguments and application-count
precedence stay unchanged. Optional formal/template evidence belongs only to
the established argument requirement; the literal cause keeps its existing
truthful evidence policy.

The evaluated-reader inventory reuses verified unchanged Make ownership and
selects 16 native rows plus two formatter recipes from 1,897 conservative
Source23/25 candidates. All original assertions pass unchanged on parent and
candidate. Thirty-six paired public observations retain status, code, primary
and input bytes, including record, literal-count, metadata and type-priority
controls. Existing Boolean source cases retain their error frames and accepted
forwarding behavior. Exact JSON/human check/format recipes reuse the original
wrong-kind and malformed-word fixtures, preserve open inputs and publication,
and exercise a strict native true-argument repair taking its expected branch.

## Exact u32 generic argument failures (#3743)

`generic.u32_argument_required` explains the existing known type-tag rejection
for an explicit function's selected u32 constant formal. It retains Source23,
the original argument and selected formal/template evidence, and suggests a u32
literal or checked generic constant forwarding without inferring an actual
validated value. The existing i32 cause and unknown-tag/form/count outcomes
remain unchanged. The common function key also handles trusted bridge function
declarations; this explanation concerns their declared Wove generic contract,
not native compatibility or other native admission checks.

The already produced invalid-integer-spelling and out-of-range causes now
survive function-u32 specialization with the proven BuiltinName:U32 and original
formal location. Existing owned integer writers supply required type and bounds.
Record-u32 applications and contextual extent words keep their prior contracts;
legacy i32 literal transport is unchanged. Earlier metadata, type, argument and
count precedence and the original primary intervals remain authoritative.

The bounded original-reader audit selects 115 native rows and one host recipe;
all original assertions pass unchanged on parent and candidate. Fourteen core
paired public observations plus 32 distinct guard/admission/precedence
observations cover both serializers, formatter preservation, records, malformed
forms, counts, metadata, full-width bounds and prior arguments. Existing Boolean
and unsigned-array source protocols retain all 23 cases. Exact public recipes
cover tag, range and spelling failures plus a strict native checked-forwarding
repair returning 42. The shared requirement packet and seed ABI remain covered;
no new diagnostic runner, type syntax, evaluation or renderer lookup is added.

## Enum generic argument requirements (#3765)

`generic.enum_argument_required` retains the Source23 rejection at the existing
function enum-constant identity and qualifier guards. It explains the selected
formal's exact enum requirement and suggests `enum:new` for that enum and one of
its variants, or checked constant forwarding from the same enum. An unresolved
qualifier reaches the same requirement guard; no supplied type or unresolved-name
cause is inferred. Original primaries, selected formal/template locations and
source order remain authoritative.

Only function applications transport this captured cause. Record applications,
malformed constructors, metadata, missing variants, extra values and unknown
variants keep their existing errors and priority. The expected-only packet uses
the shared constant-requirement context validation; no renderer resolution or
new semantic facts are introduced. Trusted bridge declarations, when they reach
this common function key, retain their declared Wove generic contract.

The evaluated-reader audit reuses unchanged Make ownership and selects one
potentially related CLI row; its original assertions pass unchanged on parent
and candidate. Twelve paired JSON/human check/format observations cover wrong
enum qualifiers, forwarded constants and unavailable qualifiers. Twenty-nine
distinct guard/admission/precedence observations retain original codes, spans
and inputs. The eight existing generic-enum source cases remain covered.
Four exact public recipes reuse those existing fixtures, retain open inputs
and publication, and exercise a strict native checked-forwarding repair returning
42. The shared requirement packet and seed ABI cover namespace fallback and stale
fact filtering without adding a test runner or new syntax.

## Generic enum argument membership (#3770)

The existing `enum.unknown_variant` reason now survives a selected function's
completed enum argument lookup miss. Exact enum identity and value-count checks
still precede membership, and only a valid scalar variant spelling supplies the
cause. Original Source23 primaries remain unchanged; malformed variants, record
applications, metadata, wrong qualifiers and earlier argument failures retain
their separate contracts. Existing constructor/match Source34 and wildcard
behavior is unchanged. No new reason, lookup, type inference or suggestion pass
is added.

Both paths share the original enum definition interval validator in
`scalar/enums/definition.wove`. The selected canonical enum row supplies its
existing arena name index and original file/base. The helper validates the
same head, bounds and spelling before normalizing once, independently of the
record registry. Function generics never substitute a template or nonexistent
variant declaration for that note. Normalization admits explicit membership
causes under Source23 or Source34 and clears unrelated facts.

All four selected original CLI/formatter consumers pass unchanged on parent and
candidate. Twelve paired exact check/format JSON/human observations cover
canonical, type-new and short alias spellings with a local decoy enum; 37 guard
and precedence observations preserve codes, spans and input bytes. Eight existing
generic-enum and seven existing selected-variant source protocol cases remain
covered. Three new exact recipes reuse existing fixtures and preserve open inputs
and publication; the existing strict native forwarding repair returns 42.
The original owned packet gains a Source23 projection and an uncaptured Source23
control while retaining all Source34 namespace, snapshot and capacity assertions.

## Unsupported generic enum argument forms (#3773)

`generic.enum_argument_required` also explains the existing unsupported-form
exit for a selected function's enum constant argument. Literal atoms, non-enum
forms and runtime binding names retain Source23 and their complete original
operand primary. The existing selected formal/template evidence and enum:new
or checked-constant forwarding repair are reused without resolving an inner
call or runtime name, inferring its type or adding constant evaluation.

The shared operand reader accepts a caller-established typed form cause only
at that original exit. Ordinary constructor, formatter and enclosing-parameter
readers retain their original interface with no generic form cause. Recognized
constructors with missing operands, rejected metadata, extra values, wrong enum
identity or member errors remain independent. Only the existing function key
transports the captured cause; record applications keep their original result.

All seven surviving selected original consumers pass unchanged on parent and
candidate. Twelve paired public observations cover literal, typed form and a
real runtime enum binding; 45 guard/precedence observations retain codes, spans
and input bytes, including unresolved inner calls and record exclusions. Two
new exact JSON/human check/format recipes reuse the original enum fixtures and
preserve open inputs/publication. Existing packets, 15 enum source protocol
cases and the existing strict native forwarding repair remain covered; no new
packet scaffold, reason, lookup, type syntax, acceptance or duplicate repair
row is introduced.

## Generic parameter declaration kinds (#3775)

Three context-specific causes explain existing Source22 kind rejections without
changing acceptance or the original primary: Wove functions allow type, const
and fn; records allow type and const; selected bodyless native functions allow
only type. A nominal declaration context replaces the reader's previous function
boolean. Unsupported tags capture a cause only with an existing valid bare name
candidate; missing, malformed and reserved names retain their earlier rejection.
Record/native kind restrictions still follow full parameter syntax validation.
Duplicate, metadata, bounds and malformed function/constant signatures remain
separate. Unselected native declarations remain lazy.

The typed cause survives graph admission, expansion and record type preparation.
Public normalization requires Source22, a real nonempty source primary and the
explicit cause; unrelated facts are cleared. Messages offer only the legal kinds
for the actual declaration context, with no inferred target or declaration note.
No renderer lookup, native compatibility proof or language extension is added.

All 28 surviving selected original consumers pass unchanged on parent and
candidate, using evaluated Make reader ownership and existing staging. Twenty-four
paired check/format JSON/human observations preserve status, code, spans and input
bytes across the three contexts. Fifty-one exclusion observations preserve name,
duplicate, metadata, bounds and malformed-signature precedence, including an unused
native declaration. Three permanent exact-output recipes retain open input and
publication bytes; three check/format and strict native repairs exercise every
advertised kind and return 42. The existing requirement packet shares Source22
namespace, stale-fact and fallback controls without adding a test scaffold.

## Empty generic parameter lists (#3780)

`generic.parameter_list_empty` captures only the existing empty ordinary-operand
guards in the shared Wove function/record reader and selected native reader, after
metadata validation. Source22 and the original whole-form primary are unchanged.
The help offers adding a parameter or removing an unneeded generic form, without
inferring a missing name, unsupported kind, duplicate or unselected native failure.

The existing declaration explanation module is generalized to `generic_parameters`
and reuses its Source22 transport, bounded source normalization and stale-fact
filtering. No argument count, lookup, native proof or grammar change is added.
All 31 selected original consumer rows pass unchanged on the parent. Twelve
paired check/format JSON/human observations cover all three contexts; 55 original
precedence controls include metadata-only invalid lists in every context. Three
exact public recipes reuse existing staged fixtures and preserve open inputs and
publication bytes. Existing declaration repair recipes exercise valid kinds and
return 42 under strict native flags. The shared requirement packet adds this
cause to its existing namespace/fallback checks without a new scaffold.

## Duplicate generic parameter names (#3783)

`generic.parameter_name_duplicate` captures only the existing repeated-name
checks in Wove function/record and selected native parameter lists, after the
current parameter's complete syntax, allowed-kind and native-bound checks.
The original Source33 and second-name primary remain unchanged, including
type/constant collisions in the shared generic substitution namespace. The help
offers renaming one parameter and updating its uses. No ordinary declaration
namespace, first-declaration witness or renderer lookup is inferred.

The shared declaration context validates Source33 only for this explicit cause;
the four existing syntax/kind causes remain Source22-only. Packet coverage
checks both crossed code/cause pairs as well as existing stale-fact, namespace
and fallback contracts. Twelve paired public observations cover all three
contexts, and 61 exclusions retain earlier errors including malformed repeated
parameters and a native bound rejection. The evaluated-reader inventory selects
23 original Source33/generic consumers; exactly seven dedicated snapshots adopt
this intended cause without changing spans, flags or artifact checks. Three new
exact recipes reuse existing fixtures. Existing Wove function/record repairs
and a selected two-type-parameter native repair keep names distinct and return
42 under strict native flags. No new syntax, ownership feature or test scaffold
is introduced.

## Reserved generic parameter names (#3787)

`generic.parameter_name_reserved` explains only the existing primitive/capability
name reservation and the Boolean literal-name guard for const/fn parameters.
The latter still excludes type parameters. Original Source22 name spans and
metadata/kind precedence remain unchanged. The lexical name guard retains its
existing failure, and already explained missing/quoted names retain
`declaration.name_required` / `declaration.invalid_name`, including their
parse-phase file conventions. Duplicate generic names remain Source33.

The declaration transport, Source22/33 pair validation and stale-fact filtering
are reused. Eighteen paired public fallback observations cover all three
contexts; eighteen already explained missing/quoted-name observations and 69
exclusion/admission controls preserve earlier errors, duplicates and Boolean
type-name acceptance. The evaluated-reader inventory selects 34 existing
Source22/generic consumers for actual boundary checks and precise expectation
adoption only where the new cause is observed. Four exact public recipes reuse
existing fixtures; three existing strict native declaration repairs return 42.
The Boolean-literal owner gains one check-only type-name admission control, and
the shared packet gains the new reason without adding a test scaffold.

## Generic type requirement declarations (#3791)

Unsupported and repeated Wove type requirements now retain distinct causes at
the original common-reader checks. Actual native context instead explains that
native generic type parameters accept no requirements, including common-reader
failures and the existing native constraint guard. Every original Source22
operand primary remains unchanged. Names, metadata, kinds and duplicate
parameter validation keep their existing order; argument capability failures
remain separate. No capability syntax, trait lookup or compatibility proof is
added, and unselected native declarations remain lazy.

The existing declaration transport and normalization carry only these explicit
causes. Twenty-eight paired JSON/human check/format observations cover function,
record and native unknown/repeated/forbidden requirements. The evaluated-reader
inventory selects 38 original consumers; 73 exclusion/admission observations
preserve earlier failures and valid names. Three exact recipes reuse existing
fixtures, two primitive Wove function/record repairs exercise Send/Sync through
specialization, and the existing unbounded native repair is reused. All repairs
retain strict native flags and return 42. The capability owner protects real
argument capability rejection and composed storage; shared packet checks retain
namespace and stale-fact behavior without adding a test scaffold.

## Generic constant declaration operands (#3794)

Missing constant types and extra operands after a supported annotation now
retain distinct Wove declaration causes at the existing Source22 guards. Actual
native context reuses its type-parameters-only explanation and legal repair.
The original whole-form or first-extra-operand primary is unchanged. Earlier
unsupported annotations keep Source23, and names, metadata, kinds and duplicate
parameters keep their priority. No constant kind, type syntax, resolution or
native compatibility proof is added; unselected native declarations stay lazy.

The shared declaration transport, Source22/33 pair validation and stale-fact
filtering are reused. Twenty-four paired JSON/human check/format observations
cover all contexts. The evaluated-reader inventory selects 41 original
consumers; 83 exclusion/admission observations preserve earlier unsupported
annotation, metadata and name failures. Three exact recipes reuse existing
fixtures, as do the existing annotated function/record and type-only native
strict repairs returning 42. Shared packet coverage adds the two causes without
adding a runner or test scaffold.

## Generic function requirement declarations (#3797)

Wrong optional operation requirement forms, incomplete/body-bearing fn-type
signatures and trailing operands now retain distinct Wove-function causes at
the original three Source22 guards. Record/native contexts reuse their actual
allowed-kind guidance rather than suggesting unsupported fn parameters. All
original operand or whole-requirement primaries remain unchanged. Metadata,
collector, result-operand Source23, name and duplicate errors keep precedence.
The requirement remains optional; no function/type/call syntax or resolution
is added, and unselected native declarations stay lazy.

The shared declaration transport, Source22/33 pair validation and stale-fact
filtering are reused. Sixty paired JSON/human check/format observations cover
all shapes and contexts. The evaluated-reader inventory selects 44 original
consumers; 104 controls preserve earlier errors and accepted optionality. Five
exact recipes reuse existing fixtures, and one untyped-operation repair variant
proves accepted specialization/calling without the optional requirement. Existing
typed function/record/native repairs and shared packet checks are reused without
adding a runner or test scaffold. All strict native repairs return 42.


## Generic operation requirement result operands (#3800)

The existing empty-result and extra-result guards in `read_generic_parameter`
retain `ReturnsMissingType` / `returns.missing_type` and `ReturnsExtraOperand` /
`returns.unexpected_operand`, respectively. Both preserve Source23 and the
complete authored returns-form primary. Their existing owned JSON and human
messages/help are reused; no new type/count evidence or renderer search is added.
The extra-result guard also covers a forbidden from clause in this unnamed,
single-result signature context.

The cause passes through existing generic, entry, selected-native and graph
admission records. Record type preparation projects only the captured Source23
returns-form reason, discarding unrelated evidence. Earlier name, metadata,
signature collector and section/body failures retain priority. Later function
parameter kind restrictions, optional requirements and truly unselected native
declarations retain their existing behavior. Existing owned returns packet
normalization checks retain namespace, bounds, warning and stale-fact controls.


## Empty returns in callable and discovered-test signatures (#3805)

The completed empty-result guard in `read_signature_head` now captures the
existing `ReturnsMissingType` cause for callable and discovered-test modes as
well as named functions. Source23 and the complete returns-form primary remain
unchanged. The renamed `retained_returns_form_reason` accepts only missing/extra
returns causes with Source23 through callable shapes, record preparation and
test discovery. Earlier collector, missing-section, metadata and test-parameter
failures retain precedence, and unselected tests remain unvalidated.

Shared help qualifies result-origin clauses for named functions (#3803), while
keeping the single-result and void repairs for unnamed signatures. No syntax,
type lookup, result-kind admission or rendering validation changes. Existing
owned normalization and stale-fact controls remain in the shared packet.


## Selected test signature contracts (#3808)

The existing nonempty-test-params guard captures
`TestParametersUnsupported` / `test.parameters_unsupported`, preserving Source23
and the whole params-section primary before reading returns operands or types.
The literal-void test result rejection captures `TestResultTypeRequired` /
`test.result_type_required`, preserving Source23 and the authored type operand.
`complete_signature` receives the caller's nominal result cause; the ordinary
function caller passes None and keeps its existing resolved-result diagnostics.
No alias resolution, actual-type classification or parameter count is invented.

Test discovery retains these two causes and the existing missing/extra returns
causes under their original Source23 pairing. Closed owned normalization rejects
warnings, argv locations, missing files and unusable intervals while clearing
unrelated evidence. JSON and human output share the captured cause and static
repair. Collector, metadata, missing sections, empty/extra returns, body and
selection precedence remain unchanged. Named and callable functions retain their
existing argument/result contracts; unselected tests remain unvalidated.


## Retained test function section evidence (#3811)

Selected test discovery now carries DiagnosticContext instead of a scalar reason.
Its shared signature reader's existing missing params, returns, both, or body
facts and duplicate params, returns, or body facts retain the original
`function.missing_section` / `function.duplicate_section` explanation. Source23
signature and Source24 body primaries and rejection order remain unchanged.
The already captured first section row is projected by function_section_context
while the original local nodes remain alive; no search or interned provider
supplies provenance.

Early graph preparation retains these captured section facts and original
same-file related locations, plus existing test/returns causes. Existing owned
normalizers validate their nominal alternatives and code/interval pairings and
clear unrelated facts. Shared params/returns guidance states the test requirement
for empty params and literal void without adding a renderer mode or source lookup.
Earlier metadata, collector, test-parameter, result, empty/extra returns, body and
selection contracts remain unchanged. The source probe's intentional primary-only
protocol and artifact writer's existing error/count consumers remain intact.


## Empty value-returning bodies (#3820)

The shared signature reader captures the existing `FunctionMissingReturn` /
`function.missing_return` cause when a resolved nonvoid result has no active
body statements. Source24 and the whole authored body primary are unchanged.
The rejection still precedes parameter-shape and result-origin resolution;
missing/duplicate sections and result-type errors retain their earlier priority.
Signature registration forwards only that captured cause and the actual selected
function's optional original name. JSON and human check/format presentation reuse
the owned missing-return message and repair, with no second flow analysis,
renderer lookup, new syntax or change to valid void bodies and inactive statements.


## Extra return operands (#3825)

The existing mixed statement-value guard captures `ReturnExtraOperand` /
`return.unexpected_operand` only for an admitted return with a present first
value and another ordinary operand. Source24 and the whole-return primary are
unchanged. The earlier metadata/selection and terminal-return unreachable
lookahead keep priority; value lookup, result types and ownership stay unchecked.
No total count or selected void/nonvoid contract is invented. The separate
`return.value_count` zero/one result-presence contract is unchanged.

Fresh cause-only statement/body transport and owned normalization discard stale
counts, types and declarations. JSON and human check/format presentation share
the supported at-most-one-value explanation and context-qualified repair, without
new return syntax, type features or renderer validation.


## Incomplete for-loop operands (#3835)

The two neighboring missing-first/missing-following-source guards capture
`IterationOperandsRequired` / `iteration.operands_required` for an already
admitted for loop. Source24 and the whole-for primary are unchanged. The cause
asserts neither a validated binding, a source kind/type nor a complete count.
Existing binding-form/name, source-form, body, type and ownership diagnostics
remain separate; lexical/metadata/cfg and unreachable errors retain priority.

Fresh cause-only statement/body transport and owned normalization discard stale
semantic facts. JSON and human check/format presentation share the required
binding/source grammar and a verified range-loop repair. No loop syntax, source
admission, count walk, record fields or renderer lookup is added.


## Unsupported statement forms (#3841)

The existing statement-kind admission guard captures `StatementFormUnsupported`
/ `statement.form_unsupported`. Source24 and the complete original form or atom
primary remain unchanged. The guard precedes ordinary form-metadata admission;
it proves no expression, resolved target, type, count or metadata validity.
Earlier lexical, sequence-selection, receiver-resolution and unreachable errors
keep priority. Admitted call, store, growth, binding, assignment, return, control
and loop paths keep their later operand, name, type and ownership diagnostics.
Value-if and value-match arms remain expression contexts.

Fresh cause-only statement/body transport and owned normalization discard stale
facts. Check and format share the explanation and conditional repairs: bind or
return a value expression, or use `call` for a function invocation. Both repairs
are checked and executed independently. No expression-statement syntax, discarded
result admission, resolver search, record field or renderer validation is added.


## Incompatible function-reference types (#3848)

The existing failed `value_matches_type` guard in `plan_function_reference`
captures `FunctionReferenceTypeMismatch` / `call.function_reference_type_mismatch`
after reference resolution, supported-shape selection and callable mapping.
Source24 and the whole `fn-ref` primary are unchanged. The cause is captured
only when the existing expected key is already a callable type. Other value
roles keep their original generic or surrounding explanations; no callable
expectation is invented from the reference itself. Later conditional joins and
assignment comparisons retain their own existing failure boundaries.

Fresh cause-only expression/body transport and owned normalization discard
stale names, counts, types and declarations. No arbitrary first provider from a
structurally interned layout is used as provenance. The repair either aligns the
receiving function type or selects a matching function, with both paths checked
and executed. Malformed/unresolved/unsupported references, signature capability,
capacity, native callback adaptation and later call arity remain separate. No
new callable syntax, type admission, native proof or renderer lookup is added.


## Completed value-if function types (#3861)

The existing completed right-arm mismatch captures
`ControlBranchFunctionTypeMismatch` / `control.branch_function_type_mismatch`
only for two unequal already-known callable keys, after original left-arm
admission. Source24 and the right-arm primary remain unchanged. The cause does
not assert an enclosing expected signature, parameter counts or target/provider
provenance. Builtin, mixed, native, nominal and ownership joins retain their
existing paths; malformed or unresolved operands and later calls keep priority.

Fresh cause-only body transport and owned normalization clear stale semantic
facts. Both selected repair paths use matching function parameters/results and
retain distinct native results. No branch syntax, value admission, type feature,
resolver search or native compatibility proof is added.


## Remaining completed value-if result types (#3870)

The original completed right-arm rejection captures
`ControlBranchResultTypeMismatch` / `control.branch_result_type_mismatch`
only for two unequal nonzero type keys when no existing explanation applies.
Source24 and its exact right-arm primary are unchanged. The builtin two-type
facts and callable-signature explanation retain priority. Earlier operand and
left-arm admission errors, unvisited zero keys, and equal-type unavailable owners
retain their existing paths.

Fresh cause-only body transport and owned normalization discard stale names,
counts, type spellings and declaration evidence. Help asks for values of the
same type in both branches without inventing a conversion, enclosing expected
contract, native compatibility fact or declaration/provider provenance. The two
same-record repair selections retain distinct observable native results. No
syntax, type/value admission or ownership rule changes.


## Void calls in value-if arms (#3876)

The selected direct/indirect call result check captures
`ControlBranchCallValueRequired` / `control.branch_call_value_required`
only for canonical `void_type` and an exact retained then/else operand identity,
after existing result adapters decline. This is a call-result rejection before
arguments and the completed join. Zero marks unvisited rows, not void. Earlier
wording conflating these keys is corrected without changing the prior join fix.

Source24 and the whole-call primary remain unchanged. The void-result failure
continues to precede arguments and later-arm resolution; unresolved targets still
fail before their result is known. Non-arm and nested call results retain their
current paths. Fresh cause-only transport and owned normalization discard stale
names, signatures, counts and declaration evidence. Help offers a value-returning
call or a statement if for void calls. No syntax, type/value admission, ownership,
resolver lookup or native compatibility proof changes.


## Void calls in local initializers (#3882)

The selected direct/indirect call result fallback captures
`LocalBindingCallValueRequired` / `binding.call_value_required` only for canonical
`void_type`, an unchanged whole-call primary and the existing direct
`local_initializer` predicate for let/let-mut. Existing result adapters and the
value-if arm cause retain priority. The result rejection still precedes arguments;
unresolved targets fail before any result is known. Nested arguments, assignments
and other consumers retain their own paths.

Fresh cause-only body transport and owned normalization discard stale names,
signatures, counts, type spellings and declaration evidence. Help offers a
value-returning call or a statement call. No receiving type, target/provider
provenance, resolver lookup, syntax, type/value admission, ownership rule or native
compatibility proof is added. Both repair alternatives preserve native results.


## Remaining void call value contexts (#3901)

The existing failed direct/indirect call-result fallback captures
`CallValueRequired` / `call.value_required` only for canonical `void_type`
against a known nonzero, nonvoid expectation, with no earlier explanation and
an unchanged nonempty call primary. Existing result adapters and the owned
value-if arm and local-initializer causes retain priority. A receiving type,
argument ordinal, signature, target and declaration are not inferred.

Source24, original intervals and result-before-argument ordering are unchanged.
Unresolved targets, enclosing arity failures and standalone void calls retain
their existing paths. Fresh cause-only transport and owned normalization discard
stale facts. Help offers a value-returning call or a statement call when only its
effect is needed. No syntax, type/value admission, ownership, resolver search or
native bridge compatibility validation is added.


## DiagnosticReason writer dispatch (#2672)

The four existing reason matches now own their previously disjoint wildcard
classifications directly. The original source, configuration, argv, declaration
and other family writers still render the same captured arguments. No reason
ordinal, predicate definition, normalizer or stateful captured-context sequence
changes. The audited baseline has 274 alternatives and 163 former tests covering
243 additional case arms.

The reason writer retains its unchanged offset for None, InvalidIntegerSpelling
and IntegerLiteralOutOfRange. Move-evidence and Boolean-operator help guards stay
inside their corresponding arms, with the original no-help fallback. The shared
packet fixture checks nonzero offsets, prior failures, untouched bytes, absent
labels, and both false and true help guards. Existing exact JSON/human fixtures
retain messages, reasons, source intervals and related labels.

Equivalent release products and repeated early, late and fallback CLI cases
provide byte-identity and code-size evidence. No speedup is assumed. This is only
the DiagnosticReason slice of #2672; the other closed domains remain open.


## Output completion at normal returns (#3943)

The existing ordered implicit/explicit return guards capture
`OutputInitializationRequired` / `output.initialization_required` only after
`outputs_written` rejects their current flow. Required outputs must retain
complete exact payloads; optional outputs owe the same obligation when present.
Unreachable exits retain their vacuous success. Earlier checked, evaluation,
lender, type and ownership failures retain their original ordering.

Fresh cause-only transport preserves Source24 and the existing body/return span.
Owned normalization clears unrelated names, counts, types and declaration
evidence. The repair explains complete assignments before returning and optional
presence. No particular missing output, lender, type or declaration is inferred;
no syntax, flow rule, resolver search or native compatibility proof is added.


## Output reads need initialized values (#3963)

The existing required-output-formal and checked optional-output-payload read
rejections retain `OutputReadValueUnavailable` / `output.read_value_unavailable`
only when their original result is unknown. Source24, original read intervals,
conditions and preceding operand/access/loan/presence/type/ownership order remain
unchanged. Known-absent trapping unwraps retain no normal successor.

Fresh cause-only transport and owned normalization discard unrelated evidence.
The repair requires complete values on paths reaching the read, including optional
outputs when present. No particular missing write, formal name, type, declaration
or lender is inferred. Native positive-reader and unrelated unavailable-value
checks retain their own paths. No syntax, flow rule or bridge validation is added.

## Output values retain their declared source (#3979)

The existing post-shape `checked_source_loans` failure in output acceptance retains
`OutputLenderUnavailable` / `output.lender_unavailable`. The same typed acceptance
result carries that cause through formal storage, conditional alternatives and
call publication to the existing Source24 statement or call primary. Accepted
outcomes and uncaptured rejections remain distinct enum alternatives; generic
rejections retain `DiagnosticReason:None`.

The original payload, presence, destination, lifetime, access and publication
checks keep their order and state changes. Earlier failures and unrelated native
publication paths do not acquire a lender explanation. Fresh cause-only diagnostic
transport and owned normalization discard stale names, types and declarations.
The repair refers to the authored `from` clause without inventing a formal name,
an actual source, a declaration or a new lifetime rule.
