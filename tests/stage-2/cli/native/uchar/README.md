<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native code-unit encoding

The original typedef probes retain every existing Linux C11/C17/C23 and feature
profile, including the optional Char8 query. One additional executable per
provider/profile shares native header setup while independently exercising
`c16rtomb` and `c32rtomb`. Each encoder has its own caller/reference states and
runs in C, a required named UTF-8 locale, then C again. The common owned locale
fixture restores locale/errno and verifies all six scopes are released once.

Both encoders preserve the original code unit, output and optional canonical
`<wchar.h>` MbState. The live `MB_CUR_MAX` selects the exact accessible prefix
inside guarded original storage. Independent C calls compare specified output,
complete Size results, errno and semantic state continuation. Coverage includes
zero-byte leading units, supplementary sequences, pending-state copies,
anonymous sequences, null-output zero-character operations and invalid units.
A native C copy supplies the independent reference for a Wove state value copy.
Errors leave state/output unspecified where the native contract says so;
callers replace error states before independent conversion. No opaque padding
or private state representation is compared.

Static controls retain writable state/output and distinct native code-unit
identities with exact authored primaries and meaningful borrow/type diagnostics.
Concrete provider-specific output bounds controls use one byte less than the
current UTF-8 `MB_CUR_MAX`, with sufficient physical backing. Native exit
observers verify rejection before a native write. Native and fatal controls
retain O3, strict warnings, ASan and UBSan.

The provider remains Linux selected: the current Darwin frontend reports
`uchar.h` absent. Optional C23 UTF-8 conversions use the separate member/profile
coverage described below.

# Native code-unit decoding

A separate executable per provider/profile shares decoder setup for `mbrtoc16`
and `mbrtoc32`, retaining six independent C/UTF-8/C locale scopes. Each call
forwards the original const cursor, full Size maximum, canonical native output
element and MbState. Independent C calls compare results, errno, guards and
semantic continuation from copied valid states; opaque state padding is never
compared. Invalid input is followed by fresh caller state before reuse.

Real one-element ASCII and NUL backing accepts larger finite limits and
SIZE_MAX. Source readability through a complete character or the limit remains
the caller's obligation; no full-count source-view minimum, scan or staged
replacement is added. Controls distinguish NUL, incomplete input, zero-count
non-null backing, additional output with no input consumption, suppressed
output, typed-null source ignoring output/count and anonymous state. Partial
input copies continue independently, and consumed prefix storage is writable
while the separate state remains live.

The original indexed output is exercised using the generic checked-address
support from #3203. Exact static controls retain writable state/output and
nominal code-unit identity. Named source cursors continue to prevent backing
writes and retirement after a scalar native result. There are no artificial
short-source or decoder output-view bounds controls. Original encoder, typedef,
optional query and runtime bounds cases remain preserved.

# Native C23 UTF-8 code-unit conversion

`mbrtoc8` and `c8rtomb` retain their full original pointer/value/count/state
operands with canonical native Char8 and MbState. Each member selects its own
existing native availability gate under the unchanged standard/feature profiles;
C23 and GNU exposure follow the actual native header. Separate native replay
headers avoid requiring one optional function to test the other.

Each decoder/encoder executable owns C/UTF-8/C locale scopes. Native calls compare
specified outputs, guards, full Size results, errno and semantic state
continuations without reading state padding. The decoder tests real one-element
ASCII/NUL backing at counts two and SIZE_MAX, partial input and consumed-prefix
writes, copied partial and pending-output states, and every additional unit of
two-, three- and four-unit UTF-8 characters. The encoder tests prefix units with
no output, completing units, native live output bounds and copied pending states.
Both retain null/reset/anonymous operations and replace explicit error state
before independent reuse. Anonymous paths use valid continuations only.

Member-gated `check-present` cases preserve exact readonly output/state, nominal
code-unit and source-lender failures for both provider origins. Fatal encoder
controls use the unchanged native exit observer and one byte less than the live
UTF-8 output requirement, proving rejection before native entry. All existing
C16/C32 source, oracle, profile and case rows remain intact.
