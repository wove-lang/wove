<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary field initializer value shape

Issue [#1709](https://github.com/wove-lang/wove/issues/1709) explains only the
known missing/extra-value failure of a present ordinary Wove constructor field
wrapper. Reason 43, `struct.field_initializer_value_count`, renders the shared
message `Field initializer must contain exactly one value.` Source 24 and the
original whole-member primary stay unchanged. There are no new public count,
type, binding, declaration or help fields.

The shared member reader receives an explicit capability only after constructor
planning has resolved an ordinary concrete layout and passed its earlier type
and lifetime checks. The missing/extra-value branch records the cause before
field-name, cfg, lookup, type and RHS evaluation, in the same order as before.
An absent head remains generic. Field declarations and native aggregates leave
the capability disabled. No later span/name scan, field/count walk, resolution,
inference, parser pass or accepted-language change is introduced.

Shared packet preparation accepts the reason only for a non-warning Source 24
primary and removes stale optional facts. The packet unit verifies JSON/human
agreement after source buffers change, exact and insufficient writer capacity,
unavailable source, wrong code/location/warning, unknown reason, and the distinct
Source 43 namespace. No reason is inferred from a numeric source code alone.

The independent parent is actual master `009528c5`. Its scalar/source/diagnostic,
runtime, tools and project inputs equal the retained normal final
`0.0.261203.0311-c3476c7`; incoming inspection modules are not claimed in that
producer. The candidate's clean normal final is `0.0.261203.0402-205e5c7`.
Its three generated C products are identical and normal self-host, smoke and
check-only gates pass. Parent, candidate, PR Zero and resulting-master CI retain
separate source and phase attribution.

Thirty-five independently paired parent/candidate programs contain fourteen
adopted shapes and twenty-one unchanged controls, including three accepted
programs. Coverage includes no/extra/many values, metadata, cfg-versus-shape
precedence, imported and specialized ordinary constructors, later fields,
shape-before-value evaluation, unknown/duplicate/type/name failures, invalid
numeric heads, field declarations, native aggregate shapes/omission, ownership
and the two deferred maintenance candidates. Two ordinary accepted programs
execute with status 42.

The public manifest has 82 cases: paired JSON/human checks, ten production
cc/bin failures protecting old artifacts, and two accepted native executions.
Thirty supplied graphs pin the exact reason and absent optional evidence.
The constructor inventory's malformed-member pair and graph, plus the field
reference inventory's malformed-initializer pair, adopt the same shape cause.
Missing required constructor fields remain deferred. Ordinary writable local
assignment types now use the dedicated [#1753](https://github.com/wove-lang/wove/issues/1753)
diagnostic; the local-assignment JSON/human pair and graph retain their RHS span
and adopt that reason and the already selected binding declaration.

The source audit inspects 415 generic Source24 native-CLI JSON records, 900
header/profile records, and recursively parsed JSON/JSONC diagnostic objects.
Only the two adopted native-CLI cases have a whole-member primary inside a
constructor; no profile case has that shape and no generic Source24 object is
present in the structured JSON/JSONC manifests. Only the focused old native-CLI
expectations are executed. No C-source parsing, native contract reconstruction,
broad profile run or blanket expectation regeneration is used.
