<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Explicit function reference lookup diagnostics

Issue #1825 uses centrally reserved reason47 `unresolved_function_reference`
and public `name.unresolved_function_reference`. Only the existing completed
bare `fn-ref` reader lookup failure supplies this reason. Source34 and its
actual target span stay unchanged. A selected unapplied generic can exist
without a concrete function row: the message claims neither absence nor a
missing import. Copy only the original name and the `function` namespace.
There is no value lookup, declaration, related span, count, type or help.

The 32 paired programs cover 13 improvements, 15 exact rejecting controls
and four accepted controls. Missing names, selected/unselected functions,
unapplied generics, aliases, imported/generic bodies, inline call targets,
metadata, physical UTF-8/CRLF and 4096-byte names have exact location checks.
Explicit references ignore local/parameter value shadows, including a moved
value shadow. Preserve earlier move/duplicate/operator/outer-arity errors,
malformed/extra/inline targets, compile-time operations, unsupported signature
or entry ABI, and earlier specialization/type-template failures. The
registration prepass still defers reference failures to normal body order.

The CLI manifest has 78 rows: paired JSON/human checks, a default JSON check,
nine poisoned check/cc/bin publication controls and four strict native runs
returning42. All 28 rejecting programs have graph expectations. Only three
landed JSON, two human and two graph consumers of the actual reader are
adopted. The pending non-callable-binding PR's independent reader control is
a later carry; no frozen PR is edited here. The standalone packet tests own
and release path/source snapshots, omit unavailable names, retain plain34,
sanitize malformed/warning/argv/stale records, check an 8192-byte name and
exercise exact/short writer capacities. Existing value/call/field namespace
contracts remain independent.
