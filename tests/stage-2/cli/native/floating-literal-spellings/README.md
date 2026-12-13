<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Floating literal spelling diagnostics

Part of #3116 under #826. Exact JSON/human check/format snapshots protect only
the existing float_literal_shape failure with positive original builtin evidence.
Typed forms retain the operand span; suffixed forms retain the complete Atom span.
Runtime and module constant routes share the checked spelling guard. No source
reclassification, grammar, value/range inference or native compatibility proof
is introduced.

Earlier arity, Boolean, non-Atom, radix, integer, expected-type and metadata
failures remain distinct. Operation, break and continue namespaces cannot become
floating types through numeric tag collisions. Existing integer control-float
and Numeric floating-spelling snapshots adopt only the intentional cause; graph
exponent controls retain their original Source25/spans. The existing floats graph
suite supplies native accepted spelling, runtime/static and rounding positives.

Failed format preserves all selected bytes, open descriptors, identities, modes
and modification times, prior output and absence of temporary publication. The
shared owned packet protects exact output, source/path overwrite, honest missing
source, stale fact clearing and foreign/warning packets.
