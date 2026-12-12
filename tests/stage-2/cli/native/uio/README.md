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

The readv runtime case uses a growable native Iovec array pointing into two
independent mutable buffers. One cursor comes from a genuine constructor helper;
nonzero pointer offsets, both buffer contents and the changed file position prove
the original scatter contract. Negative, excessive and zero counts retain direct
native result/errno controls. The preadv case uses a fixed native array and a
nonzero original offset, checks both independent buffers, and proves that the
file position remains unchanged. Each runtime case is gated by Clang on its own
complete native declarations and observation prerequisites under the original
profile; unavailable contexts retain explicit skips.

All four APIs share one canonical Iovec and IovecBase. Descriptor metadata stays
shared; writable components require current genuine mutable acquisitions and a
complete call-wide occurrence proof. Native pointee/length validity remains the
caller's obligation, without sidecars, narrowed descriptors or replacement calls.

The v2 cases retain every original count, offset and flag bit for actual Linux
`preadv2` and `pwritev2`. Zero-flag controls distinguish explicit offsets from
minus-one current-position updates. Native NOWAIT and APPEND calls compare the
complete result, errno, bytes and position with direct native calls on equivalent
fixture-owned state; unsupported filesystem flags keep their native outcome.
Original header profiles control optional declarations and flags, with explicit native-unavailable skips on other contexts. Authored Wove
declaration checks remain distinct from Clang availability and native execution.
C11, C17 and C23 execution
membership is recorded separately from unavailable coverage.
