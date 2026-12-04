<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Public borrowed descriptor controls

`cases.tsv` uses the common native CLI runner. Positive cases execute with live
backing resources. Lifetime violations are checked only; no dangling descriptor
is dereferenced. Each negative declares its exact code, file and half-open byte
span in the external manifest.

The project header exposes a counted heap Owner, optional factory, synchronous
consumer, paired consumer, exclusive update and consuming drop. `helpers.wove`
adds direct descriptor and optional forwarding, a later paired Owner formal and
an explicit-none branch. Controls distinguish lexical scope from last use,
canonical owner paths from spelling or native bits, and runtime absence from
owner-free explicit none. Incoming-formal and unpaired-actual cases exercise
checks that cannot depend on native extent guards or a local copy.

`carriers.h` retains a high unsigned 128-bit bit, a negative signed value, and
qualified 64-bit and 8-bit values. Its consumers return 42 only for exact bits.
The wide, signed, and qualified cases check the exact selected Wove Descriptor
identity and return provenance. The native Owner access projection remains
explicitly unavailable. An emission-fact query retains the actual checked
function identity and its prepared C symbol; Clang then checks that helper's
exact native function type against the retained translation unit under the
original C17 feature context. The selected row must be unique in the complete
expected function list. Existing high-bit, negative-carrier, qualified-storage,
and single-evaluation behavior remains required, without reading emitted C.
The small-qualified retained-C assertion remains a separate migration case.
`locale.wove` is an explicit test bridge for a real Locale; it does not activate
a bundled descriptor provider.

The absent-unwrap case intentionally executes the ordinary optional failure
policy and checks its exact source span. It contains no live Owner allocation.
Other unsupported paths cover malformed source contracts, mutable/consumed
origins, logical type mismatches, native optional arguments, storage, generic
substitutions, indirect function values, workers, exports, construction and
numeric or byte operations.

Supported unpaired incoming descriptor and optional parameters use
`ownership.possible_loan_conflict`: the checker knows their loan is live but
cannot identify an exact Owner relationship. Imported-helper JSON and human
cases retain the actual parameter and loan spans without claiming a particular
source was borrowed. Proved origins retain ordinary named or operand reasons;
unknown normalization is still rejected at the existing provenance obligation.

The imported locale cases retain one canonical Class across defining, forwarded,
renamed and consumer-only bridge scopes. C11/C17/C23 sanitizer runs check real
locale descriptors; mismatch, owner move, escape, nullable input, optional payload
and forged values keep their original source checks. Private prerequisite links
are resolved in the defining provider before consumer type checking.
The native include-order control requires each authored header to follow its
own prerequisite and precede the next header's prerequisite. A malformed
imported owner is diagnosed at its defining declaration, and missing/absent
runtime controls fail before an invalid descriptor reaches libc.
