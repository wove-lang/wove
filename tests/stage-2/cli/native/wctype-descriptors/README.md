<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Explicit-locale classification descriptors

Linux bundled `<wctype.h>`, Darwin bundled `<xlocale.h>` and the project bridge
use the canonical Class from `<wctype.h>` and the same owned Locale,
optional-result and paired-owner consumer contracts. The project bridge imports
Class instead of redeclaring it, just as `<xlocale.h>` does.

Each of the twelve standard classes is checked over ASCII and WEOF against
an independent native producer/consumer. Helpers retain descriptor provenance
through lookup, unwrap, copy, forward and consumption. Unknown names become
none; missing locales, embedded NUL and absent unwrap have runtime controls.
Each positive program also produces through the bundled bridge and consumes
through the project bridge, then reverses those origins using the same Class.
Source rejection cases cover mismatched owners, moving a borrowed owner,
escaping a local owner, optional/integer/forged descriptors, null locale and
wrong input type. No invalid descriptor reaches libc.

The explicit C11/C17/C23 matrix retains strict warnings, O3 and ASan/UBSan,
ISO/POSIX/X/Open/extensions and older/default-source profiles. Hidden Linux
locale types retain original Clang failures. There are no native header text
queries, declaration-availability queries or generated-C spelling assertions.
Linux object checks and actual Linux runtime execution are separate evidence.

Run `make test-native-wctype-descriptors` with the final compiler.
