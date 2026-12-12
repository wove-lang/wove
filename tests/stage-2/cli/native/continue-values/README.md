<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Continue in value contexts

Part of #3079 under #826. Exact JSON/human check/format snapshots protect
Source24 expected-value admission and Source25 inferred terminal rejection.
Only the original complete continue head classification supplies the cause;
no generic numeric tag supplies statement or loop evidence.

Explicit/inferred match arms, a direct inferred initializer and a resolved call
argument retain their whole-form spans. Explicit value admission still precedes
cfg metadata, while inferred metadata rejection still precedes the terminal
literal failure. Valid doc metadata retains the cause. Extra operands, ordinary
missing literals, pattern contexts, outside-loop statements and earlier call
resolution/arity failures stay outside the continue cause; their respective
diagnostics remain covered exactly.

Failed format preserves all selected input bytes, open descriptors, identities,
modes and modification times, plus prior output and absence of temporary
publication. A statement match inside a real loop still checks, formats, builds
and runs successfully. The shared packet fixture protects both codes, owned
source/path snapshots, unavailable source, namespace/span boundaries and clearing
unrelated type, count, name and declaration evidence.
