<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

These cases protect the public invariant report and authored source spans.
Exact immutable module strings, including selected imported aliases, supply
their decoded byte count to min-len and max-len. Empty strings, multibyte UTF-8,
Unicode escapes, embedded NUL and doubled raw backticks distinguish decoded
bytes from source width, character count and C-string length. The fixed-array
field retains its existing two verified bounds.

The violated case checks both the direct five-byte/max-two regression and an
imported five-byte/min-six failure. Each diagnostic names its actual field
initializer. The imported case separately rejects the selected five-byte value
against max-two. An ordinary build of the violated source still returns 42;
this checker proof adds no build-time or runtime enforcement outside check.

The unknown case gives separate bounds to an unsized formal, an immutable local
alias, a mutable dynamic allocation and a function result. The local and formal
names shadow a module literal, so spelling alone cannot grant an origin proof.
All four remain unchecked without following local dataflow or evaluating calls.
