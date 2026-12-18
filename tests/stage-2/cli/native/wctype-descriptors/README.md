<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Classification and transformation descriptors

Both origins also exercise ordinary ambient lookups in C17. A missing class
returns none. Repeated classification survives transformation and a preserving
call. A possible locale change on one branch invalidates the descriptor
before the next reader. Explicit close, implicit field cleanup on a loop
exit and replacement of a live owner or array element invalidate the
lookup. These
rejection fixtures only check source. A still-live owner and cleanup on a
returning branch leave the continuing path usable.

Linux bundled `<wctype.h>`, Darwin bundled `<xlocale.h>` and the project bridge
use the canonical Class from `<wctype.h>` and the same owned Locale,
optional-result and paired-owner consumer contracts. The project bridge imports
Class instead of redeclaring it, just as `<xlocale.h>` does.

Transform similarly retains exact native `wctrans_t` and the same Locale loan.
The transformation program compares `tolower` and `toupper` over ASCII 0..127
and WEOF against native lookup/conversion. A separate Wove helper module
forwards descriptors and produces/consumes through both bridge origins in both
directions. The selected origin also performs the complete input matrix;
774 native comparisons run per positive program. Unknown properties return none.
Sanitized extension-profile runs reuse the executable for missing Locale,
embedded NUL and absent unwrap. Type/lifetime misuse remains check-only.

The C Locale can have static native backing; this is source lifetime enforcement,
not an observed dynamically freed locale or UAF. An authored pointer-carrier
screening fixture is separate evidence and cannot substitute for actual Linux
API, visibility and runtime coverage in this registered header group.

Each of the twelve standard classes is checked over ASCII and WEOF against
an independent native producer/consumer. Helpers retain descriptor provenance
through lookup, unwrap, copy, forward and consumption. Unknown names become
none; missing locales, embedded NUL and absent unwrap have runtime controls.
Each positive program also produces through the bundled bridge and consumes
through the project bridge, then reverses those origins using the same Class.
Source rejection cases cover mismatched owners, moving a borrowed owner,
escaping a local owner, optional/integer/forged descriptors, mismatched default locale and
wrong input type. No invalid descriptor reaches libc.

The explicit C11/C17/C23 matrix retains strict warnings, O3 and ASan/UBSan,
ISO/POSIX/X/Open/extensions and older/default-source profiles. Hidden Linux
locale types retain original Clang failures. There are no native header text
queries, declaration-availability queries or generated-C spelling assertions.
Linux object checks and actual Linux runtime execution are separate evidence.

Run `make test-native-wctype-descriptors` with the final compiler.
