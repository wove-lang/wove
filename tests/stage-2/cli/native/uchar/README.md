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
`uchar.h` absent. C23 `mbrtoc8`/`c8rtomb` need separate member/profile coverage.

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
