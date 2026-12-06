<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Duplicate lexical local bindings

Under #826, reason 62 (`duplicate_local_binding`, public `binding.duplicate_local`)
explains the existing same-block Source33 rejection only when the earlier binding
is an ordinary `let` or `let-mut`. The original later-name primary and earlier-name
byte spans remain authoritative. The checker carries the already selected earlier
name; neither renderer resolves names or searches source.

JSON retains the explicit reason, earlier `binding` name/location and guidance.
Human output uses that same owned explanation and labels the earlier local.
The safe non-editing guidance is: `Use a different name for the new binding.`

Seven behavioral failures cover immutable/mutable locals, a repeated inner local
after valid shadowing, initializer-error precedence, generic specialization,
imported defining-file coordinates and CRLF with a UTF-8 prefix. Parameter,
iterator and payload conflicts retain generic Source33; outer shadowing and
sibling-block reuse both execute successfully. The native CLI manifest tests both
output modes for each rejection and runs the two accepted programs.

The existing diagnostic packet program also runs eight bounded owned-packet
scenarios: overwritten/released source and path buffers, plain Source33,
wrong-code fallback, foreign/later original evidence, unavailable snapshots,
warning and argv namespaces. Every scenario checks both complete renderings,
exact JSON output capacity and a one-byte-short output buffer. Stale count,
related, integer and declaration facts never cross into the new explanation.

No context/IR/layout growth, automatic rename, resolver search, lifetime change,
inspect feature, or dependency on the approved boolean/conversion PRs is added.
