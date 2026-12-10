<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Readonly callback source relationships

These unrelated native fixtures preserve every raw data/key/count/width/callback operand. The source roles are explicit trusted bridge promises; neither tests nor compiler inspect C implementation text to infer a relationship.

Native strict C17/O3/ASan/UBSan observations protect concrete and generic element identities, integer subviews and native-double whole views, original backing addresses, reverse and same-address readonly inputs, unchanged surrounding storage and mutation after the whole native call. A distinct eight-byte key and four-byte element keep K independent from T. Nested callbacks and joined native-thread entry exercise only the shown readonly/native receiver operations and completion before outer return; they do not establish arbitrary callback thread safety or same-thread affinity. The native worker uses its own ordinary joined call arguments; the compiler adds no frame, TLS, hidden userdata or parent-grant transport.

One generic binary checks logical subview bounds before C, wrong/negative/high-word widths, and the explicit zero-count/no-access exception. A 128-bit native width has matching low sizeof bits and a high bit above size_t, so narrowing cannot pass unnoticed. Without the explicit zero promise, width equality remains unconditional even at zero count. The reference-count control observes the original pointer and native post-call mutation, including a zero-input snapshot. Defensive native statuses refuse incorrect widths before object access even if a compiler regression bypasses the intended check.

Focused static cases retain status, empty stdout, diagnostic count/code/framing and exact authored primary spans for canonical source identity, source roles/arity/names, missing or duplicate size/source clauses, malformed zero promises and width types. Retained/worker and nullable-reference-count failures keep existing closed authority. Existing owning native-array and callback suites retain the broader category/ABI/storage/escape boundaries.

No raw byte view, mutable callback reference, result projection, collection provider, runtime-selected receiver or new ownership category is introduced.

Native-double subview admission is a separately reproduced existing limitation ([#2849](https://github.com/wove-lang/wove/issues/2849)): the genuine parent and this compiler both reject the same mutable Real subview while their whole-view controls run42. The double control here uses the existing whole-view form; this slice does not change subview eligibility.
