<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Resolved non-callable bindings

Issue #1822 uses centrally reserved reason46 `non_callable_binding` and public
`call.non_callable_binding`. Preserve Source24 at the written target. The
existing local rejection precedes availability; successful bare parameter or
module reads reach the existing indirect target rejection. Failed reads,
function fallback, inline targets and earlier errors keep their contracts.

The 28 programs include 17 improvements, nine exact rejecting controls and
two accepted controls. Cover local/function and parameter/function shadows,
module values and imported aliases, generic-operation lexical shadows,
imported/generic bodies, metadata, UTF-8/physical CRLF, 4096-byte names,
closed scalar types and an unnamed owner type. A moved non-callable local
retains its deliberate earlier rejection without claiming availability.
Duplicate locals/parameters, duplicate module values, earlier moves, unresolved targets/references and inline targets retain their prior output.
A Boolean module constant reaches the ordinary non-callable target guard after
its valid initializer is admitted. No module/provider declaration is inferred.

The CLI manifest has 68 rows: paired JSON/human checks, a default JSON check,
nine poisoned check/cc/bin publication controls and two strict native runs
returning42. The graph manifest has all 26 rejecting programs. Existing
consumer updates are limited to actual bare-binding rejections; no numeric
code-wide replacement is used. The standalone packet tests release source
and path buffers, check optional/invalid type and declaration evidence,
wrong-code/warning/plain fallbacks, stale unrelated fields and exact versus
one-byte-short JSON capacity.
