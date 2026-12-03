<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Explicit-locale classification descriptors

Linux bundled `<wctype.h>` and the project bridge use the same owned Locale,
optional Class result and paired-owner consumer contracts. Darwin exercises
the project bridge only: the canonical cross-header dependency needed by its
bundled `<xlocale.h>` activation is tracked separately in #1789.

Each of the twelve standard classes is checked over ASCII and WEOF against
an independent native producer/consumer. Helpers retain descriptor provenance
through lookup, unwrap, copy, forward and consumption. Unknown names become
none; missing locales, embedded NUL and absent unwrap have runtime controls.
Source rejection cases cover mismatched owners, moving a borrowed owner,
escaping a local owner, optional/integer/forged descriptors, null locale and
wrong input type. No invalid descriptor reaches libc.

The explicit C11/C17/C23 matrix retains strict warnings, O3 and ASan/UBSan,
ISO/POSIX/X/Open/extensions and older/default-source profiles. Hidden Linux
locale types retain original Clang failures. There are no native header text
queries, declaration-availability queries or generated-C spelling assertions.
Linux object checks and actual Linux runtime execution are separate evidence.

Run `make test-native-wctype-descriptors` with the final compiler.
