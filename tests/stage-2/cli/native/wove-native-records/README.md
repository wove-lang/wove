<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native record helper contracts

The main and order cases check the selected Wove signatures and references of
`change`, `forward`, and `read` through `facts.jsonc`. The signatures distinguish
mutable and shared references to the provider's exact `State` declaration. The
reference checks retain definition identity and each helper's exact direct-call
targets, source spans, and caller identity. Unused generic templates leave the
overall query partial; selected signatures and bodies must still be checked,
with no missing native facts or semantic diagnostics.

The original C11, C17, and C23 builds retain strict warnings, O3, ASan, UBSan,
publication checks, and exit 42. The native fixture checks complete aligned
object identity and hidden storage, mutable/const pointer qualifiers at native
calls, the full-width count alias, field access, and evaluation order. These
checks exercise actual native compilation and behavior without depending on
generated function names or reading emitted C.

The generic-type control passes the complete native `State` as a type argument
to `generic_change`, retaining the exact mutable native object through the
existing helpers. Its strict O3/ASan/UBSan run checks native field values, full
object identity and hidden storage through the original `fixture_check` oracle.
