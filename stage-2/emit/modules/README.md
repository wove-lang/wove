<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Prepared module ownership

`prepare_module_ownership` consumes one completed checked graph together with its
existing `NamePlan` and `PreparedHelpers`. Finish the normal local-ordinal and value preparation and
`prepare_helpers`, including its binding mutations, before constructing the
catalog. Retain the graph, names and helper owners unchanged beside the returned
facts.

The module worklist orders the already cached complete module keys and resolves
canonical file aliases to the same work item. It includes reached modules with
only types or storage. Neither worklist positions nor checked table indices are
serialized identities: names and eventual artifact identities continue to use
the existing cached module token and declaration key. No hashing or encoding is
performed by this catalog.

Entity facts retain the exact checked row, existing symbol role, logical owner
and cached declaration-key span. Storage rows index the checked statement table;
their target names supply the separate cached declaration key. Concrete generic functions follow their
defining module. Callbacks follow their concrete capture owner.
Layouts without an authored file use an explicit structural-support role while
retaining their individual checked layout identities. This permits later
selective dependencies without requiring a universal layout header.

Native declarations and existing adapters retain their logical module owner.
Ordinary native declarations have symbol role zero because their ABI name is
authored; routed foreign entries retain the writer's existing private role.
The catalog does not prescribe native translation-unit placement or introduce
shared foreign definitions. Ordinary module units can include native headers
and types where required; any shared foreign definition needs a demonstrated
state or address contract. Runtime and entry, test or library support have
explicit logical roles.

Installed native generation consumes this catalog through [module artifact
rendering](schedule.wove) and [driver staging](../../driver/generation/emit.wove).
It emits module C/header fragments and support files, then prepares
[aggregation include units](../aggregation/plan.wove) for native compilation.
The shared checked graph also supports the live [combined-C writer](../graph.wove)
used by source graph probes. Entity order retains the existing checked and
prepared-helper order; it is not a new declaration ordering policy.

`make test-native-module-ownership` runs the standalone controls with the final
compiler. They cover empty work, aliases and reordered discovery, defining
ownership of generic instances, structural layouts, module storage, owner drops, callback captures, snapshot releases, explicit product roles,
invalid preparation inputs, and the runtime behavior of the owning input.
Ownership controls also run under AddressSanitizer and UndefinedBehaviorSanitizer.

`prepare_type_header_plan` in `types/` separates physical C declarations from
logical function/helper ownership. Each value and occupied-slot typedef is
written once in a type-only header, named from its existing module token or
structural C type name. Complete declaration edges come from prepared inline
fields, fixed elements, optional payloads and occupied-slot values. Descriptor
operations and function calls do not create layout edges. A cycle between
module groups coalesces only those physical type owners; definitions retain
the checked layout order, and functions and callbacks retain their original
logical owners.

Primary module headers include their required type owners and declare only
their own functions/helpers. C bodies include the additional type and helper
interfaces they actually use. Native context follows the physical declaration
site using the prepared bridge include facts; Clang evaluates native source.
Preparation finishes before the two pure measurement/writing passes. Temporary
per-interface coverage is discarded after selecting body additions.

The driver moves the source arena, checked tables and prepared names and helpers
into one [render context](batch.wove). Only path offsets are needed from the
borrowed file inventory. Layout scratch stays with the serial planner. The
[scheduler](schedule.wove) lends the frozen context to two blocking maps on
the same pool, including at one job. Each map uses at most one lane per
module section and respects the command job budget. The first map measures
primary pairs and auxiliary headers in canonical order. The coordinator admits
at most one GiB of content and native prefixes together before any second-pass
output allocation. The second map fills private buffers. Only a complete
ordered result can reach aggregation and serial staging.

The native compilation boundary is an aggregation `unit-N.c`. The
[native driver](../../driver/native/prepare.wove) prepares an object compile for
each manifest-selected unit and one ordered link with the configured native
inputs. Clang may also compile caller-owned source inputs during that final
invocation. Module fragments and type headers are include inputs, not separate
object jobs.

Each aggregation unit selects function linkage once, emits only its inputs'
prepared native context in authored
header order, then includes the runtime before any generated module
fragments. A complete single unit can use private generated linkage; several
units retain external linkage with hidden visibility for generated Wove function
bodies. This keeps cross-unit calls and original function addresses available
inside the image. Native declarations, runtime support, storage and other helper
roles keep their existing linkage. The library wrapper unit enables checked-view
runtime declarations at that same first include. Public ABI wrappers retain
their exported names and default visibility.

Internal module C/header fragments depend on that unit context. They carry no
runtime includes or linkage fallbacks and do not promise standalone inclusion
or compilation. Ordinary type and native-header dependencies remain selective.
Public library ABI headers remain self-contained for external C/C++ consumers;
authored runtime and native sources retain their normal include contracts.
