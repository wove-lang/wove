<!-- Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0 -->

The stock native header matrix checks equivalent bundled and project providers
under the original C dialect and feature profiles, using four numbered shards.
Strict O3 builds run with AddressSanitizer and UndefinedBehaviorSanitizer.

Runtime execution requires the selected native `IOV_MAX` and the fixture's
actual `fileno`/`pread` observation declarations. Positioned execution also
requires native `pwritev` and `lseek`. The existing Clang declaration probe
compiles the fixture availability headers under the original dialect/profile;
it never enables an extra feature macro or supplies a bound. Ineligible contexts
skip these runtime fixtures, without claiming that the raw native API is absent.
The provider signatures, original operands and all eligible runtime checks remain
unchanged. Linux ISO profiles do not expose these complete prerequisites.

The real writev call consumes two native Iovec descriptors sharing original
byte backing. File bytes prove native stride, field values and duplicate shared
lenders. Native C calls compare the complete result and errno for negative,
over-limit and zero counts; the zero-count contract deliberately accepts the
host's own result. No count, pointer or native error is synthesized.

Where the selected native header declares pwritev, a fixed native descriptor
array writes at a nonzero caller-supplied offset. File contents and the unchanged
current file position protect the full positioned contract, and an independent
native call checks invalid-count result and errno. Native alias imports retain
their defining header identities, including the read and seek observation types.

These declarations promise shared readonly access and lifetime only. Native
pointee/length validity remains the caller's obligation. Mutable scatter APIs
remain recorded gaps, without narrowed descriptors or replacement calls.
