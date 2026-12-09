<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Nullable native operands after a declared-from call

The positive fixture calls an existing nullable native array function with a nested ordinary declared-from shared view, then passes explicit null followed by a view of an independent owner. A second runtime order calls the nullable form before and after the nested helper. Literal null and native NULL both participate. The native result checks source bytes and exact pointer identity; caller-supplied native output records call order, and the Wove helper's counter proves exactly one evaluation. The original owner remains writable after the non-retaining native call completes.

The negative fixtures preserve a genuine same-call shared/exclusive overlap and a named returned view's lifetime across a separate nullable call. They require the original Source24 ownership reasons and exact authored primary spans; the overlap also checks the earlier lending span.

A checked native null has no Wove value or storage loan. Ordered provenance completion must not publish it as an unknown retained temporary. It must leave actual outer temporaries, named loans and call-result provenance intact.
