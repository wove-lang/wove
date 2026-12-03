<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# wove language cheat sheet

[Quick start](#quick-start) · [Forms and metadata](#forms-and-metadata) · [Bindings and functions](#bindings-and-functions) · [Numbers](#numbers) · [Text and bytes](#text-and-bytes)

[Arrays and borrows](#arrays-and-borrows) · [Structs and enums](#structs-and-enums) · [Control flow](#control-flow) · [Imports and generics](#imports-and-generics)

[Workers](#workers) · [C interop](#c-interop) · [Commands](#commands)

[Detailed language reference](https://github.com/wove-lang/wove/blob/441100e53b916fe12accbfea89a0cfc66af8c41c/LANGUAGE.md)

## Quick start

Save as `hello.wove`. It prints a line and returns an exit status.

```lisp
(module hello
    (:doc "Print a greeting through the C standard library.")
    (use c-header "<stdio.h>" (only puts))
    (let greeting "Hello, wove")

    (fn main (params (argv (& ([] (& ([] u8)))))) (returns i32)
        (:doc "Return 1 if printing fails.")
        (body
            (let status (call puts (& greeting)))
            (return (if status.ltz (then 1i32) (else 0i32))))))
```

```sh
wovec bin hello.wove -o ./hello
./hello
```

### Program entry

`main` takes one `(& ([] (& ([] u8))))` and returns `i32`. `argv.len` counts rows. When present, `argv[0u32]` is the executable name and `argv[1u32]` is the first user argument. Each row holds the original argument bytes without its trailing NUL.

## Forms and metadata

One named `module` per UTF-8 file. Names are case-sensitive and match `[A-Za-z_][A-Za-z_0-9]*`. Put declared names immediately after the tag. Metadata can appear among the remaining children of a named form.

| Write | Use it for |
| --- | --- |
| `(module math ...)`, `(fn twice ...)` | Named declarations. |
| `(:doc "Return the doubled value.")` | Documentation attached to a form. |
| `(:expect (tests "math/twice.wove") (issues "gh:owner/repo:42"))` | Links to paths under `tests/` and to issues. Either group can be omitted. |
| `(:pragma (cfg (flag trace)))` | Select a declaration when `--define trace` is present. A definition with `=0` still selects it. |
| `(:pragma (cfg (all (os "macos") (arch "aarch64"))))` | Select by Clang target. Predicates also include `os_min`, `os_max`, `not`, `any`, and `test`. |
| `(:pragma (test))` | Mark a test function with `(params)` and `(returns void)`. |
| `(disabled (:doc "Why this is disabled.") ...)` | Keep forms in source and skip their semantic checks. |

## Bindings and functions

```lisp
(fn twice (params (value i32)) (returns i32)
    (:doc "Double an i32 with wrapping addition.")
    (body (return (i32:add value value))))
```

| Write | Rule |
| --- | --- |
| `(let count 3i32)`, `(let-mut count 3i32)` | Bind an immutable or writable local. Module `let` declares an immutable constant or static byte view. |
| `count`, `(set count 4i32)` | Read the nearest binding or replace writable storage with the same type. A local enters scope after its initializer. |
| `(fn name (params ...) (returns T) (body ...))` | Supply each signature and body form once. Spell `(params)` for zero parameters. |
| `(call twice 21i32)` | Call with exact argument types. A value result needs a value context. |
| `(return value)`, `(return)` | Return the declared type or exit a `void` function. |
| `(type Unary (fn-type (params i32) (returns i32)))` | Name a callable signature. Use the alias or inline `fn-type` in a parameter. |
| `(fn-ref twice)`, `(call f 21i32)` | Take a concrete function value and call it through a matching signature. `call` resolves visible bindings before named functions. |

## Numbers

Integers are `i8/u8`, `i16/u16`, `i32/u32`, `i64/u64`, `i128/u128`, and `i256/u256`. Clang must support the wide types on the selected target. The 256-bit types require C23 `_BitInt(256)`. Float types are `f16`, `f32`, `f64`, `f80`, and `f128`, subject to target format support.

```lisp
(let mask 0b1100_0011u8)
(let width (u32:from-i32 42i32))
(let next width.inc)
(let fits (next.lt 256u32))
```

Each primitive integer type provides case-sensitive `TYPE:MIN` and `TYPE:MAX`
values with exactly that type. For unsigned N-bit types, they are 0 and 2^N − 1;
for signed types, they are −2^(N−1) and 2^(N−1) − 1.

Use `RESULT:MAX-BOUND` for another primitive integer type's maximum expressed
in the result type. The bound type is uppercase: `u32:MAX-I32` is 2147483647u32,
`u64:MAX-U32` is 4294967295u64, and `i64:MAX-I32`, `u64:MAX-U16`, and
`u128:MAX-U64` follow the same rule. The complete maximum must fit the result
type; `i32:MAX-U32` is rejected at compile time. No wrapping, truncation, or
runtime conversion is performed. `MAX-SIGNED` is not an alias.

These values work where equivalent typed integer literals work, including
module initializers, arguments, results, patterns, and receiver chains. Use
the direct result type, such as `u64:MAX-U32`, when a bound would otherwise
need widening. Existing target and C dialect requirements still apply to the
result type. Floats and native aliases do not provide these bounds.

Use exact types on literals (`-3i32`, `0xffu8`, `1_000u64`, `1.5f32`) or a type form (`(i32 -3)`). Operators use `type:operation`. A typed receiver can spell `(u32:lt next 256u32)` as `(next.lt 256u32)` and `(u32:inc width)` as `width.inc`.

| Use | Words or examples |
| --- | --- |
| Integer arithmetic | `add`, `sub`, `mul`, `inc`, `dec` wrap. `add-checked`, `sub-checked`, `mul-checked` trap on overflow. `div`, `rem` trap on zero divisors. |
| Recoverable arithmetic | `(u32:try_add a b (&mut out))` returns `bool`. Also `try_sub`, `try_mul`, `try_div`, `try_rem`. Failure preserves `out`. |
| Compare integers | `eq`, `lt`, `le`, `gt`, `ge`. Zero forms `eqz`, `ltz`, `lez`, `gtz`, `gez`. Prefix `not-` to negate. |
| Integer bits | `and`, `or`, `xor`, `not`. Shifts and rotates `shl`, `shr`, `rotl`, `rotr` take an `i32` count. `clz`, `ctz`, `popcnt` return `i32`. |
| Convert integers | `(int:convert u8 value)`, `(u8:from-u32 value)`, `value.to-u8`. An out-of-range value traps. `(u8:fits value)` tests the range. |
| Endian bytes | `to-le-bytes`, `to-be-bytes` produce fixed bytes. `from-le-bytes`, `from-be-bytes` take an exact-length shared byte view. |
| Float math and comparison | `add`, `sub`, `mul`, `div`, `neg` and `eq`, `not-eq`, `lt`, `le`, `gt`, `ge`. Prefix with the float type. |
| Float conversions | `(f64:from-f32 value)` widens. `(i32:from-f64 value)` truncates toward zero and checks the range. `from-bits` / `to-bits` reinterpret `f16/u16`, `f32/u32`, or `f64/u64`. |
| Booleans | `(bool true)`, `(bool false)`, `bool:not`. `bool:and` and `bool:or` short-circuit. |

## Text and bytes

| Write | Value |
| --- | --- |
| `(let line "one\ntwo")` at module scope | Static `(& ([] u8))`. Quoted strings accept JSON escapes and `\0`. Pass `(& line)` to lend the bytes. |
| `` `raw text` `` | A raw string delimited by single backticks. It can span lines. Double an interior backtick to include it. |
| `'A'`, `'\n'`, `'\x41'` | An `i32` byte. `(u8 '\n')` gives a `u8`. |
| `(let asset (embed "./data.bin"))` | Static shared bytes, loaded at compile time relative to the defining file. |

## Arrays and borrows

Array lengths, capacities, allocation and growth counts, indices, and array range endpoints are exactly `u32`. Indexed array loops also bind a `u32` index. Ranges are half-open and indexing checks bounds; signed or wider operands require an explicit checked conversion. Every count from zero through `4294967295u32` is valid in the type domain, subject to storage and address-space limits.

`([] T)` owns growable storage; `([] T N)` is an inline fixed layout. Borrow permissions wrap the referred-to type: `(& ([] T))`, `(mut ([] T))`, `(& Header)`, or `(mut i32)`. An exact view keeps its extent inside the array form, such as `(& ([] u8 4))`. A fixed or exact extent can be a bare nonnegative decimal, an exact `u32` constant or expression, or a `u32` generic constant. The entry argument type is `(& ([] (& ([] u8))))`; its rows are shared byte descriptors, distinct from a view of owning byte arrays `(& ([] ([] u8)))`. These forms preserve the same element, lifetime, and mutability checks.

An immutable module fixed array with non-owning elements can lend a shared view through `(& name)`. The view refers to the original static storage and preserves its declared element type and extent. Shared helper parameters can be unbounded or exact; an exact parameter requires the same extent. A static view grants no write permission or ownership transfer and must obey the function's declared return origin.

A local fixed array can lend its original inline storage when its elements are copyable and carry no owned storage or retained loans. This includes named structs and enums, imported aliases, and supported generic specializations. Exact and unbounded helper views preserve nominal element identity. An exclusive view still requires a mutable place, and every view keeps the existing extent, conflict, and return-origin checks.

`[]T` is an alternative spelling of `([] T)`. Each adjacent `[]` prefixes one
complete type expression: `[][]u8`, `[]([] u32)`, `[](& u32)`, and
`[][](& u32)` reuse the corresponding nested canonical types. Parenthesized
and prefix spellings can mix, including `(& []u8)`, `(mut []Header)`,
`[](specialize Box T)`, and fixed `([] []u8 4u32)`. The prefix does not change
which element types, ownership, permissions, or lifetimes are supported.
It must touch its element; detached `[] T`, suffix `T[]`, and fixed prefix `[N]T`
are not introduced. Canonical `([] T)` and `([] T N)` remain accepted.
Formatting preserves the authored type spelling, including adjacency to a
parenthesized element.

In type positions, `&T` is an alternative spelling of `(& T)`. Shared and
array prefixes compose from right to left: `&[]u8` is `(& ([] u8))`, and
`&[]&[]u8` is `(& ([] (& ([] u8))))`. A prefix can touch a complete
parenthesized type, including `&([] u8 4u32)` and `&(specialize Box T)`.
Mixed canonical forms such as `(& []&[]u8)` and delimiter-adjacent
`(&([] u8))` remain accepted. These spellings retain the existing type,
element, storage, ownership, permission, and lifetime checks. A shared
prefix introduces no mutable prefix spelling: `&mutT` names a shared `mutT`,
not a mutable `T`. Keep metadata on an explicit canonical wrapper.

`[]` is the public array type head and operation namespace. The obsolete builtins `(array T)` and `array:alloc` are rejected. `array` remains an ordinary user identifier, including in type names and receiver expressions.

The `&` head denotes a shared type in type position and a shared loan in expression position. `shared` remains an ordinary user identifier.

| Use | Write |
| --- | --- |
| Heap owner | `([] u8)`. Allocate with `([]:alloc u8 count)`. Copyable slots start zeroed. Owning slots start unfilled. |
| Fixed layout | `([] u8 2)`. Initialize with `([]:new ([] u8 2) 1u8 2u8)` or use `[]:repeat` for copyable elements. |
| Read or select a place | `([]:get data i)` or `data[i]`. Use `data.len` for the element count. |
| Write a slot | `([]:set data i value)` or `(data.set i value)`. |
| Grow or shrink | `[]:capacity`, `[]:reserve`, `[]:push`, `[]:remove`, `[]:truncate`. Reserve changes capacity. Remove transfers the element and shifts the tail. |
| Recover from failure | `[]:try-alloc`, `[]:try-reserve`, `[]:try-push`, `[]:try-extend`, `[]:try-copy-from`, `[]:try-slice`. |
| Share a read | `&data` or `(& data)` gives `(& ([] T))`. |
| Lend a write | `(&mut data)` gives `(mut ([] T))` from writable storage. |
| Lend a range | `(& ([]:range data start end))`. |
| Return a view | `(returns (& ([] u8)) (from bytes))` names the parameter that supplies the loan. |
| Transfer an owner | `(move data)`. The original place loses the value. Owners still held at scope exit are dropped. |
| Optional owner | `(optional:none ([] u8))`, `(optional:some (move data))`, `(owner:is-null result)`, `(move (optional:unwrap result))`. |
| Optional record value | `(optional Item)` in a direct Wove parameter or result. Construct `(optional:none Item)` or `(optional:some value)`, then test `value.is-none` and unwrap `value.unwrap`. |
| Optional shared view | Bind an `[]:try-slice` result with `let`, test `(optional:is-none view)`, then borrow through `(optional:unwrap view)`. |

`[]:try-slice` takes an exact `u32` offset and length, including a runtime length. Its optional result carries presence separately from the view count, so a present empty view remains distinct from absence and no count is reserved as a failure sentinel. The receiver is borrowed before the offset and length are evaluated.

A writable view of owning elements accepts a fresh result or an explicit move of the exact element type, such as `(rows.set 0u32 (move child))`. Replacing a populated slot drops its previous owner. A conditional store transfers the local only on the path where the store runs.

A helper accepting `(row (& Row))` can borrow `(& rows[index])` from a heap
array, readable view, or eligible fixed array when `Row` supports the same
reference as a named value. This lends the original checked element address;
the index runs once and keeps its bounds check. Ordinary reads such as
`(let item rows[index])` still copy copyable values. Indexed mutable record
references retain their existing admission rules.

A shared indexed record loan can continue through its fields, for example
`(call inspect (& rows[index]/leaf))` or `(& rows[index]/leaf/bytes)`.
Each step uses the same reference or array-view capability as the corresponding
named record field. The index is evaluated once with its original bounds check,
and the loan keeps the parent array alive. Unknown indices conservatively
overlap the parent array for mutation and ownership checks.

Copyable enum values can be fixed array elements, including through imported
names and generic struct fields. A fixed array copies its elements by value;
changing a copied array leaves the original unchanged. Nested fixed layouts
and heap arrays of those layouts preserve the enum's nominal identity. Inline
layout cycles remain invalid.

In value expressions, `&name`, `&row/bytes`, `&rows[index]`, and `&rows[index]/field` spell the corresponding canonical `(& operand)` borrow. The prefix consumes the entire attached path, index, and receiver chain before borrowing it. An adjacent parenthesized operand, such as `&(struct:get row bytes)` or `&([]:range bytes start end)`, borrows that complete expression. Index and helper expressions are evaluated once, with the same original backing, cleanup, permissions, bounds, and lifetime checks as the canonical form. Computed values and temporary escapes remain invalid wherever their canonical borrows are invalid. Type positions still interpret `&T` as a shared type. Keep the explicit wrapper when attaching metadata to the borrow, and retain `(&mut buffer)` for mutable loans. A standalone `&` cannot bind a whitespace-separated expression; compound type prefixes remain type-only.

A borrow in a call lasts through the call. Binding a borrow with `let` holds the loan through the block. Exclusive loans require writable storage and exclude other access to the same place. Views can require an exact length, as in `(& ([] u8 4))`.

An immutable local can retain a shared record reference, including a field of an
owning record: `(let child (& parent/child))` or `(let view &record)`. The reference
keeps the original place and its exact record type. It owns no fields and holds
its shared loan until the block ends. Reads and disjoint field updates can
coexist; moving or mutating the borrowed place or an enclosing owner conflicts
with the live loan. The binding cannot escape its lexical scope or store the
reference through `let-mut`.

## Structs and enums

```lisp
(struct Header (fields (size i32)))
(enum Status (variants (Ok) (Failed i32)))

(let-mut header (Header.new (size 0i32)))
(set header/size 42i32)
(let result (Status:Failed header/size))
```

| Use | Write |
| --- | --- |
| Construct a struct | `(struct:new Header (size 0i32))` or `(Header.new (size 0i32))`. Supply each field once. |
| Read or write a field | `(struct:get header size)` or `header/size`. Use `(set header/size 42i32)` for a writable field. |
| Lend a struct | Use `&` / `&mut` for a `(& Header)` / `(mut Header)` parameter. |
| Allocate a struct | `Header.alloc` or `(struct:alloc Header)`. Copyable fields start zeroed. An owning struct local starts unfilled. |
| Construct an enum | `Status:Ok` or `(Status:Failed 7i32)`. Canonical form `(enum:new Status Failed 7i32)`. |
| Default a copyable enum | `Status.alloc` selects the first variant and zeroes its payload, if present. |
| Chain reads | `rows[i]/header/size.gtz` indexes, projects fields, then tests the resulting integer. |
| Declare a checked field bound | `(size (:invariant (min-val 0i32)) i32)`. `cc --check` reports violations it can prove. |

An ordinary Wove record option stores explicit presence beside its exact by-value
payload. A zero-valued or empty record can be present. Copyable payloads give
copyable options; an owning payload requires an explicit move both into `some`
and out of `unwrap` when it is already named. Fresh owning constructors and
results can enter `some` directly. Replacing an owning option evaluates the new
value before dropping the previous present payload, and scope exit drops a
payload only when present. A failed unwrap reports its written source span.

Record options currently support locals and direct Wove parameters and results,
including nested and imported record payloads. Optional record fields, array
elements, generic type arguments, references, indirect calls, callbacks, worker
endpoints and shared-library signatures remain unsupported. Native and scoped
record values retain their existing restrictions and option forms.

## Control flow

| Use | Write |
| --- | --- |
| Branch as a statement | `(if ready (then ...) (else ...))`. The `else` arm is optional. |
| Branch as a value | `(if ready (then 1i32) (else 0i32))`. The arms have the same exact type. |
| Loop while true | `(while condition (body ...))`. |
| Loop over a range | `(for (let i) (range start end) (body ...))`. Bounds are half-open and both `i32`, both `u32`, or both `u64`. |
| Loop over an array | `(for (let i item) (& data) (body ...))`. `i` is an immutable `u32` position relative to the iterated view. Omit `i` for values only. Use `&mut` for writable elements or `move` to consume an owner. |
| Leave or repeat a loop | `(break)` or `(continue)`. |
| Match an enum | `(match status (case Ok ...) (case Failed (let code) ...))`. Cover every variant or finish with `(case _ ...)`. |
| Match an integer | `(match n (case 0 ...) (case _ ...))`. Integer matches require a final wildcard. Value matches take one same-typed copyable expression per arm. |

## Imports and generics

```lisp
(use wove-file "./scanner.wove"
    (only scan (as scan_next next) (type Token) (value alphabet)))

(struct Block (generic (type T) (const N u32))
    (fields (items ([] T N))))
```

| Use | Write |
| --- | --- |
| Select a module export | `(only scan (type Token) (value alphabet))`. The path is relative to the importing file. |
| Rename an import | `(as scan_next next)`. For a type, use `(type (as Token ScanToken))`. |
| Declare generic parameters | A `(generic ...)` list can contain `(type T)` and `(const N u32)` for array extents. Other constant parameters can be `i32`, `bool`, or a fieldless enum. |
| Instantiate a type | `(specialize Block u8 4u32)` in a type position or as the type operand of `struct:new`. |
| Call a generic function | `(call (specialize identity i32) 42i32)`. A function template can also take a compile-time operation declared as `(fn Before)`. |

## Workers

Worker handlers take and return one owned array or named Wove struct. Move an existing owning job and keep borrowed and native values outside the worker boundary.

| Use | Write |
| --- | --- |
| Start and wait | `(worker:spawn-join digest (move job))`. |
| Start and collect later | `(let receipt (worker:spawn digest (move job)))`, then `(worker:join receipt)`. |
| Queue receipts | `(worker:receipt-queue digest)`, `(worker:push pending (move receipt))`, `(worker:join-all pending)`. |
| Recover a job on launch failure | `(worker:try-spawn digest pending Launch (move job))` returns a caller-declared outcome enum. |
| Reuse threads | `worker:open-pool`, `worker:try-reserve` / `worker:reserve-wait`, `worker:spawn-on`, `worker:try-close`. |
| Start reused workers on demand | `(let pool (worker:open-lazy-pool jobs waiting))`, with `u32` limits. |
| Lend submission access to a helper | `(params (submission (& worker-pool)))`, called with `&pool`. |

`worker:open-pool` retains its eager startup and two `i32` operands.
`worker:open-lazy-pool` starts no threads and reserves no thread or queue
vectors when opened. Successful reservations grow storage and start workers
according to actual demand, up to the supplied limits. A budget of one still
uses one native worker and the same submission queue. Idle workers remain
available for later batches. Zero limits or unavailable native threads produce
a null owner. A failed first worker start cannot produce a usable permit;
failed later growth may retain the existing service capacity.

The waiting limit counts queued jobs and unused permits; running jobs are
separate. Reserve before moving a job. Resolve every permit and drain every
receipt before leaving a batch boundary. `worker:try-close` reports false
while unused permits remain. Scope cleanup retires receipts and unused
permits; pool cleanup closes admission and joins workers once those
reservations are resolved. Existing strong permits and receipts can outlive
their pool owner.

A shared `(& worker-pool)` reference only grants submission access. It can
be forwarded or retained in an immutable local loan of the original pool
slot. It cannot close the pool, become a new owner, or escape through a
return, record field, function value, or C export. End a named capability's
block before moving or closing its owner. Pool, permit and receipt owners
otherwise keep their inferred types; no by-value `worker-pool` type or mutable
submission reference is introduced.

## C interop

```lisp
(bridge c-header "<stdlib.h>"
    (fn absolute (params (value i32)) (returns i32) (c-name "abs")))
(use c-header "<stdlib.h>" (only absolute))
```

| Use | Write |
| --- | --- |
| Select a native function | `(use c-header "<stdio.h>" (only puts printf))`. Choose types and values with `type` and `value` just as for Wove files. |
| Declare a bridge | `(bridge c-header "<header.h>" ...)` or use a relative project header such as `"./project.h"`. A bridge function declares a signature without a body. |
| Bind a native scalar typedef | `(type Sample (c-type "sample_t"))`. Clang classifies the underlying integer, `float`, `double`, or `long double` in the selected header and target context. The native spelling and ABI remain intact through Wove parameters, results, locals, and borrows. Native integer aliases also retain their exact identity in Wove struct fields, including records nested inside other value layouts. |
| Describe a native inline scalar field | `(struct Record (c-type "NativeRecord") (fields (words ([] Sample 4))))`. A positive literal or a native integer constant declared in the same provider supplies the extent; Clang interprets the native expression and element type in emitted C. Existing `char` and `u8` fields keep their byte access behavior. |
| Lend a C string | `(:pragma (c-ext-cstr path))` on the bridge function adapts the byte view for `path`. |
| Own a C handle | `(type File (:pragma (c-ext-owned (drop fclose))) (c-type "FILE *"))`. |
| Lend a native owner to a helper | An ordinary Wove function can take `(& File)` or `(mut File)`, then use `&` or `&mut` to forward the loan to another helper or native call. The exact defining owner type is preserved, including through import aliases. |
| Declare a native macro call | `(:pragma (c-ext-macro))` emits the declared macro invocation. Wove checks its declared Wove signature; Clang interprets the actual macro expansion, including variadic macros. |
| Export a shared-library function | Add its source to `entry.lib` in `wovec.jsonc` and mark the function `(:pragma (c-ext-export))`. |

Bridge declarations are trusted 100%, for bundled and user bridges alike. Wove checks
calls, types, arity, ownership, and lifetimes against the declared Wove bridge.
Native type spellings are opaque. It does not compare bridge declarations with
C headers, prototypes, macro shapes, or record layouts. Clang diagnoses native
mismatches while compiling the emitted calls; C-legal conversions can succeed.
The legacy `c-ext-optional` and `c-ext-prototype` annotations perform no native
availability or compatibility audit. `cc --check` checks the Wove graph and the
native facts required for lowering, without validating bridge correctness.

Native inline extents may also name a native `(const COUNT i32)` or an admitted
native integer constant alias in the field's defining provider, as in
`(bytes ([] u8 COUNT))`. The selected header, target, flags and profile supply
the C integer constant expression; it must be positive and no greater than
`UINT32_MAX`. Entry-module import renames retain the original C spelling.
Bridge-local value imports are tracked separately in #1340.

Native inline fields support immediate `len`, `get`, and `set` operations on
the original record storage. Scalar typedef elements retain their nominal
identity, selected native size and C qualifiers. Stores require mutable Wove
storage; Clang also enforces the native declaration's qualifiers. A field view
cannot escape into a binding or a call argument.

Native owner parameters borrow the caller's resource for the call. Shared loans
permit reads; mutable loans require writable ownership and exclude overlapping
loans. The same rules apply to managed native storage: helpers borrow the active
object at its original address. Missing handles and inactive storage are checked
before entering the helper. A borrowed parameter cannot copy, consume, destroy,
initialize or replace ownership, or return an escaping reference. The caller
retains responsibility for the owner's lifetime and exactly one destruction.

Before `bin` publishes a shared library, the selected Clang toolchain validates the
complete generated public header in the build's C standard and in C++20. The C
check uses the actual emitted native declarations, project headers, runtime and
macro environment. The C++ check requires a self-contained consumer header. It
preserves target, ABI, sysroot and header-search settings, without forcing C
implementation headers, macro files or precompiled C state into the consumer.
Both checks require the header itself to declare every advertised name after
preprocessing. A macro that renames an export is rejected even if another native
header already declares its original name. Validation runs once per consumer
mode for the complete header.

Public names must be unique and must not claim Wove's generated or runtime
namespace, or the native symbol of a selected bridge. Renaming an import in
Wove, or giving its bridge declaration a `c-name`, does not change that native
symbol. A compatible prototype still counts as a collision. Bundled and project
bridges follow the same rule.

Choose application-specific public identifiers. Authors must also respect C and
C++ reserved identifiers, including leading underscores at file scope and
standard-library external names. Clang can accept a compatible redeclaration or
link an interposing definition, so successful validation does not establish that
an arbitrary external name is available to every consumer.

A validation failure forwards Clang's diagnostics and preserves the previous
shared library, public header and retained C. The `cc` command emits C without
publishing a shared-library header; these consumer checks run when `bin` builds
the library.

See the [native bridge contracts](https://github.com/wove-lang/wove/blob/441100e53b916fe12accbfea89a0cfc66af8c41c/LANGUAGE.md#c-interop) and [shared-library ABI](https://github.com/wove-lang/wove/blob/441100e53b916fe12accbfea89a0cfc66af8c41c/LANGUAGE.md#shared-libraries) for exact signatures and lifetimes.

## Commands

| Command | Use |
| --- | --- |
| `wovec bin hello.wove -o ./hello` | Build an executable. |
| `wovec cc -o ./hello hello.wove` | Emit C to `.wovec-cache/default/hello/bin/main.c` with the default profile. |
| `wovec cc --check --human hello.wove` | Check without emitting C. `--human` renders diagnostics for the terminal. The default is JSON Lines. |
| `wovec fmt hello.wove` | Format a file in place. |
| `wovec test checks.wove` | Run inline tests from the entry and its reachable modules. |
| `wovec test checks.wove --list` | List the discovered test files and function names. |
| `wovec inspect declaration hello.wove 18` | Query an authored declaration at a UTF-8 byte position as JSON. Add `--checked` for checked function signatures. [Query scope and workflow](stage-2/driver/inspect/README.md). |
| `wovec inspect references hello.wove 18` | Query exact checked named-function references; `callers` and `callees` retain static call sites. |
| `wovec help`, `wovec help bin` | Show the command list or options for one command. |

For `bin`, `cc`, `fmt` and `test`, set `"time": true` in a project profile to
report phase and total wall time on stderr. Named profiles inherit omitted
settings from the default profile. An explicit `--time` enables the same report
even when the selected profile sets false. Timing follows the effective human
diagnostic setting; otherwise it uses JSON. Help and version bypass project
configuration and accept explicit `--time`.

From a compiler checkout, use `build/wovec` if `wovec` is outside your PATH.
