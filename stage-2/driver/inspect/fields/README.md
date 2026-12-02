<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary checked fields

`rows.wove` indexes selected ordinary struct declarations from the existing
semantic trees. A field identity is its defining file, original struct and
member declaration, with exact authored name/type spans. Concrete layouts keep
separate member-instance rows linked to that original identity. Generic templates
keep their authored field syntax even when no concrete layout exists.

`uses.wove` projects completed checker rows. Kind52 supplies the exact receiver
layout, member ordinal and declared member type; statement97/605 identifies the
final whole-field destination. Kind51 supplies an explicit initializer ordinal
under kind50's exact constructed layout. Nested paths and indexed receivers
retain the same original field relation. No spelling lookup or type resolution
is repeated. Concrete function instances retain their distinct context at shared
authored generic spans.

Failed bodies publish no use arrays. A retained selection can establish a member's
checked type for its concrete layout; an initializer's argument type is kept as
an expression fact and does not substitute for the declared type. Fields without
such a retained fact have an unavailable checked type and still retain their
original authored type syntax. Native layouts, implicit/default initialization
and module/global initialization are outside this checked-body role inventory.
