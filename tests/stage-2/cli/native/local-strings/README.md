<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Local String initializer diagnostics

Part of #3080 under #826. Exact JSON/human check/format snapshots protect only
the original failed Source24 admission with a String node directly initializing
a let or let-mut statement. Unused, mutable, raw and pre-native-call examples
retain the original literal spans. There is no inferred string type or native
consumer restriction.

Lexical escapes, local names and cfg metadata retain their earlier failures.
Return values, direct native arguments, nested match values, assignments and
ordinary malformed literals remain outside this cause. Existing static-cstr
native fixtures separately protect valid direct native literals. Module byte
strings and local explicit shared aliases still check, format, build and print
42 through printf; the help describes their shared static storage conditionally.

Failed format preserves all selected input bytes, open descriptors, identities,
modes and modification times, plus prior output and absence of temporary
publication. The shared packet fixture checks source/path ownership after
destructive overwrite, honest unavailable-source output, stale fact clearing,
and namespace/location/span boundaries without scanner projection.
