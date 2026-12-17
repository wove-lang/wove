<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Fresh native storage initialization

Native bridge declarations are trusted. These contracts describe Wove data
binding, bounds, ownership, and lifetimes; they do not validate declarations
against native prototypes or layouts. Clang handles actual emitted calls.
Historical prototype-check references below are superseded by this boundary.

```wove
(fn initialize
	(@doc "Produce a fresh complete or partial object that owns every reported row.")
	(@pragma (c-ext-init output (statuses 0 NATIVE_PARTIAL)))
	(params (output (mut Result)))
	(returns i32))
```

The existing `c-ext-init` contract activates caller-owned native storage on
status zero. Its optional trailing `(statuses ...)` field supplies the
complete finite set of activation statuses instead. A nonzero partial
status remains the function's original result; it does not become success.
The adapter preserves the producer's errno.

Each status is a signed decimal literal in the i32 domain or a bare C
identifier. Clang checks native identifiers against the selected header,
target, feature settings and C mode. They must be integer constants whose
values fit the native i32 result. Each atom is expanded once into a private
C constant beside its checks, and every call compares against that capture.
A shared list for several output owners has one capture per authored atom.
Thus context-sensitive macro expansion cannot change the set across calls.
Wove does not evaluate C expressions or
fetch each status through a separate query. Leading zeroes in decimal
literals do not introduce C octal spelling. Zero is active only when it is
included in an explicit list.

A trailing list follows one or more storage or pointer owner formals and
applies the same result predicate to each. Each owner has one initialization
contract. An empty pointer slot publishes its native output only on a
listed status. Other returns clear the slot without reading the failed
output. A bridge must exclude any failure that still requires cleanup
from this inactive set.
The original bare `c-ext-init` and unconditional `c-ext-init-always` retain their
existing behavior. Status selection does not add support for macro
initializers or relax the existing variadic pointer-contract checks.

Every initialization requires an inactive owner. An active complete or
partial object is rejected before entering the producer, so a second call
cannot overwrite owned resources or silently deactivate the owner. A return
outside the declared set leaves fresh storage inactive, without calling its
destructor. Another fresh attempt is supported when the native API permits
retry and the inactive return leaves no cleanup obligation.

For every declared status, the bridge author promises that the native
object supports its ordinary cleanup and borrowed views. Active partial
objects use the existing owner state, view bounds, loans, moves and explicit
consumption. Scope cleanup or consumption destroys them exactly once.
No separate partial-state protocol, append/reuse transition, flag policy or
header-specific check is implied. Zeroed backing alone does not establish
that a native destructor is legal.

Initializer captures remain in the compiler's complete emitted C translation
unit. Their native values and calls are processed by Clang; Wove does not
certify the bridge declarations or reconstruct a separate include context.
