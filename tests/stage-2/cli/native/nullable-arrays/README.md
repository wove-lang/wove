<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Explicit null skips only its own typed-array capacity check. The aggregate observes original signed counts, once-only source order, native constant identity, formal precedence, in-out count storage, exact/larger buffers and shared loans. Present empty/short views must trap before an observable native call. Unmarked null, missing count storage, wrong elements, read-only mutation and overlapping exclusive loans remain rejected. Mutable C strings retain their separate input-null boundary; only typed array contracts gain this capability.

The existing caller-backed record fixture checks a nullable record formal with a concrete required return source, rejects its absent source, and preserves the existing absent scratch rejection. These use the original record contract and native fixture; they introduce no nullable borrowed result transport.
