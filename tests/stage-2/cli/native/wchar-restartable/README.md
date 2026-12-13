<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Restartable native conversions

The complete original `mbsinit`, `mbrlen`, `mbrtowc` and `wcrtomb` calls use canonical native Char/WChar/Size and opaque `mbstate_t`. Ordinary native record construction initializes the real state; no destructor, wrapper layout or hidden operand is added.

Bundled and equivalent user declarations run the same C11/C17/C23 profile contexts with O3, strict warnings and ASan/UBSan. Independent native reference states compare original results, errno, guards and output through original fixed/owned indexed elements and named fields, including ASCII, NUL, reset with SIZE_MAX count, zero-count/incomplete and invalid input. Invalid states are replaced before reuse. UTF-8 is required, with partial continuation, independent copied/indexed states and real anonymous-state sequences. The anonymous oracle resets and replays after the Wove sequence, preserving hidden native state between actual calls. Locale setup reuses the multibyte group's owned test scope and restores locale/errno on normal and early exits.

Encoding compares original bytes, full native results, errno and the guard beyond the current live `MB_CUR_MAX`, imported through the ordinary declaring module in both providers. The same helper runs in C, UTF-8 and C again. ASCII, NUL, multibyte and invalid characters use independent explicit native states; invalid states are replaced before reuse. Null-output reset retains its ignored character argument. Anonymous encoding finishes before a separate native reset/replay.

Original `mbrlen` and `mbrtowc` source operands are canonical `ConstCharCursor`
values over the original backing. Their complete native Size count is a maximum,
without a full-count source-view minimum. The caller keeps input readable until
the next complete character or that maximum. Actual one-element ASCII/NUL backing
with count two and SIZE_MAX is compared with native calls under the same strict
optimized sanitizers. Logical empty views over real storage keep present count-zero
input distinct from typed-null reset.

Exact negative controls retain writable state/output, canonical nominal identity,
same-operation alias conflicts and named source write/retirement restrictions.
The encoding short-buffer case uses one byte less than the actual UTF-8
`MB_CUR_MAX` with ASCII input, proving the declared bound is checked even when
that character would fit. The existing multibyte group's exit observer verifies
no native write occurred before the fatal output precondition.

The original four-operand `mbsrtowcs` and `wcsrtombs` calls use canonical const
Char/WChar cursors constructed directly from initialized original terminated
backing. The native oracle compares actual incoming and published source
pointers, complete guarded output, full Size results, errno and defined state
observations. Cases distinguish a present zero-count destination from a null
query with ignored SIZE_MAX, termination from an exact fit without room for NUL,
partial progress and continuation, UTF-8 byte/element counts, and invalid input.
Error states are replaced before reuse. Anonymous sequences finish their actual
terminator before independent native replay, preserving libc's hidden state
between actual calls. Cursor construction itself does not certify termination.

Focused new negatives keep exact authored operands and meaningful borrowing/type
reasons for source mutability/identity/default construction/null slot, output and
state access, and source/old-copy restrictions after native null publication.
Both output types retain a bounds-before-native-entry control with sufficient
physical backing, so bypassing the logical extent precondition would return42
rather than producing the expected fatal diagnostic.

The manifest now uses the runner's existing profile-only rows to exercise all
original negative/runtime controls as well as the separate optimized sanitizer
positive probes. Explicit positive variants previously bypassed those profile
rows. Genuine output-bound runtime byte anchors use exact provider-specific
copies of their staged source. The artificial full-count mbrlen input refusal
is replaced by the larger-count native positives above. All other flags, error
codes, reason checks and execution behavior are retained. The runner is unchanged.

The full-string output-bound controls use a native record containing the original
`A, NUL` byte/wide arrays. The fixture returns this record by value and lends its
actual array through an exclusive reference to that same caller-owned record.
This preserves genuine source identity and lifetime while avoiding an unrelated
heap source allocation when the intended fatal bounds check exits without lexical
unwinding. Original conversion calls, source-slot/state operands, physical output
capacity, logical short view, sanitizer flags and exact runtime assertions remain
unchanged. No native conversion wrapper or sanitizer suppression is involved.

Optional original `mbsnrtowcs` and `wcsnrtombs` preserve all five operands:
the actual initialized source slot, separate native input limit and output
capacity, original destination and optional state. The independent C oracle
compares full native results, errno, source advancement/null/no-write, guarded
output and defined state continuation. Finite matrices cover nonterminated
input, real zero-count backing, early NUL with a larger input limit, null-output
queries with ignored SIZE_MAX capacity, UTF-8 input boundaries and whole-character
output truncation, resumption, anonymous state and replacement after errors.
The source/state stopping pair is compared with the host's actual behavior;
no particular incomplete-character stopping offset is frozen.

Sanitized early-NUL over-view cases use an original eight-element owner through
a two-element view, preserving native pointer identity without a view-length
minimum. Separate strict optimized runs use actual two-element `A, NUL` backing
with finite limit eight and SIZE_MAX. This distinction is required because the
Darwin ASan interceptors reject SIZE_MAX and the byte-input interceptor checks
the entire finite input limit even when native conversion stops at the earlier
NUL. The same failures were reproduced with direct original C calls. All bounded
conversion, query, state, resume, error and output-bound cases retain ASan/UBSan.
No production count is capped, and native source readability remains the caller's
obligation. Exact static controls preserve slot initialization/type/access,
fifth-operand state access and original source lenders after query, advancement
or null publication. Short logical output with zero native input limit still
fails its independent declared output-capacity precondition before native entry.
