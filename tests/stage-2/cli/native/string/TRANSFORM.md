<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Collation transformation

`transform.wove` uses the bundled
`strxfrm` declarations. Independent C calls supply native required lengths and
complete reference bytes. The Wove fixture asserts those values in the C
collation locale, using the existing global `strcoll` locale setup as a control.

Empty and ordinary strings cover capacities zero, one, smaller than the
required key, exactly the required length, and large enough for its terminator.
Only a result smaller than capacity permits reading output bytes. The fixture
checks a sentinel outside the supplied count without reading truncated bytes.
Each executable also checks an excessive count, a native `SIZE_MAX` count, and
embedded NUL rejection at zero capacity. Separate source cases retain move and
overlapping loan diagnostics, including at a zero native count.

These profile cases run together with the existing string controls under
ASan/UBSan in the C17 extensions profile. Native counts
and results retain `size_t`. Checked conversion of an already verified small
test result supplies the Wove loop bound.
