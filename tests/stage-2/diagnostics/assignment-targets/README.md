<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary assignment destination diagnostics

Issue #1830 uses centrally reserved reason48 `unresolved_assignment_target`
and public `name.unresolved_assignment_target`. Capture only the existing
completed assigning module-value lookup miss after shape, bare-name, local,
formal and constant checks. Canonical `set` and exactly-one-RHS receiver
`.set` share this guard; the receiver spelling retains only its target token.
Source34 and destination-before-RHS ordering remain unchanged. A visible
function is a separate namespace and a later local is not yet visible.
The message claims no absent name/function/import or repair. Reuse the owned
reference name and `value` namespace with no record growth or inferred
binding/declaration/type/count/help evidence.

The 39 paired programs cover 18 improvements, 17 byte-exact rejecting controls
and four accepted controls. Check canonical/receiver parity, unknown or moved
RHS values, later locals, known function-only names, unselected values,
imported/generic bodies, metadata, UTF-8/physical CRLF and long names. Preserve
immutable locals/formals/module values, generic constants, known destination
RHS failures, field roots/members, malformed names/forms, multioperand array
receiver dispatch and earlier assignment failures. Mutable lexical and
formal destinations remain accepted in both spellings.

The CLI manifest has 92 rows: paired JSON/human checks, a default JSON check,
nine poisoned check/cc/bin publication controls and four strict native runs
returning42. All 35 rejecting programs have graph expectations. Only three
actual landed JSON/human/graph destination-miss groups are adopted; other
Source34 consumers containing assignments remain independent. Standalone
packets own released name/path snapshots, omit unavailable names, sanitize
stale/warning/argv/wrong-code records, retain plain34, and check long names
and exact/short writer capacities.
