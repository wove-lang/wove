<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The fixed-prototype project declarations pair `c-ext-array output count` with
`c-ext-nullable-when-zero output count`. Both metadata orders and exact repeats
are exercised. The normal aggregate checks literal/native/dynamic zero, selected
native NULL, once-only source order, unchanged signed/unsigned/native counts,
present zero/positive counts, exact storage, suffix protection and empty storage
without assuming an empty allocation's physical pointer.

Ten labeled runs reuse that executable in separate processes. Negative/positive
signed, high/max unsigned, max native, literal and native-constant nonzero
counts reject an absent array after later argument effects and before the
benign target. Present short/negative counts retain their original bounds traps.
The final run gives a checked string an embedded NUL: the conditional guard must
win before string adaptation scratch. Every target defines all NULL/count pairs
without dereferencing invalid storage, so a missing guard cannot cause native UB.

Declaration controls reject malformed relations, missing/different bounds,
literal/selected-constant conditions, reference/in-out/noninteger counts,
conflicting null policies, macros and variadics. Value controls retain element,
permission and overlapping-loan diagnostics even at count zero. Null is not an
integer count. Existing nullable-array lender controls remain separate and run
unchanged against the feature compiler; no borrowed-result transport is added.

The POSIX project query uses real `confstr` and `wcsxfrm` declarations. Only
documented valid pairs reach libc: null/zero sizing, positive exact/truncated
`confstr`, and null/zero, present/zero and sufficient `wcsxfrm` output. It compares
native-width results, errno and defined output with independent C calls, retains
canonical `Char`, `WChar` and `Size`, and checks suffix storage. It uses the
process's initial C locale and performs no locale mutation. Bundled provider
activation is separate from this compiler slice. The `confstr` fixture avoids
the unspecified present-buffer/zero-size case.

The existing host-gated `int128/supported.tsv` additionally checks signed and
unsigned nonzero counts with zero low 64 bits, plus accepted zero, under native
ASan/UBSan. Unsupported targets retain the original gate. SourceProbe's numbered
literal-array replay separately excludes the new mode even with synthetic absent
null-adaptation metadata. No test inspects generated source or parses C headers.
