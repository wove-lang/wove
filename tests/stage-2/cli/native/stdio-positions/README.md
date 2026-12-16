<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Opaque native stream positions

Position64 follows the existing Position c-type contract and preserves the
complete native fpos64_t object. It is not an off64_t alias or an interpreted
integer. A one-element typed array supplies writable output storage; allocation
does not make it a saved position. Restore is called only after successful
capture on the same live stream, and failed output is never read or restored.

The bundled C17 fixtures compare ordinary and explicit 64-bit capture
and restoration, status/errno, EOF clearing, discarded pushed-back input and
the subsequent byte. The tests never inspect opaque bytes or compare padding.
Normal and early paths retain canonical File cleanup.

The failure fixture starts with a private pipe-backed File. A failing getter
must preserve native status/errno and stream indicators, leave its unread byte
usable, and close both native descriptors on return. No backing descriptor is
replaced. No deterministic setter failure is forced: this harness cannot first
capture a valid position on a pipe, and it never substitutes cross-stream or
fabricated position data. Strict ISO controls contain only ISO stdio helpers;
POSIX pipe/descriptor helpers have a separate compile guard.

The existing representation rejects default construction in Wove. Numeric
conversion passes Wove check but Clang rejects it for the native GNU position
objects during build. These tests do not promise stronger static provenance:
successful capture and association with the original stream are native caller
obligations. Ordinary Position is unchanged.

The strict ISO run exercises ordinary positions. Linux also runs ordinary
capture with `_FILE_OFFSET_BITS=64` and checks that this alone leaves the
explicit position type hidden. With `_LARGEFILE64_SOURCE`, Clang selects
the explicit operations where available. Darwin checks the missing bindings.
