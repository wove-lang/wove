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
`uchar.h` absent. Decoders remain disabled pending indexed output/source-cursor
composition in #3193; their source maxima must not become source-view minima.
C23 `mbrtoc8`/`c8rtomb` need separate member/profile coverage.
