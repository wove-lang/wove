<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Bootstrap language subset

The shared graph checker and C emitter use the subset the Python seed can
compile. The rest of the compiler builds with that emitter and uses the
full language. The
[Wove quick reference](../QUICK-REFERENCE.md) describes shared syntax and semantics.

## Forms and selection

Use one named `module` per file. Give each Wove function a name, `params`,
`returns`, and `body`, including explicit `(params)` for a zero-argument
helper. A `void` helper can use `(return)` or fall through.

Put the name immediately after `module`, `fn`, `struct`, `let`, or
`let-mut`. Named forms attach metadata anywhere after the name, including
between operands and after the last operand. For example,
`(let index (@doc "Initial index.") 42i32)` and
`(let index 42i32 (@doc "Initial index."))` declare the same value.
Fields and function parameters still use their name as the head.

The seed excludes test declarations before opening providers or binding
names. The compiler entry uses ordinary imports to reach the same driver
at every stage.

Target predicates select declarations using Clang's OS, architecture, and
deployment. Use `(os "linux")`, `(arch "aarch64")`, or inclusive
`(os_min 270000)` and `(os_max 270000)` bounds. Combine them with
`all`, `any`, and `not`. Deployment bounds are false when no deployment
version is available.

An excluded module contributes no names or nested imports. An empty `(only)`
can visit an excluded provider. A named selection reports the unavailable
name. The entry module must be active. Other directives and metadata
payloads stay opaque to the seed.

## Values and operators

Spell qualified operations as `family:operation`, for example `i32:add`
and `[]:len`. Metadata tags begin with `@`.

Use `bool`, `i8`, `u8`, `i32`, `u32`, and `u64`. Integer literals take decimal or
hexadecimal digits, with either a suffix (`0xc2u8`) or a type head
(`(u8 0xC2)`). For a signed negative hexadecimal literal, put the minus
before the prefix (`-0x80i8`). Write bytes as typed integers.

| Family | Available forms |
| --- | --- |
| Wrapping arithmetic | `add`, `sub`, `mul`, and `inc` on `i32`, `u32`, and `u64`. `dec` on `i32` and `u32`. `u8:add` retains the low eight bits. |
| Division and remainder | `div` and `rem` on `i32` and `u32`. Both trap on a zero divisor. |
| Comparisons | `eq?`, `lt?`, `eqz?`, `ltz?`, and `gtz?` and their marked `not-` forms on `u8`, `i32`, `u32`, and `u64`. `gt?` on `u8` and `u64`. |
| Bitwise operations | `and`, `or`, `xor`, and `not` on `u32` and `u64`. |
| Shifts and rotation | `shl` and `shr` on `u32` and `u64`, and `u64:rotr`. Counts are `i32` and less than the bit width. |
| Checked conversions | `(int:convert T value)`, `(T:from-S value)`, and `(S:to-T value)` between the five integer types, with `value.to-T` for typed receivers |
| Integer bounds | The seed supports only the compiler-used `i32:MIN`, `i32:MAX`, `u32:MAX`, `u64:MAX`, `u32:MAX-I32`, `u64:MAX-I32`, `u64:MAX-U32`, and `i64:MAX-I32`. They retain the result prefix type, including as receiver roots. Stage 2 supports primitive `MIN`, `MAX`, and representable `RESULT:MAX-BOUND` combinations. |
| Native integer boundaries | `(u32:fits value)` tests an existing builtin or native integer without narrowing it; `(int:eq? T left right)` compares exact builtin/native integer operands in source order. These support the shared native writer's count and error handling. |
| Boolean logic | `bool:and?`, `bool:or?`, and `bool:not?` |

Decode exact byte views with `u16:from-le-bytes`, `u16:from-be-bytes`,
`u32:from-le-bytes`, `u32:from-be-bytes`, or `u64:from-le-bytes`.
`u64:to-le-bytes` returns an inline `([] u8 8)` in little-endian order.
The codec operand evaluates once; decoding requires the exact byte count.

An immutable module `let` takes a scalar literal, a quoted byte string,
an `embed`, or a fixed scalar array of literals. Read it by its bare
name, as in `(return count)`. A local or parameter shadows a module binding
with the same name. A string or raw backtick string gives a static
`(& ([] u8))`.

Use `(embed "./data.bin")` at module or function scope to read a file at
compile time as a static `(& ([] u8))`. Relative paths start at the
module containing the embed. An immutable binding with known byte-string
contents can also supply the path, including an imported name or local alias.
The embed operation's module remains its path base.

The native compiler accepts `(@pragma (env "NAME"))` on immutable byte-view
bindings. It checks the ordinary initializer's type and ownership first, then
selects immutable static bytes from one invocation snapshot. A local fallback
can be any ordinarily valid shared-byte expression. An absent selector leaves
that expression unchanged; a present empty selector supplies empty bytes.
Only compile-time-known whole immutable values and shared aliases can supply
an embed path. Selected file paths enter the prepared input inventory, and
the supplied-graph emitter reports selected environment names and files for
dependency tracking. Relative paths use the embed site even when the value
comes from another module.

This slice does not evaluate file payloads as paths for a second embed or
perform general compile-time expression evaluation. An embedded payload can
still be the ordinary byte value of an environment-backed binding; selecting
an environment value skips that fallback's file read. Without an override,
using the payload itself as another embed's path is unresolved at that operand.

The seed accepts `(@pragma (env "NAME"))` on immutable module bindings with a
quoted-string fallback initializer. It snapshots the compilation environment
once and stores the selected bytes as static immutable data. Absence uses the
ordinary initializer; an explicitly empty value remains empty. An embed of an
empty or runtime-dependent path fails at its original operand. Environment-backed
local declarations and broader fallback expressions remain outside the seed's
compiler-required subset.

A named `struct` has scalar fields or nested Wove records, including
records selected through imports. Use `struct:new` or `Type:new` to supply every
field exactly once, including in eligible static fixed-array initializers, and
`struct:get` to read fields. Copyable records keep their
defining identity, including through import aliases. Default allocation
through `struct:alloc` or `Type:alloc` zeroes copyable fields using the
same layout rules as `[]:alloc`.

Records can own byte arrays, `i32` arrays, and arrays of owned byte rows.
Initialize an owning field with a fresh or moved value. Use a field
projection such as `(& (struct:get job arguments))` to lend
its storage. Move the containing record to transfer its fields. Scope
cleanup drops each remaining owned field. Standalone allocation of a
supported owning record begins with an unfilled local that can be used
after its first whole-value assignment.

Bind an existing array field loan with `(let rows (&mut owner/rows))` to
write through the original mutable storage. The view retains the source
element type and length, can be forwarded with `&mut`, and has no owned
cleanup. The immutable `let` binding keeps its original view while mutable
array operations update the owner's elements. Existing shared-view bindings
retain their read-only access.

## Control flow and ownership

Use `let` for a binding, `let-mut` for a writable scalar or array owner,
and `set` to update an exact scalar binding. Use statement `if` with a
`then` block and optional `else`, and `while` with a `body`. Each scope
drops its remaining owners when it exits. After an `if`, an owner must
be available along every continuing path before it can be used. Each
path back to a `while` condition must preserve owners live on entry.

An `if` value selects one expression from its `then` and `else` arms after
evaluating its Boolean condition once. Matching call results may return an
owning Wove record into a local binding or the surrounding return. Only the
selected call executes; its fields transfer through the existing move and
scope-cleanup rules. Scalar/copyable and optional-array values keep their
existing conditional behavior.

Use `([]:alloc T count)` for a local owned array with `u8`, `i32`,
owned byte rows, or a Wove record as its element type. Use `[]:len`,
`[]:get`, `[]:set`, and `[]:replace` with exact element types and `u32` indices. Replacement returns the old live element without changing the array extent or neighboring slots. Array lengths, capacities, allocation and growth counts, range endpoints, and indexed-loop bindings are exactly `u32`. Fixed and exact extents accept bare nonnegative decimals and exact `u32` constants, including `u32` generic counts; signed and wider count expressions require an explicit checked conversion. Use
`(receiver.operation args...)` to pass a bare binding as the first operand
of an operation in its type's namespace. The seed supports that spelling
for the same receiver-first operations as its canonical array, record,
Boolean, integer, and owner forms.
Write `index.dec` or `data.len` when the receiver is the only operand.
A slash path such as `packet/header/size` uses the same field projections
as nested `struct:get` in the seed.
A writable receiver is required for stores. Transfer or return an owned
array with `(move name)`.

An ordinary function can receive an owned `([] u8)` value parameter. Pass a
fresh byte owner or `(move name)`; the callee owns the original descriptor and
cleans it up unless it transfers it into a result or another owner. Shared and
mutable views retain their borrowing rules. Other unbounded element types
remain outside this seed parameter slice.

An enum variant can hold an owning array with the same supported element
layout as a declared array owner. Scalar elements, copyable Wove value layouts,
nested array owners, and owning Wove structs use the shared array type reader.
Heap descriptors do not introduce inline layout dependencies; their exact
nested owner identities are checked after layout ordering. An extracted
payload transfers through the existing explicit-move rules. An unextracted
payload drops only its active variant, including during early return.
Scoped element loans and element layouts without the existing array-slot
move/drop capability remain unsupported; wrapping the array in an enum does
not change those capabilities.

Use `([]:push owner value)` or `(owner.push value)` to append an owned
byte row or an owning Wove record. A record append evaluates a fresh result
or explicit named move once, stores it in one live slot, and keeps existing
payloads through capacity growth. Array cleanup drops every live record's
owned fields once.
The destination may be a whole mutable binding or a mutable named owned-array
field, including one reached through `(mut Store)`. Field append projects the
caller's original array; it does not copy or move that field out of its record.

A function can return `(optional ([] T))` for a supported array
element type. Use `([]:try-alloc T length)` for fallible allocation of
copyable elements, `(optional:none ([] T))` for absence, or
`(optional:some value)` to wrap a fresh or moved array. Check a named
optional with `owner:is-null`. Use `(move (optional:unwrap name))` to
check presence and transfer the exact payload type. An optional that still
owns a payload drops it at scope exit.

The seed accepts optional copyable Wove enums in record fields and ordinary
parameters and results. `optional:none` and `optional:some` preserve the exact
canonical enum type and its full payload; absence and presence require no backing
allocation. Presence tests leave these copyable values available, and unwrap
checks presence before copying the payload.

The seed also accepts `(optional (mut []T))` function parameters for supported
array elements. Construct absence with `(optional:none (mut []T))` or presence
with `(optional:some (&mut owner))`. A named `capture.none?` observes presence;
`capture.unwrap` checks presence and consumes that optional into one local
mutable view. An empty present view remains distinct from absence. These views
borrow the caller's original backing and never allocate, copy or release it.
Optional borrowed results, stored fields and other reference payloads remain
outside this seed slice.

Ordinary Wove structs can store `(optional ([] T))` fields. Their
containing structs own those fields and release live payloads in reverse
field order. Supply every `:new` field explicitly, including `optional:none`
for an absent value; an unfilled owning `:alloc` is not a readable absent
value. Inspect a field with `owner:is-null`, transfer it with an explicit
`move`, or consume its payload with `(move (optional:unwrap holder/field))`.
A field replacement evaluates its RHS before retiring the previous value.
Moves leave that field unavailable until replacement; disjoint sibling
fields remain usable. Optional plain records and direct loans of an owned
optional payload remain separate language slices.

Use `([]:try-reserve owner capacity)` to grow a mutable owned array's
capacity without changing its logical length. The existing runtime moves
the live element storage, including owning-record slots. A failed allocation
returns false and retains the original owner and payloads; a request already
covered by its capacity succeeds without allocation. Local owners and mutable
owned-array fields use the same operation.

Use `([]:new ([] T N) item ...)` to initialize a fixed array
with exactly `N` items, or `([]:repeat ([] T N) item)` to evaluate
an item once and fill the array with it. Fixed scalar arrays support
the same length, load, and store operations and can also be passed by value.
Elements can be scalars or copyable Wove structs with nested scalar/record
fields. Record-array initializers are function-local. The seed reads literal
decimal extents and lowers exact-extent shared/mutable parameters through the
existing typed slice ABI. They can be fields of named records and exact
function results. Field borrows refer to the inline field's original storage;
copying a fixed value or its containing record keeps independent storage.

Pass `(& ([] T))` and `(mut ([] T))` parameters using
`&` and `&mut` on an owner, received view, or fixed array. For a
checked byte subrange, borrow `([]:range name start end)`.
The `i32` endpoints evaluate once in source order, and equal endpoints
are valid. Call loans remain active through later arguments and the call.
Shared reborrows permit reads through the parent. Exclusive reborrows
suspend access through the parent until the call returns.

In type positions, `&T` spells `(& T)`. Recursive shared and array prefixes
compose right to left: `&[]u8`, `&([] u8)`, and `&[]&[]u8` retain their
canonical shared descriptor types. Named targets, parenthesized type
operands, and mixed forms such as `(& []&[]u8)` retain existing capability
checks. Canonical `(&([] u8))` also remains accepted. The Seed admits these
spellings only for its existing compiler-needed types. Prefixes introduce
no new element, storage, ownership, permission, or lifetime support, and no
mutable shorthand; `&mutT` denotes a shared type named `mutT`. Explicit
wrappers still carry metadata. Compound type prefixes do not expand value
borrow syntax.

In value positions, `&name`, `&row/field`, `&rows[index]`, and
`&rows[index]/field` borrow the complete existing place. An adjacent form
such as `&(struct:get row field)` or `&([]:range bytes start end)` supplies
one complete operand. Attached field, index, and receiver suffixes belong
inside the borrow. Index/helper evaluation, original backing and cleanup,
nominal types, bounds, permissions, named loans, and return provenance
match the canonical `(& operand)` form. Unsupported computed places and
temporary escapes still reject. Type-position `&T` remains distinct by its
consuming role. Keep canonical wrappers for borrow metadata and `(&mut place)`
for mutable loans; no standalone whitespace or mutable prefix is added.

Use `(let view (& ([]:range source start end)))` to keep a
shared range of an owner or received view for the enclosing block. The
bound view keeps the original element type. Its loan permits reads and
shared reborrows and prevents writes or moves through the source until
the binding's block exits.

A `(& Record)` or `(mut Record)` parameter accepts the matching borrow
of an existing record or array element. Its fields refer to the original
storage; mutable references also support projected field assignment and
mutable array-field borrows. A mutable record reference can be forwarded or
reborrowed as shared. Copying a record value keeps independent inline fields.
Ordinary Wove helpers also accept `(mut NativeRecord)` for an existing
non-owning C record view. The helper receives the caller's complete native
object through its exact C pointer type; forwarding and shared reborrows do
not copy it. Native calls and supported inline-byte accesses can update that
storage. The same exact-type, writable-place and call-loan rules apply.
An immutable `let` can retain a shared record reference from a named local or
checked field, including an owning child: `(let child (& parent/child))`.
The existing lexical loan chain retains its original root and field path until
the block ends. Shared reads and disjoint field updates remain valid; overlapping
mutation and moves conflict even after the last read. A named reborrow preserves
the original address and has no owned cleanup. Mutable record-reference bindings
remain unsupported.
References cannot escape as results or cross the function-value, worker or
C-export ABI. Native records remain
unsupported as generic type arguments.
Native integer aliases, including bundled `Size` and `PtrDiff`, can be direct
type arguments of generic structs and functions. Their fields, parameters and
results retain the defining native declaration and representation. Renamed
imports of one alias share its specialization; distinct aliases require the
existing explicit conversions even when their C representations agree.
Complete fixed-array types can also be explicit generic type arguments, for
example `(specialize identity ([] u64 2u32))`. The specialization retains the
entire element type, extent and nesting, including imported nominal identities
and existing owning elements. Generic fields, parameters and results use that
same registered layout. Copyable arrays retain independent value copies;
ownership-bearing arrays still require moves and preserve ordinary loans and
recursive cleanup.
An array of owning records starts with empty slots.
A store initializes or replaces a slot, dropping its previous value.
Borrowing an empty slot traps.

The [application entry signature](../QUICK-REFERENCE.md#program-entry) also applies
to the compiler's `main`.

## Imports and C headers

Use `wove-file` with a path relative to the importer or `wove-lib` with a
configured alias such as `lib:hashing/fnv1a`. Both require an explicit
`(only ...)` list. Select functions, immutable module values, or named
types by name or alias. An empty list visits the provider without binding
names. Each function resolves names in its defining file.

The seed supports the library's record implementations of imported traits.
An implementation maps associated types and functions to concrete types
and local functions. The seed checks the specialized signatures and lowers
associated calls and receiver calls to those functions in the defining module.

An active `(use c-header "<stdint.h>" (only ...))` contributes a system
include. A project header can use `"./local.h"`. Explicit relative paths
and files found beside the declaring module are anchored there. Other
quoted paths use Clang's include search.

The generated C begins with `wove_runtime.h`. Other headers appear once in
first-use order through the depth-first Wove import walk. For an existing
project header, the seed deduplicates by resolved containing directory and
filename and keeps the first include spelling.

An explicit `(type Name)` selection from a C bridge binds a typedef or record
to the C spelling in its `c-type` field. A selected C record can be passed
by value, initialized as a C aggregate, and read through scalar fields or
native named fields from the same bridge. `int:convert` uses Clang's native type to check the
range of a conversion involving a C integer typedef. C bridge functions,
values, and other foreign providers stay opaque to the Python seed.

The seed lowers signed `i64:not-lt?` and its existing zero aliases, plus
`i64:div`, through the same ordered scalar operands as native Wove. Signed
division reuses the runtime guard for zero and the unrepresentable minimum
value divided by minus one; it does not execute undefined C division.

A supported indexed read can also be the receiver of an existing operation,
such as `(bytes[index].eq? expected)`, `values[index].not-eqz?` or
`rows[index]/kind.eqz?`. Field projections and unary receiver prefixes keep
the indexed element's exact type. The index and receiver value are evaluated
once, before later operands, using the same bounds checks as canonical forms.

A C bridge may select an existing native record or scalar type from another
header and use it in its own declarations. The seed retains the defining
identity and record fields through aliases and further record nesting,
and emits the selected header include. Imported names stay private to their
consuming bridge; its native fields and calls reuse the defining cached type.

The seed lowers integer `match` statements with literal `case` patterns and
`_` fallback through an ordered branch chain. It captures the scrutinee once,
keeps each case's bindings and cleanup in its own scope, and joins ownership
only across continuing paths. Early returns and enclosing-loop exits use the
existing cleanup rules; cases do not fall through. This fixed source slice
does not add an exhaustiveness or duplicate-pattern checker.

The bundled `<termios.h>` provider exposes a non-owning `Termios` view and
the exact native `Speed`, `TcFlag` and `Cc` scalar aliases. `(Termios:new)`
provides complete writable native storage. Read or modify its settings
after a successful `tcgetattr`, or copy an already initialized record.
Shared getters and mutable setters can be forwarded through ordinary Wove
helpers. `tcsetattr` applies a native action; read back with successful
`tcgetattr` to observe device normalization. Native status, errno, baud-zero
behavior and optional `cfsetspeed`/`cfmakeraw` availability are preserved.
Scalar fields are readable; native scalar-field assignment remains tracked
in [#1339](https://github.com/wove-lang/wove/issues/1339). The narrow view
retains hidden control characters during native copies and calls, without
exposing a `c_cc` array or assuming a universal `NCCS` extent.
