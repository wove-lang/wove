<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# wove quick reference

Short syntax, rules and examples—not a design rationale. Detailed constraints and edge cases belong in the [language notes](docs/language-notes.md).

[Quick start](#quick-start) · [Forms and metadata](#forms-and-metadata) · [Bindings and functions](#bindings-and-functions) · [Numbers](#numbers) · [Text and bytes](#text-and-bytes)

[Arrays and borrows](#arrays-and-borrows) · [Structs and enums](#structs-and-enums) · [Control flow](#control-flow) · [Imports and generics](#imports-and-generics) · [Workers](#workers) · [C interop](#c-interop) · [Commands](#commands)

## Quick start

Save as `hello.wove`, then run `wovec build hello.wove -o ./hello` and `./hello`.

```lisp
(module hello
    (@doc "Print a greeting through the C standard library.")
    (use c-header "<stdio.h>" (only puts))
    (let greeting "Hello, wove")

    (fn main (params (argv &[]&[]u8)) (returns i32)
        (@doc "Return 1 if printing fails.")
        (body
            (let status (call puts &greeting))
            (return (if status.ltz? (then 1i32) (else 0i32))))))
```

### Program entry

| Form | Meaning |
| --- | --- |
| `(fn main (params (argv &[]&[]u8)) (returns i32) ...)` | Shared argument byte views; return the process exit status. |
| `argv.len`, `argv[0u32]`, `argv[1u32]` | Argument count, executable name when present, first user argument. Rows exclude trailing NULs. |

## Forms and metadata

One named `module` per UTF-8 file. Names are case-sensitive C identifiers. Names are required where declared. Metadata heads start with `@`. Metadata may appear anywhere among a form’s direct children and attaches to that form; it does not count as an ordinary operand.

| Write | Meaning |
| --- | --- |
| `(module math ...)`, `(fn twice ...)` | Named declarations. |
| `(@doc "Return the doubled value.")` | Documentation attached to a form. |
| `(@expect (tests "math/twice.wove") (issues "gh:owner/repo:42"))` | Test paths under `tests/` and issue links; either group is optional. |
| `(@pragma (cfg (flag trace)))` | Select when `--define trace` is present; `trace=0` is still present. |
| `(@pragma (cfg (all (os "macos") (arch "aarch64"))))` | Target selection; also `os_min`, `os_max`, `not`, `any`, `test`. |
| `(@pragma (test))` | Test function: `(params)` and `(returns void)`. |
| `(group (@doc "One sequence.") ...)` | Active declarations or statements share the surrounding scope; groups may nest and carry `cfg`. |
| `(disabled (@doc "Why this is disabled.") ...)` | Retain forms without semantic checking. |

## Bindings and functions

```lisp
(fn twice (params (value i32)) (returns i32)
    (@doc "Double an i32 with wrapping addition.")
    (body (return (value.add value))))
```

| Write | Rule |
| --- | --- |
| `(let count 3i32)`, `(let-mut count 3i32)` | Immutable or writable local; module `let` is an immutable constant/static byte view. |
| `count`, `(count.set 4i32)` = `(set count 4i32)` | Read the nearest binding; replace writable storage with the same type. Scope starts after the initializer. |
| `(fn name (params ...) (returns T) (body ...))` | Each signature/body form exactly once; keep `(params)` when empty. |
| `(call twice 21i32)`, `(return value)`, `(return)` | Exact argument/result types; a non-void result needs a value context. |
| `(type Unary (fn-type (params i32) (returns i32)))` | Callable type alias; named and inline types work in parameters, fields, and arrays. |
| `(fn-ref twice)`, `(call f 21i32)` | Take/call a Wove or eligible native function value. `call` resolves bindings before named functions. |

## Numbers

Operators use `type:operation`: `(u32:lt? width 256u32)` = `(width.lt? 256u32)`; `(u32:inc width)` = `width.inc`. [Bound rules](docs/language-notes.md#integer-bounds).

| Use | Types, words or examples |
| --- | --- |
| Integers | `i8/u8`, `i16/u16`, `i32/u32`, `i64/u64`, `i128/u128`, `i256/u256`. Wide types require target support; 256-bit requires C23 `_BitInt(256)`. |
| Floats | `f16`, `f32`, `f64`, `f80`, `f128`, subject to target format support. |
| Typed literals | `-3i32`, `0xffu8`, `0b1100_0011u8`, `1_000u64`, `1.5f32`; canonical `(i32 -3)`. |
| Bounds | `u32:MIN`, `u32:MAX`, `i32:MIN`, `i32:MAX`: constants of exactly the named type. |
| Another type's maximum | `u64:MAX-U32`, `u32:MAX-I32`. Uppercase bound type; its entire maximum must fit the result type. |
| Integer literal receiver | `(1u64.shl shift)`, `(-1i32.sub value).to-u32`, `1u32.inc` or `(1u32.inc)`; the explicit integer suffix fixes the receiver type. |
| Expression receiver | `((a.add b).add c)`, `(call next).inc.to-u32`; the dot touches the closing `)`. |
| Unary result-head chain | `(:or.to-u32 a b)` = `(:to-u32 (:or a b))`; all written operands belong to the base operation. |
| Inferred type operation | `(:to-u32 (call size))`, `(:add offset adjustment)`; the first operand selects the existing operation family. |
| Wrapping arithmetic | `add`, `sub`, `mul`, `inc`, `dec`. |
| Checked arithmetic | `add-checked`, `sub-checked`, `mul-checked` trap on overflow; `div`, `rem` trap on zero divisors. |
| Recoverable arithmetic | `(u32:try_add a b (&mut out))` returns `bool`; also `try_sub`, `try_mul`, `try_div`, `try_rem`. Failure preserves `out`. |
| Integer comparison | `eq?`, `ne?`, `lt?`, `lte?`, `gt?`, `gte?`; zero forms `eqz?`, `nez?`, `ltz?`, `ltez?`, `gtz?`, `gtez?` and marked `not-` variants such as `not-lt?`. |
| Flat scalar operations | `(:or a b c)`, `(:add a b c)`, `(i32:div a b c)`; supported arithmetic/bitwise and Boolean `and?`/`or?` forms accept at least two operands as a binary left fold. |
| Boolean-result operations | `eq?`, `ne?`, `lt?`, `lte?`, `gt?`, `gte?`; integer zero forms `eqz?`, `nez?`, `ltz?`, `ltez?`, `gtz?`, `gtez?` and existing `not-` variants. Typed `(u32:gte? a b)`, inferred `(:gte? a b)` and receiver `(a.gte? b)` forms share the same operation. The `?` is required; `ge?` / `le?` / `not-eq?` also work. |
| Integer bits | `and`, `or`, `xor`, `not`; `shl`, `shr`, `rotl`, `rotr` take `i32` counts; `clz`, `ctz`, `popcnt` return `i32`. |
| Integer conversion | `(int:convert u8 value)`, `(u8:from-u32 value)`, `value.to-u8` check range and trap on failure. `(u8:fits value)` tests it. |
| Endian bytes | `to-le-bytes`, `to-be-bytes` produce fixed bytes; `from-le-bytes`, `from-be-bytes` require exact-length shared bytes. |
| Float operations | `add`, `sub`, `mul`, `div`, `neg`; `eq?`, `ne?`, `lt?`, `lte?`, `gt?`, `gte?`. |
| Float conversion | `(f64:from-f32 x)` widens; `(i32:from-f64 x)` truncates toward zero and checks range. `from-bits` / `to-bits`: `f16/u16`, `f32/u32`, `f64/u64`. |
| Booleans | `true`, `false` (also `(bool true)`, `(bool false)`), `bool:not?`; `bool:and?` and `bool:or?` short-circuit. `bool:eq?` / `bool:ne?` compare two bools eagerly; inferred and receiver forms work too. |

`true` and `false` are reserved as value-binding names; type and field names retain their ordinary identifier rules.

## Text and bytes

| Write | Value |
| --- | --- |
| `(let line "one\ntwo")` at module scope | Static `&[]u8`; JSON escapes plus `\0`. Lend with `&line`. |
| `` `raw text` `` | Multiline raw bytes; double an interior backtick to include it. |
| `'A'`, `'\n'`, `'\x41'` | An `i32` byte; `(u8 '\n')` gives `u8`. |
| `(let asset (embed "./data.bin"))` | Static bytes, embedded at compile time relative to the defining file. |

## Arrays and borrows

Counts, capacities, indices, range endpoints and indexed-loop positions are `u32`. Indexing checks bounds; ranges are half-open. [Detailed storage and lifetime rules](docs/language-notes.md#arrays-and-borrows).

A direct array operand literal can omit `u32`: `data[4]`, `&data[0..3]`,
`([]:alloc u8 4)` and `(data.reserve 8)`. Bindings and computed operands still
need exact `u32` types; element values and function arguments keep their own typing.

| Type | Meaning |
| --- | --- |
| `[]T` = `([] T)` | Growable owner. Prefixes nest: `[][]u8`, `[](& u32)`. |
| `[]T{N}` = `([]T N)` = `([] T N)` | Inline fixed layout; exact `u32` extent or generic constant. |
| `&T` = `(& T)` | Shared reference/view: `&Header`, `&[]u8`, `&([] u8 4u32)`; helper primitive formal `&i32` reads its pointee. |
| `(mut T)` | Exclusive reference/view: `(mut Header)`, `(mut []u8)`. |
| `&[]&[]u8` | Shared array of shared byte views; the entry argument type. |

| Use | Write / rule |
| --- | --- |
| Allocate / initialize | `([]u8:alloc count)` = `([]:alloc u8 count)`; `(([]u8 2):new 1u8 2u8)`, `:repeat`. Allocation zeroes copyable slots; owning slots start unfilled. |
| Read / count | `data[i]` = `([]:get data i)`; `data.len`. |
| Write | `(data.set i value)` = `([]:set data i value)`. |
| Clone a shared owner | `(struct:clone Handle &owner)` retains the read-only array of a single-field `(@pragma (shared))` record. |
| Shared identity | `(:same? Handle &left &right)` or `(struct:same? Handle &left &right)` tests whether two handles share one allocation. |
| Scoped loan | `(struct:scope Lease (fn-ref dispatch) &executor &config)` waits for every clone of a `(@pragma (shared) (scoped-loan))` handle. Read with `(struct:visit Lease (fn-ref read) &lease (&mut state))`. |
| Disjoint loans | `(struct:scope Range (fn-ref dispatch) &executor (&mut items))` lends a slice through `(@pragma (shared) (scoped-items))`. `(struct:claim Range (fn-ref update) &range &config)` returns false on exhaustion. Use `(scoped-item)` for one mutable record. |
| Take an array-owning record | `(struct:try-take T (&mut frame))` returns an optional owner and installs empty arrays on success. |
| Restore or replace a record | `(struct:replace T (move value) (&mut frame))` returns the displaced owner. |
| Replace / return old | `(data.replace i value)` = `([]:replace data i value)`; keeps the same live slot. |
| Resize | `[]:capacity`, `[]:reserve`, `[]:push`, `[]:remove`, `[]:truncate`. Remove transfers a slot and shifts the tail. |
| Recover from failure | `[]:try-alloc`, `[]:try-reserve`, `[]:try-push`, `[]:try-extend`, `[]:try-copy-from`, `[]:try-slice`. |
| Shared / exclusive loan | `&data` = `(& data)`; `(&mut data)` requires writable storage. |
| String argument | For a parameter of type `&[]u8`, write `(call length "abc")`. For named storage, write `(call length &text)`. |
| Borrow a place/expression | `&row/bytes`, `&rows[i]/field`, `&(struct:get row bytes)`; the whole operand is borrowed and evaluated once. Keep `(& operand)` for metadata. |
| Lend a range | `&data[start..end]` = `&([]:range data start end)`; both endpoints are required `u32`, half-open. |
| Return a view | `(returns &[]u8 (from bytes))`: the named parameter supplies the loan. |
| Rebind a shared descriptor | `(let-mut window &bytes)`, `(set window &other)`; backing stays shared. |
| Required output descriptor | `(out (mut &[]u8) (from input) (writes always))`; pass `(&mut window)` to a direct Wove helper. |
| Optional output descriptor | `(out (optional (mut &[]u8)) (from input) (writes always))`; pass `(optional:none (mut &[]u8))` or `(optional:some (&mut window))`; write with `(set out.unwrap &input)`. |
| Transfer ownership | `(move data)` invalidates the original place; scope exit drops remaining owners. |
| [Record cleanup](docs/language-notes.md#record-cleanup) | `(@pragma (drop dispose))` on a move-only record calls `dispose` with an exclusive reference before field cleanup. |
| Loan lifetime | Direct call borrow: through the call. A named borrow: through its block; overlapping mutation/move conflicts. |
| Optional owner | `(optional:none []u8)`, `(optional:some (move data))`, `result.is-null`, `(move result.unwrap)`. |
| Optional value | `(optional i32)`, `(optional Item)`, `(optional:some value)`, `value.none?`, `value.some?`, `value.unwrap`; locals, direct parameters/results, fields and array elements. [Limits](docs/language-notes.md#record-options). |
| Optional exclusive view | `(optional (mut []u32))`; fresh `optional:none`/`optional:some`, named `(move option)`, nonconsuming `option.none?`, consuming guarded `option.unwrap`; direct helpers and immutable locals. [Limits](docs/language-notes.md#record-options). |
| Optional shared range | `[]:try-slice` takes a `u32` offset/length; test `view.none?` before borrowing `view.unwrap`. Empty and absent differ. |

## Structs and enums

```lisp
(struct Header (fields (size i32)))
(enum Status (variants (Ok) (Failed i32)))
(let-mut header (Header:new (size 0i32)))
(set header/size 42i32)
(let result (Status:Failed header/size))
```

| Use | Write / rule |
| --- | --- |
| Construct a struct | `(Header:new (size 0i32))` = `(struct:new Header (size 0i32))`; each field once. |
| Read / write a field | `header/size` = `(struct:get header size)`; `(header/size.set 42i32)` = `(set header/size 42i32)`. |
| Lend a struct | `&header` / `(&mut header)` for `&Header` / `(mut Header)`. |
| Retain a shared struct reference | `(struct Holder (fields (link &Leaf)))`; initialize explicitly. Copies retain the referent loan; the shared pointee stays readonly. |
| Retain an exclusive borrow | `(struct Window (fields (bytes (mut ([] u8)))))`; initialize every field, transfer the whole Carrier with `move`. [Rules](docs/language-notes.md#move-only-borrowed-carriers). |
| Return a Carrier reborrow | A nonconsuming `(mut Window)` source can supply `(returns (mut ([] u8)) (from window))`; the result retains its actual parent. |
| Return the same Carrier target | `(returns &Window (from window))` from `&Window` or `(mut Window)`; `(returns (mut Window) (from window))` requires `(mut Window)`. |
| Allocate a struct | `Header:alloc` = `(struct:alloc Header)`; copyable fields zeroed, owning locals unfilled. |
| Fieldless enum ordinal | `(enum:ordinal status)` returns the zero-based variant position as `u32`. |
| Construct an enum | `(Status:new Failed 7i32)`, `Status:Ok`, `(Status:Failed 7i32)`; canonical `(enum:new Status Failed 7i32)`. |
| Default a copyable enum | `Status:alloc`: first variant, zeroed payload. |
| `(:eq? state State:Ready)` / `(:ne? state State:Empty)` | Equality and inequality for values of the same fieldless enum type; receiver forms also work. |
| Chain reads | `rows[i]/header/size.gtz?`: index, field path, typed operation. |
| Checked field bound | `(size (@invariant (min-val 0i32)) i32)`; `check` reports provable violations. |

Use `:` for operations on a type and `.` for operations on a value. Type `.new` and
`.alloc` are rejected. If an enum declares a variant named `new` or `alloc`, the
matching colon shorthand is ambiguous; use explicit `(enum:new Status new)` or
`(enum:alloc Status)` to select the intended canonical operation.

## Control flow

| Use | Write / rule |
| --- | --- |
| Statement / value branch | `(if ready (then ...) (else ...))`; statement `else` optional, value arms same exact type. |
| While | `(while condition (body ...))`. |
| Range loop | `(for (let i) (range start end) (body ...))`; half-open, matching `i32`, `u32` or `u64` bounds. |
| Array loop | `(for (let i item) &data (body ...))`; immutable `u32` index relative to view. Omit `i` for values only; `&mut` writes, `move` consumes. |
| Loop control | `(break)`, `(continue)`. |
| Enum match | `(match status (case Ok ...) (case Failed (let code) ...))`; exhaustive or final `(case _ ...)`. |
| Integer match | `(match n (case 0 ...) (case _ ...))`; final wildcard required. Value matches: same-typed copyable arms. |

## Imports and generics

```lisp
(use wove-file "./scanner.wove"
    (only scan (as scan_next next) (type Token) (value alphabet)))
(struct Block (generic (type T) (const N u32)) (fields (items ([] T N))))
```

| Use | Write / rule |
| --- | --- |
| Local library | `(use wove-lib "lib:hashing/blake2b" (only blake2b))`; shared `wovec.jsonc` has `"paths": {"lib": "vendor/wove-lib"}`. |
| Directory import | Both `(use wove-lib "lib:hash/blake2b" (only blake2b))` and `(use wove-file "./hash/blake2b" (only blake2b))` select `blake2b/blake2b.wove` under their respective `hash/` directories. |
| Select exports | `(only scan (type Token) (value alphabet))`; paths relative to importing file. |
| Rename an import | `(as scan_next next)`, `(type (as Token ScanToken))`. |
| Generic parameters | `(generic (type T) (const N u32))`; constants can also be `i32`, `bool`, fieldless enums. Compile-time operations: `(fn Before)`. |
| [Thread capabilities](docs/language-notes.md#thread-capabilities) | `(generic (type Job Send) (type Context Sync) (type T Send Sync))`. |
| Typed operation | `(fn Before (fn-type (params T T) (returns bool)))` inside `generic`; checked when specialized, even if unused. |
| Specialize | Type: `(specialize Block u8 4u32)`; call: `(call (specialize identity i32) 42i32)`. Composite type argument: `(specialize Cell (optional i32))`. |

Bind receiver operations in the calling module. The first parameter of
each function supplies the receiver and its borrowing mode.

```lisp
(impl Point (fn shift translate))
(p.shift 2i32)

(impl (specialize HashMap u32 i32)
    (fn len (specialize hash_map_len u32 i32))
    (fn insert (specialize hash_map_insert u32 i32 hash equal)))
(let added (map.insert 1u32 42i32))
(let count map.len)
```

A trait binds operations to ordinary functions at compile time. Import a
contract with `(only (type Counter))` and write the `impl` where you use it.

```lisp
(trait Counter
    (type Result)
    (fn init (params) (returns Self))
    (fn update (params (self (mut Self)) (n i32)) (returns void))
    (fn finish (params (self Self)) (returns Result)))

(impl Counter State
    (type Result i32)
    (fn init initial)
    (fn update plus)
    (fn finish read))

(let-mut s (State:init))
(s.update 41i32)
(let result s.finish)
```

Trait and inherent methods allow hyphens and a final `?`. Bind `(fn is-open? is_open)` in the `impl` and call `state.is-open?`.

## Workers

Import the [worker modules](docs/language-notes.md#worker-pools) with `use wove-file`.
With the [pool bindings](docs/language-notes.md#worker-pools), these examples use a `Send` job and result and a `Sync` context.

| Operation | Example |
| --- | --- |
| Start a dedicated thread | `(let ticket (call (specialize spawn Job Result digest) (move job)))` |
| Check admission | `(call (specialize accepted Job Result) &ticket)` |
| Collect an accepted job | `(call (specialize finish Job Result digest) (move ticket))` |
| Recover a refused job | `(call (specialize recover Job Result) (move ticket))` |
| Open a pool on demand | `(Worker:open-lazy-pool 4u32 8u32)` returns an optional pool. |
| Map in input order | `(pool.map &context (move jobs) 4u32)` |

## C interop

```lisp
(bridge c-header "<stdlib.h>"
    (fn absolute (params (value i32)) (returns i32) (c-name "abs")))
(use c-header "<stdlib.h>" (only absolute))
```

Bridges are trusted declarations. Wove checks the declared Wove contract; Clang checks native semantics. Bundled/user bridges follow identical rules. [Detailed contracts and shared-library rules](docs/language-notes.md#c-interop).

| Use | Write / rule |
| --- | --- |
| Select native exports | `(use c-header "<stdio.h>" (only puts printf))`; `type` / `value` selectors also work. |
| Share native functions, values and types between bridges | Use `(re-export c-header "<arpa/inet.h>" (only htonl htons))`, `(re-export c-header "<stddef.h>" (only (value NULL)))` or `(re-export c-header "<pthread.h>" (only (type Mutex)))`. |
| Declare a bridge | `(bridge c-header "<header.h>" ...)` or `"./project.h"`; signatures without bodies. |
| Native-only prerequisite | Inside a bridge: `(include c-header "<header.h>")`; includes before that bridge's header without importing a Wove provider. |
| Native scalar typedef | `(type Sample (c-type "sample_t"))`; exact native identity/ABI. |
| Forward a native type | Inside a bridge: `(type PublicName ImportedName)` publishes the visible native type's canonical identity; imports stay private. |
| Scoped native value | `(type Cursor (@pragma (c-ext-scoped)) (c-type "cursor_t"))`; direct by-value loans require `(returns Cursor (from input))`. Original mutable source views retain exclusive restrictions. |
| Scoped native pointer | `(type Cursor (@pragma (c-ext-scoped pointer)) (c-type "char *"))`; `cursor.is-null` or `(:is-null cursor)` returns bool and retains its lenders. |
| Native continuation | `(state (@pragma (c-ext-resume)) (mut State) (from input) (writes always))` reserves an opaque slot. Resume with null input only on the direct non-null result edge. |
| Read-only native field | `(seconds (@pragma (c-ext-readonly)) Time)` permits scalar reads only. |
| Scoped native field | `(data (@pragma (c-ext-scoped-field)) Cursor)` in a nonowning native `struct` retains the exact scoped pointer's lenders through construction, copies, field assignment and initialized arrays. Nested native value members retain them transitively. |
| Typed native null | `(Cursor:null)` constructs a null value of that exact scoped pointer alias, without backing, lenders or ownership. |
| Native scoped output | `(out (mut Cursor) (from input) (writes always))` replaces an initialized `(&mut cursor)`; `(writes maybe)` retains both possible lenders. `c-ext-nullable out` permits native `null`. |
| Terminated cursor | `(type Cursor (@pragma (c-ext-scoped pointer) (c-ext-cstr-cursor)) (c-type "char *"))` checks the suffix at `(Cursor:at (&mut bytes) index)`. Copy a live cursor with `(native:copy-cstr value)`. |
| Original byte cursor | `(type Cursor (@pragma (c-ext-scoped pointer) (c-ext-byte-cursor)) (c-type "const char *"))`; `(Cursor:at &input index)` or `(Cursor:at (&mut input) index)` constructs an original byte/character boundary at a `u32` index in `0..=input.len`. Mutable sources retain an exclusive loan. |
| Native interior position | `(@pragma (c-ext-interior-result input))` or `(c-ext-interior-output out input)` promises an original shared byte/character window. Direct results also support shared integer views checked through zero or by an explicit count. `(native:position cursor &input)` returns `(optional u32)`. |
| Conditional cursor output | `(c-ext-interior-output end text (when base (range 2 37) 0))` proves a write to a present slot for literal bases 2 through 36 or 0. |
| Native inline field | `(struct Record (c-type "NativeRecord") (fields (words ([] Sample 4))))`; immediate `len`/`get`/`set`, no escaping view. |
| Byte access | `(@pragma (c-ext-bytes buffer count))`; `c-ext-bytes-nonpositive buffer count` checks zero accessed bytes for a nonpositive count. |
| Non-null byte backing | `(c-ext-nonnull buffer)` or `(c-ext-nonnull left right)` requires original bounded `u8` backing even at zero count; extent and permissions stay unchanged. |
| Native query | Mark an integer-field struct with `(c-ext-query-record)` and the writer's formal with `(prior (@pragma (c-ext-zero-output)) (mut Action))`. Test the direct call for zero before reading fields. |
| Bounded native query | Combine `(c-ext-bounded-query)` on an integer-field struct with `(c-ext-zero-output)` on the storage formal and `(c-ext-bounded-output address length)` on the writer. For an optional pair use `(c-ext-nonnegative-output)` with `(c-ext-nullable-bounded-output address length)`. On proven success, read complete fields within the offered and returned bytes. |
| Native text inputs | Pair `(c-ext-variadic ...)` and `(c-ext-terminated-tail)` to mix promoted scalars with synchronous zero-terminated copies of shared native integer views. |
| Native scalar outputs | Pair `(c-ext-variadic ...)` and `(c-ext-scalar-outputs)`. Pass distinct initialized scalar locals, as in `(call sscanf "42" "%d" (&mut number))`. Match every conversion to its exact native destination. |
| Native record argument | `(params (value Pair))`; pass a complete non-owning native record by value under its declared C ABI. |
| Concurrent native access | [`(c-ext-thread-safe)` on a fixed function and `(c-ext-thread-local)` on a scalar lvalue](docs/language-notes.md#concurrent-native-callbacks). |
| Asynchronous callback | `(c-ext-callback-async action)` requires a direct `void(void)` receiver with a restricted [call graph](docs/language-notes.md#asynchronous-native-callbacks). Add `(c-ext-nullable action)` to allow `null`. |
| Concurrent callback | `(c-ext-callback-thread run)` accepts a direct `(fn-ref work)` whose reachable Wove helpers pass the thread entry check. |
| Raw thread termination | Pair `(c-ext-thread-root)` on a concurrent launch with `(c-ext-thread-exit)` in the same bridge. [Caller restrictions](docs/language-notes.md#explicit-native-thread-termination) |
| Intrusive list | Declare opaque `(c-ext-link-slot)` storage. Pair `(c-ext-request link)` with `(c-ext-request predecessor)` and remove each member with `(c-ext-request unlink)`. |
| Native allocation root | Declare an opaque `(c-ext-root-slot)` record. Mark the slot formal with `(c-ext-request root-insert)`, `root-observe`, `root-remove` or `root-destroy`. |
| Copy a stored key | Declare `(c-ext-cstr-keys)` on the root and `(c-ext-cstr-slot)` on an immediate result or `(c-ext-cstr-slot Node)` on the visitor signature. Use `(native:copy-cstr node)` in the visitor. A synchronous `(c-ext-cstr-pair)` comparator can copy either key directly. |
| Unusable native result | A fixed native scoped pointer function with `(c-ext-discard-result)` can only be called as a direct statement. |
| Signed handle | `(c-ext-integer-obligation)` on a fieldless native record. Bind with `let`, test `key.ltz?`, then use `(c-ext-request observe)` or `(c-ext-request discharge 0)` on the live value. |
| Explicit handle | `(c-ext-obligation)` on an opaque record. Use `(c-ext-request acquire 0)`, `(c-ext-request discharge 0)` or `(c-ext-request discharge-output OK)` on the first formal and test the call directly. |
| Readonly record callback | A `c-ext-callback-sync` input can use `(fn-type (params &Pair &Pair) (returns i32))` for a complete independent native record; direct `fn-ref` receiver, exact readonly type, ordinary native field reads. |
| C-string parameter | `(@pragma (c-ext-cstr path))` on the bridge function. |
| Copy a thread-local native record | `(native:copy-record (call getgrnam &name))` uses the declared `c-ext-thread-local-record` layout and outcome. |
| Bounded native record | Pair `(c-ext-bounded-as Pointer (kind TAG) (length bytes))` on a record with `(c-ext-bounded-input ptr count records)` on its reader. The length member clause is optional. |
| Measured native record | Guard an inline field with `(nonempty-cstr path)` in `c-ext-bounded-as`. A unary producer marks its shared parameter with `(c-ext-record-length)`. Pass the same local to the consumer and the direct measurement. |
| Native object size | `(native:sizeof &record)` gives the complete native local’s size in bytes as `u64`. |
| Native allocation end | `(native:end (&mut allocation) size)` lends the aligned one-past address to a declared `(c-ext-request end-address 16)` parameter. Use the original allocation count. |
| Native static control | Module-level `(let ready (native:static PTHREAD_ONCE_INIT))` lends `&ready` to synchronized native calls. |
| Copy typed text | `(c-ext-terminated-result input)` on a borrowed suffix, terminated destination, resumable token or independent native owner gives `native:copy-cstr` the named view’s element type. |
| Copy terminated native text | `(@pragma (c-ext-cstr-result))` permits `(native:copy-cstr (call getenv &key))`. |
| Copy a selected text result | Pair a `c-ext-text-selector` formal with a `c-ext-text-choice` constant for `(native:copy-cstr (call nl_langinfo RADIXCHAR))`. |
| Copy inline text from a borrowed record | `(@pragma (c-ext-cstr-field d_name d_reclen))` grants `(native:copy-cstr (call readdir (&mut directory)) d_name)`. For shortened records use `(c-ext-cstr-field d_name d_reclen d_namlen)`. |
| Terminated original view | `(@pragma (c-ext-cstr-view text))`; shared or exclusive `u8`/authored native `char` view contains NUL within its extent. A separate `c-ext-bytes` bound on `u8` is independent of termination. Unbounded views may declare explicit nullability. |
| Macro-optional original interval | Use `(when-defined-bit flags NATIVE_CONST)` in `c-ext-cstr-end` to retain the ordinary NUL-view fallback when that native macro is absent. |
| Initializer-selected array access | Declare `(c-ext-init-bit ignored Flags NATIVE_CONST)` on managed storage and add `(c-ext-capture-init-bit object ignored flags)` to its success-selected initializer. `(c-ext-array output count (unless-init-bit object ignored))` suppresses only that count obligation for matching successful evidence. `(c-ext-nullable-when-no-access output)` permits null only when all selected access is empty. |
| First-record original interval | Add `(c-ext-cstr-range text (first records start end) (when-bit flags NATIVE_CONST))` to a readonly `c-ext-cstr-view` and ordinary counted native record array. Selected access requires a present first record even at count zero; offsets retain full native width and original source base. `when-defined-bit` permits the ordinary fallback when its macro is absent. |
| Conditional original interval | Add `(c-ext-cstr-end text object endpoint (when-bit flags NATIVE_CONST))` to a readonly `c-ext-cstr-view` on a fixed storage initializer. A selected native bit replaces NUL scanning with a proved original `[text, endpoint)` window; unproved selected calls trap before native entry. |
| Owned handle | `(type File (@pragma (c-ext-owned (drop fclose))) (c-type "FILE *"))`. |
| Retained allocation | Use `(c-ext-request aligned-allocation)`, `(c-ext-request retain-allocation granule)` and `(c-ext-request end-retention)` for a checked byte extent reserved through successful destruction. |
| Qualified storage | Mark an initializer formal with `(c-ext-qualified-init)` and a shared reader with `(c-ext-qualified-read)`. Shared reads and `(c-ext-preserves-qualification)` keep the proof. A setter marked `(c-ext-qualifies-when selector CONSTANT)` restores it on proven zero with that direct constant and the original initializer. |
| Query a captured pair | Mark a storage initializer formal with `(c-ext-query-origin)`. A `(c-ext-query-pair)` pointer output from shared storage and its following native count require proven zero status. |
| Read diagnostics after initialization | `(c-ext-init-read object)` on a fixed native function’s `&Storage` formal permits reads after a completed successful or failed initialization attempt; add `c-ext-nullable` for explicit `null`. |
| Managed native scalar field | Combine native `struct` fields with `c-ext-owned ... storage`; `owner/field` reads the declared scalar from the active native object. |
| Prepare a borrowed native field | Add `(c-ext-prepare-field endpoint)` to a managed storage `struct`; `(set owner/endpoint (Cursor:at &input index))` writes the exact scoped pointer while the original local owner is inactive. |
| Read prepared native storage | Combine `(c-ext-init-read object)` with `(c-ext-prepared-read object endpoint (when selector NATIVE_CONST))` on the same fixed raw native function. An exact native constant argument and current constructed cursor member can admit the original prepared storage before initialization. |
| Native array call bound | `(c-ext-array buffer COUNT)` accepts a literal, integer value parameter, original mutable integer reference or selected native integer constant/exact read-only expression macro. DATA may be shared or writable independently. Parameter names win; imported constant aliases keep the original C name. Present capacity is checked before C without narrowing. Add `(c-ext-nullable buffer)` on a fixed prototype to also accept explicit `null`. |
| Select record or native integer storage | Add `(c-ext-array-selects level name value (SOL_SOCKET SO_LINGER Linger))` to `(c-ext-array value length)` to allow a matching object loan with its exact byte size. Use `(one-of TypeA TypeB)` in the type slot for alternatives. |
| Capped native array access | `(c-ext-array buffer count (cap 3) (negative cap))` requires `min(count, 3)` elements for nonnegative counts and 3 for negative counts. The original by-value count reaches C unchanged; nullability is separate. |
| Positive array count | With `(c-ext-array buffer count)`, put `(@pragma (c-ext-positive-count))` on the buffer formal. A present view requires a positive by-value count within its length. |
| Native array spare capacity | Pair `(c-ext-array buffer count)` with `(c-ext-array-spare buffer count N)` on a fixed function. Writable present DATA must contain N initialized elements beyond the initial named prefix; N is an unsigned u32 decimal literal. |
| Native element width | `(c-ext-element-size buffer width)` checks the original integer `width` against target-native element size. |
| Readonly callback sources | `(c-ext-callback-source compare (object key) (element buffer))` names ordered outer sources for exact readonly callback inputs. |
| Native linear search | `(specialize lfind K T)` reads a shared base; `(specialize lsearch T)` takes a writable base with one initialized spare slot and the same T for key/elements. Both take key/base/mutable-count/width/comparator and borrow the base. Only `lfind` supports `native:position` for integer elements. |
| Native collections | `(specialize qsort i32)` takes base/count/width/comparator; `(specialize bsearch i64 i32)` takes key/base/count/width/comparator and returns an opaque `SearchResult` supporting `native:position` for integer elements. |
| Explicit zero-access promise | `(c-ext-array-zero-access buffer)` promises no access through `buffer` and no callback invocation when its named count is zero; only then may its element-width check be conditional. |
| Null only at zero count | Pair `(c-ext-nullable-when-zero buffer count)` with `(c-ext-array buffer count)` on a fixed prototype. The same by-value integer formal must be zero for explicit null; present views retain capacity and loan checks. |
| Native count domain | Pair `(c-ext-count-domain count 0 IOV_MAX)` with explicit array relations using that original by-value count. Outside the inclusive authored interval, the bridge promises no array access; original native arguments and results are preserved. Bounds are bare unsigned literals or selected native constants. |
| Native readonly gather | Add `(c-ext-readonly-gather vectors)` to an explicit shared native record array relation. Actual initialized scoped pointer components retain all shared lenders; count-domain and null promises remain independent. |
| Native exclusive scatter | Add `(c-ext-exclusive-scatter vectors)` to an explicit shared native record array relation. Actual mutable cursor occurrences must be current and mutually compatible across the complete call; count and null promises remain independent. |
| Nested native buffers | Pair a cursor with its count using `(c-ext-span pointer count)`. Construct a `(c-ext-vector-address Row)` cursor with `(Vector:at (&mut rows))`. Use `(c-ext-checked-gather header)` or `(c-ext-checked-scatter header)` on a fixed native call. |
| Helper borrows | `&Sample` / `(mut Sample)` lend an exact native value or owner; forward with `&` / `&mut`. |
| Shared handle result | `(returns &File (from source))` borrows an exact shared `source` formal; retain immutably or forward with the original lender loan. |
| Native record initializer | `(let IN6ADDR_ANY_INIT (@pragma (c-ext-initializer)) IPv6)` supplies a value. Bind it before borrowing. |
| Local native storage | `(let-mut lock PTHREAD_MUTEX_INITIALIZER)` initializes an address owner in place. Borrow it or destroy it in scope. |
| Comparison token | A `c-comparison-token` macro formal accepts `(c-comparison <)`, `>`, `<=`, `>=`, `==` or `!=` in the same form. |
| Macro call | `(@pragma (c-ext-macro))`; declared Wove signature, Clang-owned expansion. |
| Shared-library export | `(@pragma (c-ext-export))` plus an `entry.lib` source; Clang validates the complete public header in C and C++20. |

## Commands

| Command | Use |
| --- | --- |
| `wovec build hello.wove -o ./hello` | Build an executable. |
| `wovec check --human hello.wove` | Check sources; terminal diagnostics. Default: JSON Lines. |
| `wovec format hello.wove` | Format in place. |
| `wovec test checks.wove`, `wovec test checks.wove --list` | Run / list tests in the named file. Add `--recursive` to include imported modules. |
| `wovec inspect function --name answer --file hello.wove` | One checked contract/reference/call bundle by declared name and defining file. |
| `wovec inspect symbols answer hello.wove` | Discover names and follow the returned locations when selection is ambiguous. |
| `wovec inspect declaration --name answer --file hello.wove` | Authored declaration; `--checked` adds supported checked facts. |
| `wovec inspect references --name answer --file hello.wove` | Checked function/local references and ordinary module-constant reads; `callers` and `callees` select functions. [Queries](stage-2/driver/inspect/README.md). |
| `wovec inspect expression --file hello.wove --line 6 --column 5` | Exact checked expression/place facts at a saved line and Unicode-scalar column; byte positions remain supported. |
| `wovec help`, `wovec help build` | Commands / command-specific options. |
| `--cflag=-std=c23`, profile `cflags` | Select a native C dialect through ordinary flags; omitted flags leave the toolchain default. |
| `--time` | Phase and total wall time on stderr; also profile `"time": true`. [Details](docs/language-notes.md#timing). |

From a compiler checkout, use `build/wovec` if `wovec` is outside your PATH.
