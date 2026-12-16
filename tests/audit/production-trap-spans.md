<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Production helper runtime locations

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). The
`unsigned_arrays/cases.tsv` case “bounded compiler copy checks its unsigned end
before accessing storage” imports production `vendor/wove-lib/bytes/bytes.wove`.
A spelling cleanup shortened the checked conversion, requiring #2091 to repair
its exact end coordinate. The runtime contract is the conversion trap before
storage access, with a meaningful location in the public `bytes_copy`
function. Its private binding names and absolute production offsets are not
fixture contracts.

Only this case uses `native-trap-in`: an authored file ID, public function name,
and exact runtime message. Reuse the existing SourceProbe `--semantic-tree`
transport and its child/spelling helpers to find exactly one module-level
function declaration. Missing or duplicate declarations fail before graph
emission or native work. No source grammar, private-binding selector, expression
recognizer, generated-C inspection, or new query framework is introduced.

The native result still requires exit 1, empty stdout, and exactly one complete
stderr line with file 1, the integer-conversion message, and its final newline.
The reported byte span must be nonempty and wholly inside the selected
function's parser-owned bounds. The function's location is the authority only
for this production helper; its exact inner expression coordinates are no
longer asserted here.

The fixture still supplies a one-byte source and destination with a maximum
u32 offset. The wide sum cannot narrow to u32 before the copy loop. The ordinary
native execution remains the integer-conversion trap; an array-access trap,
continuation output, or successful return fails. No separate destination-state
snapshot after process termination is claimed. Source inputs, graph budget,
probe coordinates, native flags, and all other case assertions are unchanged.

A metadata audit of 34 manifests finds 52 literal native-trap rows before this
change and 179 additional native-output diagnostic span occurrences. Exactly
one span points to production source. The other 230 span occurrences belong to
authored fixtures, including imported test providers that check defining-file
routing and exact operator/operand spans. Preserve those literals. A complete
parsed comparison of 570 cases changes only this one native stderr oracle;
this comparison does not execute those cases. All 51 other native-trap rows
retain their exact diagnostics.

Qualification reuses the ordinary successful repaired unsigned-arrays,
integer-conversions, and receivers Make gates from #2091 as the baseline. The
focused revised case passes with exactly one Wove-tree query, one graph
emission, one native compile, and one native execution. Native stderr is still
`file 1 bytes [574,613): runtime error: integer conversion out of range`.
The new query adds no Clang work to the case.

Eleven retained-result controls reject wrong file, message, status, stdout,
stderr framing, empty/reversed/outside spans, and a changed literal fixture
span. Real Wove-tree controls verify unrelated UTF-8 prefix movement and private
binding renaming, and reject missing/duplicate public declarations before
emission/native work. The prefix control checks tree bounds and a shifted
retained result; it is not another native execution of edited source. Existing
graph consumer controls also pass. These controls require no additional Clang
or native program launches.

Use the existing ordinary SourceProbe, SHA-256
`8b7e05738541c1fe1de071e5a96f3d4f35bc10ec611aa2a1329ef77be194d330`,
and runtime object
`8be782ffce77ccd12d826b7cefceeebf4b963ca117214da351a17977f342b494`.
Their actual producer source is `0055fc8c2089f29e558f481f9dada2f606050749`;
its complete tree/modes equal actual `2b547ec8027e28be55177cf858d064c83f2c22dc`.
The #2091 landing changes one external expectation only. The compiler's recorded
literal version is `wovec 0.0.261205.1204-0055fc8`; no embedded helper version is
claimed. No compiler/helper/runtime build or whole native campaign is repeated.
