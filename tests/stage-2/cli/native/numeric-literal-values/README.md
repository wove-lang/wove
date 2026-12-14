<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numeric literal value form diagnostics

Part of #3109 under #826. Exact JSON/human check/format snapshots protect only
the original numeric non-Atom guard after its accepted Character exceptions,
with positive canonical numeric BuiltinType proof from the original lookup.
Runtime strings, compounds and unsupported Character contexts, plus static
integer/floating string magnitudes, retain Source25 and original operand spans.
No magnitude evaluation, callee resolution, type/count guess or conversion is
introduced. The accepted i32/u8 Character paths still return their actual values.

Earlier arity, Boolean, metadata and expected-type checks stay distinct. Integer
spelling and floating bad Atoms, direct local Strings and embed retain their
failures. Invalid Boolean module literals reach the ordinary Boolean-word guard
after static scalar admission. Break and continue with non-Atom operands
still reach generic Source25 at the same frontier: neither statement tags nor
source kind alone supply numeric namespace proof.

Failed format preserves all selected bytes, open descriptors, identities, modes
and modification times, plus prior output and absence of temporary publication.
A native counterpart checks accepted Character values and runtime/static integer
and floating forms and returns 42. The shared owned literal packet tests exact
output, source/path overwrite, honest missing source, stale fact clearing and
foreign/warning packets. Only two older magnitude rows adopt this cause with
original codes/spans; their other contracts remain exact.
