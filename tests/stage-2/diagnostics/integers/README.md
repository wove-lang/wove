<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Integer literal diagnostics

Issue [#1384](https://github.com/wove-lang/wove/issues/1384) explains only
identified exact integer-literal checks. The existing Source 25 code, original
file/byte span, rejection order and accepted language remain unchanged.

The validator retains `-1` for malformed spelling and `-2` for a complete
spelling outside the exact type's range. It checks all remaining digits and
separators after a magnitude exceeds its bound: `999999_` is malformed rather
than an asserted parsed value. Decimal, case-insensitive hexadecimal/binary
prefixes and existing single separators retain their rules. Unsigned decimal
negative zero remains valid; a prefixed unsigned literal rejects any minus.

| Captured reason | Public reason | Owned fields |
| --- | --- | --- |
| 28, invalid integer spelling | `literal.invalid_integer_spelling` | `required_type` |
| 29, complete value outside its exact type | `literal.integer_out_of_range` | `required_type`, `minimum`, `maximum` |

Bounds are exact decimal strings, including signed minima and 128/256-bit
values. The parser and packet preparer share the same static decimal table.
No magnitude is narrowed through a host integer or invented when parsing
fails. Human messages state the same type and failed requirement. Renderers
consume prepared fields without parsing source, querying types, or proposing
casts, truncation or wrapping repairs.

`plan_integer_value` captures the canonical integer name for ordinary,
explicit/suffixed, match-pattern and module literals. Computed i32 bindings
retain identified literal failures through the existing constant/preparation
results; arithmetic error 88 and shape error 23 remain separate. Earlier
move/type/lexical checks, unknown suffixes, character/float payloads, and
unrelated C macro/extent checks retain their contracts. Generic argument
transport through `SpecializationKey` is covered by the
[generic contracts](../generic-integers/README.md) from
[#1387](https://github.com/wove-lang/wove/issues/1387); this suite's existing
generic case now asserts its exact i32 facts and formal declaration. Some
empty or unknown suffixed atoms reject
before an exact integer type is selected and remain generic.

The public manifest contains 376 cases built from 176 independently frozen
programs: 95 selected failures and 81 unchanged/valid controls in both output
modes, selected cc/bin publication checks, and eight native programs returning
42. These include narrow and wider supported bounds, actual unsupported
256-bit capability outcomes, malformed digits/separators, very long rejected
atoms, shared computed bindings, and provider UTF-8/CRLF positions. The
capability controls do not claim unavailable target execution.

Twelve graph cases assert original file/byte/line coordinates and the captured
canonical type, including a provider with Unicode and physical CRLF. Two
cases cover arithmetic without integer facts and a generic specialization with
its defining declaration. The packet
utility overwrites and releases its source/path buffers before both renderers;
it covers all twelve integer types, malformed/missing type facts, exact/short
JSON capacity, and fifteen parser controls. Its 256-bit packet cases serialize
static bounds without performing 256-bit arithmetic.

The consumer audit found 37 existing JSON assertions across six manifests.
Twenty-one identified literal assertions and two paired human rows adopt the
new facts; sixteen overlapping code-25 assertions remain unchanged. All 229
parseable JSON/JSONC files were inspected, with no structured Source 25
records to adopt; five malformed-input fixtures remain untouched. Existing
numeric source/graph streams keep their established protocol. The optional
probe adds `integer_type` only for reasons 28/29.

Representation costs are explicit: `EntryRead` and `DiagnosticContext` each
add one u32 canonical name; `GenericConstant` and `ConstantResult` each add one
u32 reason; `GraphSignatures` adds two u32 fields; `DiagnosticDescription` adds
two text ranges. Containing records inherit these costs. No constant-cache or
scanner token record grows here. Packet bounds use the existing bounded-text
allowance. Successful plain decimal validation keeps its fast path; rejected
magnitudes may scan farther to establish complete spelling validity.

Issue [#2755](https://github.com/wove-lang/wove/issues/2755) also explains the
existing empty prefixed-digit rejection when its already isolated suffix is an
exact built-in integer. `0xi32`, `0bi32` and the supported `0xu32.inc` receiver
retain Source 25 and their whole original atom, with reason 28 and the existing
type/spelling rule. This rejection still precedes expected-type compatibility;
an earlier unresolved value still wins. No validator is run again, and no
renderer parses a suffix. Unknown, floating and absent suffixes stay generic;
nonempty invalid digit spellings and native aliases keep their separate paths.

The twenty-row `empty-radix-diagnostics.tsv` manifest keeps both exact renderers
for five explained rejections and four unchanged precedence/fallback controls.
It covers uppercase prefixes, signed/unsigned spelling, an optional i256 type
without claiming native capability, an imported alias with physical UTF-8/CRLF
coordinates, and two native repairs returning 42 with signed minima, separators
and unsigned decimal negative zero. Existing packet ownership/capacity/parser
controls remain unchanged. The consumer audit adopts only five JSON and two
human expectations; all fifty existing Source 25 graph frames remain exact.
