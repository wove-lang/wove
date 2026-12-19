<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# wove language notes

Expanded rules and current limitations. Start with the [quick reference](../QUICK-REFERENCE.md) for syntax and common operations.

[Transparent groups](#transparent-groups) · [Function values](#function-values) · [Generic operations](#generic-operations) · [Generic struct fields](#generic-struct-fields) · [Integer bounds](#integer-bounds) · [Arrays and borrows](#arrays-and-borrows) · [Record options](#record-options) · [Worker pools](#worker-pools) · [C interop](#c-interop) · [Timing](#timing)

Metadata entries use `(@name ...)` for both built-in and custom names. The
entry belongs to its enclosing form regardless of its position among the
ordinary operands; quoted payload text remains data. A colon-prefixed form
denotes an operation, never metadata. Colons continue to separate explicit type operations,
such as `(u32:add left right)` and `([]:len bytes)`.

## Transparent groups

`(group ...)` contributes its selected children to the surrounding sequence in
source order. It may contain module declarations/imports, C bridge members, or
statements in a function body, control body or match arm. Groups may nest and
may contain documentation only. They are not value expressions.

```lisp
(group
    (@doc "Keep tracing setup together when enabled.")
    (@pragma (cfg (flag trace)))
    (let trace_id 42u32)
    (call record_trace trace_id))
```

A group creates no lexical scope, borrow/drop boundary or control-flow edge.
A local introduced inside it remains visible to later siblings; its loans,
moves and cleanup follow the enclosing real block. Duplicate bindings and
unavailable values retain their ordinary errors at the original child spans.

The wrapper owns its metadata. Its `cfg` is evaluated before selected children
or imports; excluded children are not semantically processed. Member-specific
metadata is not copied onto the children. Source tooling retains the authored
wrapper and metadata, and the formatter separates groups with blank lines as
it does functions.

Fixed grammar slots remain direct: write a `for` binder in its header and a
payload case binder immediately after its variant, then group the statements:
`(case Payload (let item) (group ...))`. A group cannot wrap those patterns.
A unit case may start with a group of ordinary statements.

The former `decls` spelling is retired; use `group` for declaration sequences.

## Function values

A concrete `fn-type` or its named alias can be stored in a struct field,
inline fixed array, or growable array. For example, after declaring
`(type Unary (fn-type (params i32) (returns i32)))`, use `(operation Unary)`
in a field list, `([] Unary 2u32)` for fixed storage, or `([]:alloc Unary 2u32)`
for heap storage. Initialize slots with matching function values before calling
them. Retrieve and call with `(call holder/operation 41i32)` or
`(call operations[0u32] 41i32)`; helper parameters, results and array views keep
the same concrete signature.

Function values are copyable references to ordinary Wove functions and eligible
native scalar functions. Replacing
one field or array slot leaves earlier copies unchanged. Array copying,
iteration, ownership transfers and views follow the existing storage and loan
rules. Exact parameter order, arity and result types distinguish signatures;
equivalent aliases share their signature, including in generic storage. The
signature grammar accepts builtin scalar parameters and results, eligible
by-value native scalar aliases, and a `void` result. Native aliases retain their
original declaration identity and C spelling through imports, renamed bindings,
inline signatures, generic storage and indirect calls. Two native declarations
with the same C spelling remain distinct Wove types; importing the same
declaration under another name preserves its identity. Native owners, strings,
argument/result adaptations, fixed native-only operands, variadic declarations
and macros retain their current function-reference restrictions. Clang checks
native compatibility under the effective target and compiler flags. Function
references do not capture local state.

A concrete callable signature also fits in an explicit-presence option:
`(optional Unary)` or `(optional (fn-type (params i32) (returns i32)))`.
Construct it with `(optional:some (fn-ref increment))` or `(optional:none Unary)`;
check `option.none?`, then extract with `option.unwrap` and call the resulting
function value. Callable options are copyable and retain exact signature identity
through direct helper parameters and results, fields, fixed arrays and growable
arrays. Replacing an option leaves earlier copies unchanged. An absent unwrap
reports its authored source span. Presence is separate from the function address.

`(fn-ref abs)` can reference an ordinary native declaration whose authored
signature fits that scalar model without argument or result adaptation. It
keeps the selected native function's actual pointer across imports and aliases;
calling it indirectly or passing it through a supported callback contract uses
the same native target. Clang remains responsible for native compatibility.
Macros are not addressable. The current callable model does not carry variadic
contracts, hidden fixed operands, string conversion or snapshot ownership.
Those declarations retain their ordinary direct-call
behavior and reject a function reference instead of discarding their contracts.

Ordinary Wove helpers accept readonly bool/numeric references such as
`(params (value &i32))`. Reading `value` copies its initialized primitive value;
`&value` forwards the original shared pointee to another synchronous helper.
Immutable local aliases retain the original loan, and multiple shared inputs may
refer to the same storage. Mutation through a shared formal or an exclusive
reborrow is rejected. After a synchronous call returns, or a named alias's enclosing block ends, the original mutable binding can be changed through its usual exclusive access. This adds no stored
primitive-reference field, reference result, callable-reference or owning/scoped
transport. Primitive target availability remains unchanged.

A native `c-ext-callback-sync` signature may also use readonly references to
bool/numeric primitives or native scalar aliases, for example `(fn-type (params &Scalar &Scalar i32)
(returns i32))` with `(type Scalar (c-type "int"))`. This is a native callback
adaptation role. It does not make reference-bearing signatures eligible for
stored function values, retained callbacks or worker endpoints. Scalar value
inputs and scalar or `void` results use their usual exact types; each receiver
reference must have the same canonical primitive or native scalar type and readonly mode.

Writing `&Scalar` in that trusted native callback declaration promises a
nonnull, correctly aligned, live, initialized object of that exact type, readable
for the whole receiver invocation. The receiver can use bounded local aliases
and synchronous helper reborrows. Readonly input pointers may alias. Their
leases end with the invocation, including during repeated or reentrant calls;
there is no captured owner or implicit caller-side parent. Nullable callback
slots are independent of nullable pointees: `c-ext-nullable` can permit an absent
callback, while a present callback still receives nonnull `&Scalar` operands.
Native prototypes are emitted from the authored types and checked by Clang.
This does not supply the pointee type, extent or lender mapping needed by
`const void *` collection comparators.

A synchronous callback can explicitly erase one readonly primitive or native-scalar
reference's native ABI spelling with `(& Scalar (@pragma (c-ext-void-ptr)))`.
The receiver still takes the exact canonical `&Scalar`; the generated native
trampoline takes `const void *` for that leaf and forwards the original object
pointer to the concrete typed receiver. Other leaves can retain their typed
pointer ABI, including when the same receiver serves both native contracts.
The marker takes no operands and may occur only once on that full reference
form. Metadata is retained by formatting.

This adaptation is limited to direct `(fn-ref receiver)` callback actuals.
It does not create stored or runtime-selected reference-bearing callable
values, retained or worker endpoints, arrays or dereference
permission for opaque pointers. The authored `&Scalar` contract still promises
present, aligned, initialized storage live for the invocation; ABI erasure adds
none of those guarantees. Existing null guards, invocation-local loans and
reentry rules apply. Clang checks compatibility with the actual native
prototype; no function-pointer cast or hidden target frame is introduced.
This provides no collection element-size, base/lender relationship or insertion
capacity contract.


Readonly synchronous native callback inputs also accept complete independent native
records declared with `struct` and `c-type`, for example `(fn-type (params
&Record &Record) (returns i32))`. Each reference promises an initialized object
of that exact nominal record type, aligned and live for the invocation. The
receiver can read its ordinary declared native fields, retain bounded readonly
aliases, and forward them to synchronous helpers. Typed pointers and explicit
`c-ext-void-ptr` leaves preserve the original object addresses, including aliasing
and nested callbacks. Generic and concrete declarations use the same eligibility
and exact type matching. Native member access and layout remain with Clang.

This record role grants no mutation, move, ownership, stored-reference or escape
permission. Owning and scoped native values, records with owned or borrowed field
dependencies, Wove aggregates, retained callbacks and dynamic callback selection
keep their existing restrictions. Native records remain excluded from ordinary
by-value callable signatures. A copied origin-free field value can outlive the
callback; its record reference cannot.


## Generic struct fields

A field application can use the enclosing struct's generic parameters. For
example, `(struct Outer (generic (type T)) (fields (item (specialize Cell T))))`
keeps the same field type as a concrete `Cell` application with the chosen
argument. Different outer specializations keep their own exact contained types;
repeated applications reuse the same nominal type. Imported names resolve in
the field's defining module, while forwarded parameters retain their checked
arguments from the use site. Constant parameters and existing fixed and owned
storage follow the same substitution rule.

Explicit type arguments use the same checked value types in struct and helper
applications. A named callable alias and its equivalent inline `fn-type` keep
one signature identity. An admitted option can be supplied as a whole type,
for example `(specialize Cell (optional i32))`. Fixed layouts and independent
owned arrays compose in either nesting order, including optional and enum
elements. Their exact payload, nominal identity and fixed extent remain part
of the specialization key. Whole owning arguments retain explicit moves and
ordinary helper parameter/result cleanup.

This preserves the contained value's ordinary move, borrowing, layout and
cleanup requirements. It adds no constructor, borrowed transport or recursive
layout permission. Invalid argument kinds, distinct nominal types and infinite
inline layouts remain errors.

## Thread capabilities

A generic Wove function or struct can require `Send` for ownership transfer, `Sync`
for immutable sharing, or both in either order. For example,
`(generic (type Job Send) (type Context Sync) (type Output Send Sync))`
checks all three concrete arguments during specialization, even when a
parameter is unused. Each requirement can appear once per type parameter.
The compiler reserves both names in the type namespace and derives the
capabilities from storage. User declarations and implementations cannot
grant them. Native bridge type parameters accept no capability bounds.

Both checks currently admit ordinary Wove scalars, fieldless enums and
compositions of eligible fields, variant payloads, fixed arrays and owned
arrays. Embedded loans, native resources, callable storage and worker
handles are excluded. Check the referent type for `Sync`, as in
`(type Context Sync)` with a parameter `(context &Context)`.

A `Send` bound still requires an explicit move where ownership changes.
A `Sync` bound leaves the caller responsible for a valid immutable loan
through the entire operation. Neither bound widens the supported
[worker endpoints](#worker-pools).

## Generic operations

A compile-time operation parameter may be untyped, `(fn Before)`, or require
an exact signature, `(fn Before (fn-type (params T T) (returns bool)))`.
The requirement can use the enclosing generic types and constants. For example,
`(fn Read (fn-type (params (& ([] T N))) (returns u32)))` requires the exact
view element, access and extent after `T` and `N` are substituted.

A direct `c-ext-callback` argument can use `(fn-ref Run)` when `Run` is a
compile-time operation. The specialization supplies a concrete Wove function
with the exact scalar callback signature. The native callee may keep this
function address after it returns. No caller storage is captured. This
permission is specific to the retained callback argument and does not
create a general function value or extend a borrowed callback's lifetime.

A direct retained or threaded callback can also name an explicit specialization,
such as `(fn-ref (specialize adapt Job Result Run))`. The concrete function
must match the callback signature in both modes. Both `c-ext-callback-thread` and
`c-ext-callback-exchange` check the reachable call graph for thread safety, as for
a named thread entry. A specialized reference cannot be stored as an ordinary
function value.

Pass a concrete specialization to a compile-time operation parameter
with `(call (specialize apply (fn-ref (specialize offset 1i32))) value)`.
The inner application selects a Wove function in the caller's scope.
Its declaration and arguments identify the operation. Ordinary functions
still use their bare name.

Every typed operation is checked against its supplied concrete Wove function
when the enclosing function is specialized, including operations its body does
not call. Ordered parameter types, arity, nominal identity, ownership, access,
extents and result contracts must agree. Imported aliases retain the defining
identity. Forwarding an operation into another generic preserves that identity;
repeated applications keep the existing specialization reuse rules. Untyped
operations retain their existing checks where the generic body calls them.

This requirement describes a direct Wove function. It uses the direct signature
type rules, including supported records and array owners; it does not broaden
the scalar ABI of stored function values. Existing restrictions on generic type
arguments and optional substitutions still apply.

The `fn-type` parameters are unnamed. They introduce no `from` syntax or new
return-transport contract. A supplied function's paired parameter lender or
result provenance cannot be discarded to satisfy a requirement. Such functions
remain usable through the existing untyped operation path when its ordinary
body checks succeed. The annotation's fields and single-result grammar are checked even if the
generic is never instantiated; type resolution still occurs on specialization.

A resolved mismatch reports `generic.operation_signature_mismatch` at the
supplied operation, with its concrete declaration and required signature as
related evidence. Expected and supplied signatures retain exact checked types;
nominal text includes its defining path and original name offset to distinguish
same-spelled declarations. Access, exact extents and zero-based lender/scratch
formal positions are retained in the diagnostic text.



## Inferred type operations

A prefix operation can omit its source type: `(:to-u32 expression)` selects the
same operation as `(u64:to-u32 expression)` when `expression` has checked type
`u64`. Likewise, `(:add left right)` selects arithmetic from `left`. Other
operation names use the existing boolean, array and record families. Explicit
type operations and value-receiver forms remain available. The first operand
may be a call, projection, conditional or another operation. Operands retain their authored evaluation order and evaluate once;
boolean `and` and `or` retain short-circuit evaluation.

Inference uses the first operand's actual type, not the surrounding expected
result. Remaining operands keep the selected operation's existing exact type
and arity checks. A first operand with no determined type, an unsupported
operation, or a missing operand fails normally; mixed numeric widths do not
gain an implicit conversion.
Constructors and destination-directed decoders still need an explicit type.
Metadata may appear among operands and retains the operation as its owner.

Formatting expands inferred heads through their checked operation identity
before applying the existing preferences. `--no-defaults` therefore emits the
explicit checked namespace. Missing facts in inactive code retain the existing
preference-gated parsed-receiver behavior; inference does not supply a guessed
namespace. Metadata payloads remain descriptive data.


## Receiver operations

Use `(impl Receiver (fn operation target) ...)` to give a visible Wove
struct one or more operations in the current module. Import the type and
functions explicitly when they live elsewhere. Importing a type or function
does not bring another module's bindings into scope.

```lisp
(struct Point (fields (x i32)))

(impl Point
    (fn shift translate)
    (fn zero? at_origin))

(fn translate (params (point (mut Point)) (delta i32)) (returns void)
    (body (:set point/x (:add point/x delta))))

(fn at_origin (params (point &Point)) (returns bool)
    (body (return point/x.eqz?)))
```

For a mutable local `p`, `(p.shift 2i32)` calls `(call translate (&mut p) 2i32)`
and `p.zero?` calls `(call at_origin &p)`. The first parameter may also take
the receiver by value. Ordinary call rules govern argument order, ownership,
borrowing and results. The first parameter can have any valid name.

Bind each generic receiver specialization explicitly. The operation target
can itself be a specialization, including compile-time function arguments.

```lisp
(use wove-lib "lib:collections/hash_map"
    (only (type HashMap) hash_map hash_map_insert hash_map_get hash_map_len))

(impl (specialize HashMap u32 i32)
    (fn insert (specialize hash_map_insert u32 i32 hash equal))
    (fn lookup (specialize hash_map_get u32 i32 hash equal))
    (fn len (specialize hash_map_len u32 i32)))
```

With visible `hash` and `equal` functions for `u32` keys, a local created by
`(let-mut map (call (specialize hash_map u32 i32)))` supports
`(map.insert 1u32 42i32)`, `(map.lookup 1u32)` and `map.len`. A different
key or value type needs its own binding. All targets are checked even when
unused. The compiler selects one ordinary function by module, concrete
receiver and operation name. A trait binding with the same key conflicts.
Struct operations may use array names such as `len`. The names `new`,
`alloc`, `get` and `set` remain reserved. A call such as `(p.set value)`
assigns to the place `p`.

A method with a receiver accepts either `(map.insert key value)` or
`(:insert map key value)`. Both select the method from the first operand's
type and apply the same borrowing rules. The formatter uses the dotted
spelling for resolved methods. Associated functions without a receiver
still require a type qualifier.

## Compile-time traits

A `trait` declares signatures and associated type names. An `impl` names the
contract, a Wove struct and one binding per member. Each `(fn operation target)`
selects an ordinary function visible in the implementing module. Bindings may
appear in any order. Wove substitutes the struct for `Self` and the bound types
for associated names before checking parameter modes, fixed extents and results.
The remaining signature names resolve where the trait was declared.

Import a contract with a type selector, for example
`(use wove-file "./contract.wove" (only (type Counter)))`. Import the struct and
target functions explicitly if defined elsewhere. An implementation is local
to its module. Two visible bindings for the same struct and operation conflict
even if their parameter lists differ. Built-in operations such as `new`, `alloc`
and `get` retain their existing meanings.

Trait and inherent method names follow the same spelling rules as receiver
operations. After the initial letter or underscore, they may contain letters,
digits, underscores and hyphens, with one optional final `?`. The complete
name must match in the trait, its `impl` and the call. For instance,
`(fn try-open try_open)` binds `(State:try-open path)` to `try_open`, and
`(fn is-open? is_open)` binds `state.is-open?` to `is_open`.

For example, a trait can declare
`(fn eq? (params (self Self) (other Self)) (returns bool))`. The binding
`(fn eq? foo_equals)` makes `(a.eq? b)` call `foo_equals` for that struct.
Type-qualified operations can use the same suffix, as in `(State:zero? value)`.
Ordinary function names, including the implementation target, keep the
usual identifier grammar. The suffix does not constrain the return type.

A first parameter named `self` makes an operation a receiver call. For example,
`(s.update n)` with `(self (mut Self))` and target `plus` passes the same mutable
loan as `(call plus (&mut s) n)`. A by-value `s.finish` passes a copy of a
copyable struct. For an owning record, explicitly move the named receiver
with `(move ticket).join` or `((move ticket).finish value)`. The ordinary
move and loan checks apply at the transfer, and a second use is rejected.
A function without a receiver uses the type as qualifier,
as in `(State:init)`. The name `init` has no special behavior. The target
function constructs the value explicitly. All three forms use direct calls,
and ordinary calls to the bound functions remain available.


## Nominal type operations

Nominal type operations use colon punctuation: `(Header:new (size 0u32))`,
`Header:alloc`, `(Status:new Failed 7i32)` and `Status:alloc`. Value operations
retain dots. The type qualifier is resolved through the ordinary defining-file
type namespace, including imports and checked specializations; capitalization
does not select the operation. Canonical `struct:new`, `struct:alloc`, `enum:new`
and `enum:alloc` keep their existing explicit operands and representation.

Enum variant shorthand such as `Status:Ok` and `(Status:Failed value)` remains.
When the selected enum declares a variant named `new` or `alloc`, the matching
colon constructor shorthand is ambiguous and rejects at that operation name.
Explicit `(enum:new Status new)` and `(enum:alloc Status)` stay unambiguous.
The obsolete type-dot constructor aliases are rejected; this spelling alignment
adds no storage, ownership, initialization or borrowing capability.


## Boolean-result operation spellings

Comparisons require a terminal `?` in typed, inferred and receiver positions:
`(u32:gte? a b)`, `(:gte? a b)` and `(a.gte? b)` select the same operation.
Preferred names are `eq?`, `ne?`, `lt?`, `lte?`, `gt?` and `gte?`.
The marked alternatives `le?`, `ge?` and `not-eq?` also work.

Integer predicates retain their zero and negated forms, including `eqz?`,
`nez?`, `ltez?`, `gtez?`, `not-lt?` and `not-gtez?`. Negation and implicit zero
remain part of the same operation. `int:eq?` and `int:ne?` retain their explicit
operand type.

Floating comparisons cover the existing six relations and preserve IEEE
behavior, including NaNs. Integer-only zero predicates and negated ordering
names do not add floating operations.

Boolean equality and inequality accept `(bool:eq? left right)` and
`(bool:ne? left right)`, inferred `(:eq? left right)` / `(:ne? left right)`,
and receiver `(left.eq? right)` / `(left.ne? right)` forms. Both operands must
have exact type `bool`, and the result is `bool`. Both operands evaluate once,
left to right. Boolean ordering and numeric truthiness conversions are not supplied.

Immutable module constants accept `true`, `false`, `(bool true)` and
`(bool false)`, with type `bool`. They can be imported and read like numeric
module constants. This does not permit runtime module initializers.

Boolean `and?`, `or?` and `not?` require Boolean operands. `and?` and `or?`
retain short-circuit behavior. Integer `and`, `or`, `xor` and `not` keep their
bitwise meaning. There is no Boolean `xor?`; other predicate families such as
`fits` keep their existing names.

Unmarked comparison and Boolean connective spellings are rejected. The marker
belongs to a built-in operation component, including a receiver-chain component;
it does not extend declared identifiers or metadata names. Nominal variant
constructors and opaque metadata retain their ordinary spelling rules.
The seed applies the same marking rules to its supported operation/type subset.

## Integer bounds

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

## Expression receivers

An adjacent `.operation` can use a complete parenthesized value expression:
`((a.add b).add c)` means the same operation as `(u32:add (a.add b) c)`
when the receiver has type `u32`. The receiver is evaluated once, before the
remaining operands. Each following suffix uses the preceding result's exact
type; all but the final suffix are zero-argument operations. For example,
`(call next).inc.to-u32` applies `inc`, then converts that result to `u32`.
A parenthesized outer operation takes its written arguments after the suffix.

Typed integer literals can also begin receiver expressions: `(2i32.lt? count)`,
`(1u64.shl shift)`, `(-1i32.sub value).to-u32`, and either `1u32.inc` or `(1u32.inc)`.
The suffix fixes the exact integer type. Decimal, hexadecimal, binary and
separator spellings keep the ordinary literal validation and target capability
rules. This does not admit `(1i32)` grouping or float-literal receiver syntax.

The dot must touch `)`, and its operation name must touch the dot. Whitespace
separates expressions: `((call next) .inc)` is invalid. The receiver must already
be a valid expression; `(value)` and extra parentheses do not introduce grouping.
Canonical typed operations remain supported. Existing type, arity, move, loan,
place, temporary and cleanup rules still apply. In particular, suffix syntax
does not make a temporary writable, borrowable or able to escape. Brackets and
slash fields do not gain expression-result syntax through this extension.
Expression receivers are accepted in executable function bodies. Immutable module
integer initializers also accept named and parenthesized receivers for the
existing exact `i32` and `u32` constant arithmetic: wrapping or checked
add/subtract/multiply, increment/decrement, division and remainder. Imported
aliases, forward references, nested operations and zero-argument suffix chains
use the same compile-time dependency and range checks as canonical typed forms.
This does not admit runtime calls, conversions, borrowing or arbitrary grouping
in module constants.

A colon operation can attach unary result operations directly to its head:
`(:or.to-u32 a b)` means `(:to-u32 (:or a b))`, and
`(u64:or.to-u32 a b)` retains the explicit base namespace. Every written operand
belongs to the base operation; each dotted suffix consumes the complete preceding
result and takes no additional operands. `(:add.to-u64.inc a b)` adds first,
converts the result, then increments it. A binary suffix such as `:add.add` is
rejected for its missing right operand. Existing ordinary receiver chains retain
their final-operation argument rule.

Metadata written inside the fused form belongs to the base operation. To annotate
a result operation independently, retain its separate enclosing form. Both forms
normalize to the existing nested typed operations, preserving short-circuiting,
evaluation count, ownership, range checks and target restrictions. Numeric bounds
such as `(u32:MAX.sub delta)` keep their existing atomic receiver meaning.

## Numeric field invariants

In check mode, inclusive `min-val` and `max-val` field bounds can be proved
from exact literal-backed values and supported arithmetic. The shared constant
evaluator handles `i8/u8`, `i16/u16`, `i32/u32`, `i64/u64` and `i128/u128` field arithmetic:
wrapping or checked add/subtract/multiply, increment/decrement, division and
remainder. It retains the resolved operand type, unsigned high bits, exact
imported literal origins and the runtime operation's wrapping rules. Invalid
checked operations, zero divisors and unavailable values remain unchecked.
Full-width operands, intermediate results and signed magnitudes retain every
bit through 128 bits. Signed division truncates toward zero and a remainder
keeps its dividend's sign; `MIN / -1` remains unchecked while `MIN % -1` is
verified as zero. Wider integer types and unsupported value origins retain
their existing proof boundaries.

A proven violation fails `check` at the field write. These declarations remain
informational in ordinary builds; this adds no runtime invariant enforcement.

Array `min-len` and `max-len` bounds can use the exact count retained by an
immutable named view. Whole fixed-backed views, static fixed tables, literal
ranges, and shared projections of mutable views keep their existing checked
counts through reborrows. Element contents can remain runtime values. Dynamic
range bounds and views read from rebound holder fields retain their existing
unknown-length behavior.

## Arrays and borrows

Array lengths, capacities, allocation and growth counts, indices, and array range endpoints are exactly `u32`. Indexed array loops also bind a `u32` index. Ranges are half-open and indexing checks bounds; signed or wider operands require an explicit checked conversion. Every count from zero through `4294967295u32` is valid in the type domain, subject to storage and address-space limits.

A bare integer literal directly occupying an array's `u32` count, capacity,
index, offset or range endpoint uses the same literal rules and typed value as
the explicit `u32` spelling. Thus `data[4]`, `&data[0..3]`,
`([]:alloc u8 4)` and `(data.reserve 8)` are valid, as are their canonical
operations. Only that complete literal receives the context. Bindings,
computed arithmetic, nested function arguments and array element values do
not acquire a numeric type from it. Typed operands retain their exact types.
Negative or oversized values fail literal validation; a fitting `u32` value
can still fail the original runtime bounds check. Fixed and exact extents
retain their existing compile-time rules, including their bare-decimal form.

`data[start..end]` spells `([]:range data start end)`. Borrow it as
`&data[start..end]`, or use `(&mut data[start..end])` where an exclusive loan
is already valid. The receiver and both endpoints retain canonical source
order and are evaluated once. The result uses the original backing and the
same element type, bounds, permissions and lifetime rules; `start == end`
is an empty view. Both endpoints must be present and have type `u32`.
Omitted, inclusive and stride bounds are unsupported. Range syntax preserves
the canonical named-source eligibility and borrowing requirements, including
the distinction between an inline fixed array and its named borrowed view.

`([] T)` owns growable storage; `([] T N)` is an inline fixed layout. Borrow permissions wrap the referred-to type: `(& ([] T))`, `(mut ([] T))`, `(& Header)`, or `(mut i32)`. An exact view keeps its extent inside the array form, such as `(& ([] u8 4))`. A fixed or exact extent can be a bare nonnegative decimal, an exact `u32` constant or expression, or a `u32` generic constant. The entry argument type is `(& ([] (& ([] u8))))`; its rows are shared byte descriptors, distinct from a view of owning byte arrays `(& ([] ([] u8)))`. These forms preserve the same element, lifetime, and mutability checks.

When a shared function parameter `&T` specializes with an owning array
such as `[]u32`, the parameter receives a shared slice `&[]u32`. Passing a
subrange preserves its starting position and length. Ownership stays with
the caller.

A string literal can supply a shared byte-view parameter directly. For
example, `(call length "abc")` passes three bytes to a function taking
`&[]u8`. The bytes have immutable static storage. The length counts decoded
bytes, including embedded NULs, with no trailing terminator. For example,
`"\u00e9"` supplies two UTF-8 bytes and fits `&[]u8{2}`. Raw strings follow
the same rule. A native bridge still applies its declared string conversion
and NUL requirements.

Use `&text` for a named byte string. A literal cannot supply mutable storage
or a view of another element type. A function returning a view still needs
its declared source relation.

`[]T{N}` is the compact fixed-array spelling of `([] T N)` and `([]T N)`.
The braces must immediately follow the element type and contain exactly one
extent expression, using the same compile-time rules above. For example,
`[]u8{4}`, `[]u8{Count}` and `[]u8{(:add 2u32 2u32)}` retain the same type,
layout and authored extent locations as their parenthesized forms. Exact views
can use `&[]u8{4}`; constructor types can use `([]u8{4}:new ...)`.

An ungrouped extent attaches to the nearest array prefix: `[][]u8{4}` owns
an array of fixed four-byte arrays. Group the element to size an enclosing
array: `[]([]u8){4}` is a fixed four-element array of owned byte arrays, and
`[]([]u8{4}){2}` is a fixed two-element array of fixed four-byte arrays.
`[](& []u8){4}` similarly stores four shared byte views, whereas
`[]&[]u8{4}` owns an array of shared fixed four-byte views.
Grouped specialized element types work the same way. Separate dimensions need
separate array prefixes; `[]u8{4}{2}` is invalid.

A generic struct can declare an owned-array field such as
`(struct Buffer (generic (type T)) (fields (items ([] T))))`.
Each application uses its exact concrete element type, including through mixed
fixed and owned array layers. For example, `([] ([] T N))` and `([] ([] T) N)`
keep their different layouts and ownership. These fields follow the same
construction, mutation, move and recursive cleanup rules as their concrete
counterparts. The containing owner remains noncopyable; existing type-argument,
layout and loan requirements still apply.

A required readonly-view local can be rebindable: `(let-mut window &bytes)`
and `(set window &other)` replace its descriptor. Copies retain their original
backing; rebinding grants no element-write permission and keeps conservative
loans of previously held backing through the binding's enclosing block.

An ordinary direct helper can write such a descriptor through a required
output-only parameter with an unbounded shared-view payload:

```wove
(fn select (params (input &[]u8)
                  (out (mut &[]u8) (from input) (writes always)))
    (returns void)
    (body (set out &input)))

(let-mut window &original)
(call select &bytes (&mut window))
```

The exclusive argument borrows `window`'s descriptor slot. Its elements remain
shared. The complete payload type must match, including nominal element
identity, imported aliases and generic specialization. The lender must be an
exact readonly-view parameter of that type. The helper must write every output
on every reachable normal return or fallthrough; an output cannot be read
before its first guaranteed write. Checked helpers may forward their output
formal to another required-output helper while preserving the promised lender.

Lender and destination operands are evaluated once in ordinary argument order.
After normal completion, the caller retains the evaluated lender's backing and
the destination's previous loan history. A copied view does not borrow its
predecessor descriptor's storage, but overlapping actual slot loans and access
through a slot held by an earlier call argument conflict. Backing lifetime,
mutation and retirement checks still apply.

An optional output uses `(out (optional (mut &[]T)) (from input) (writes always))`.
Pass `(optional:none (mut &[]T))` when no destination is needed, or
`(optional:some (&mut window))` for a named rebindable descriptor. Checked
value conditionals may select these alternatives or different named slots.
The ordinary lender arguments still evaluate once when the destination is None.
The native representation is NULL or a descriptor pointer; it has no separate
presence wrapper or allocation.

Inside the helper, `out.none?` (or `(optional:none? out)`) inspects only
presence. A checked store `(set out.unwrap &input)` (or
`(set (optional:unwrap out) &input)`) traps on absence before evaluating the
right-hand side. Every reachable present normal path must complete its promised
write. Absence discharges only that conditional obligation; a possibly unwritten
present path remains unreadable. After a guaranteed write, an ordinary unwrap
value copies the readonly descriptor and retains its actual backing loans.
An exact optional formal may forward to another optional-output helper; a checked
unwrap in a required-output argument context reborrows the original slot until
the child call completes. Presence inspection and a store destination do not
hold such a child lease across the right-hand side.

This output role supports exact named rebindable locals and forwarding an
admitted output formal. Field and indexed destinations, retained optional
reference locals, native functions and indirect/function-reference transports
are unsupported. Exact outer output extents remain unsupported. Unqualified
`(mut &[]T)` and `(optional (mut &[]T))` do not acquire an output effect.

An ordinary Wove struct can store a shared array view with the element types
admitted for ordinary Wove views, including `&[]bool`, `&[]u32`, and `&[]Item`.
The canonical `(& ([] Item))` spelling has the same field contract. A generic
struct such as `(struct View (generic (type T)) (fields (items (& []T))))`
retains its concrete element identity, including imported and specialized records.
Copies, permitted nested holders, and replacements keep the original backing
loans and exact element type. Supported helper results retain their declared
`from` origin, and mutation or movement of a live borrowed source remains invalid.
The existing field-invariant applicability rules also apply to these views.
Mutable view fields, borrowed type arguments, and native/enum view-field transports
keep their existing restrictions.

A supported owning field can be moved out of a local struct that also retains
readonly views. Other fields remain usable and keep their original backing
loans. The taken field cannot be read or moved again until an exact typed
replacement succeeds. Replacing it preserves disjoint fields, including across
nested static field paths; moving the whole struct requires every owning field
to be available on every reachable path. These rules also apply when the taken
field owns an array of readonly records. Existing reference, indexed-place,
exclusive Carrier and result-origin restrictions still apply.

A mutable local cleanup-owning struct can be replaced as a whole when its
readonly captures remain valid for the destination. The replacement keeps its
exact declared type and ordinary move rules. Live loans of the destination or
its owned fields still exclude replacement. An incoming view cannot rely on an
old owned payload that replacement would destroy; a previously detached payload
is checked against its actual surviving owner and lifetime.

An enum with an owning payload can be stored in a struct field, fixed array,
or heap array. Initialize it from a fresh value or an explicit move; owning
enums remain noncopyable. A consuming match extracts the active payload. A
partial field or fixed-slot move leaves that slot unavailable until replaced,
and heap removal transfers its result while retaining the other elements.
Cleanup visits only the active variant and the owners still held by each
container, including early exits and values whose payload was never extracted.

An immutable module fixed array with non-owning elements can lend a shared view through `(& name)`. The view refers to the original static storage and preserves its declared element type and extent. Shared helper parameters can be unbounded or exact; an exact parameter requires the same extent. A static view grants no write permission or ownership transfer and must obey the function's declared return origin.

A local fixed array can lend its original inline storage when its elements are copyable and carry no owned storage or retained loans. This includes named structs and enums, imported aliases, and supported generic specializations. Exact and unbounded helper views preserve nominal element identity. An exclusive view still requires a mutable place, and every view keeps the existing extent, conflict, and return-origin checks.

`[]T` is an alternative spelling of `([] T)`. Each adjacent `[]` prefixes one
complete type expression: `[][]u8`, `[]([] u32)`, `[](& u32)`, and
`[][](& u32)` reuse the corresponding nested canonical types. Parenthesized
and prefix spellings can mix, including `(& []u8)`, `(mut []Header)`,
`[](specialize Box T)`, and fixed `([] []u8 4u32)`. Inside an array form, the
element can also touch its head: `([]u64 4)` is `([] u64 4)`, and
`([][]u8 4u32)` is `([] ([] u8) 4u32)`. Nested named and compound elements
use the same rule, such as `([]Header N)` and `([](specialize Box T) N)`.
The extent stays an ordinary operand; no extent is inferred. These spellings
are accepted in every existing type position where their canonical forms are valid.
The prefix does not change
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

Array type operations use `:` after the complete receiver type. `([]u8:alloc count)`
and `(([] u8):alloc count)` spell `([]:alloc u8 count)`; `:try-alloc` keeps
the existing recoverable result and element restrictions. For fixed storage,
`(([]u8 4):new a b c d)` and `(([]u8 4u32):repeat value)` retain the declared
extent and canonical `[]:new`/`[]:repeat` initialization rules. Both explicit
and compact type grammar work, including named/imported/generic and nested
elements: `([]ProjectRule:alloc count)` and
`(([](specialize Box T)):alloc count)`. The ungrouped compound form
`([](specialize Box T):alloc count)` uses the same complete type.

Only existing array constructors are type operations: growable `alloc` and
`try-alloc`, and fixed `new` and `repeat`. A fixed receiver cannot allocate,
and a growable receiver does not infer a fixed extent. Counts and elements
retain their existing exact types. Initialization order, zero/default values,
backing, ownership, bounds and cleanup are unchanged. Value operations such
as `bytes.get` retain `.`, and type-dot constructor aliases are rejected.

`[]` is the public array type head and operation namespace. The obsolete builtins `(array T)` and `array:alloc` are rejected. `array` remains an ordinary user identifier, including in type names and receiver expressions.

The `&` head denotes a shared type in type position and a shared loan in expression position. `shared` remains an ordinary user identifier.


`[]:try-slice` takes an exact `u32` offset and length, including a runtime length. Its optional result carries presence separately from the view count, so a present empty view remains distinct from absence and no count is reserved as a failure sentinel. The receiver is borrowed before the offset and length are evaluated.

A writable view of owning elements accepts a fresh result or an explicit move of the exact element type, such as `(rows.set 0u32 (move child))`. Replacing a populated slot drops its previous owner. A conditional store transfers the local only on the path where the store runs.

A record with `(@pragma (shared))` owns one dynamic array. Constructing it
moves in the array and seals it for reading. Use `struct:clone` to acquire
another handle to that same allocation. Ordinary assignment still needs
an explicit move. A clone can outlive its source.

```wove
(struct Handle (generic (type T)) (@pragma (shared)) (fields (items []T)))
(let first (struct:new (specialize Handle i32) (items (move values))))
(let second (struct:clone (specialize Handle i32) &first))
(let same (struct:same? (specialize Handle i32) &first &second))
(let view &second/items)
```

`struct:same?` borrows two handles of the same shared type and returns
`bool`. Clones share their allocation. Two independently allocated handles
compare false even when both arrays are empty or their contents are equal.
The shorthand `(:same? Handle &first &second)` keeps the type operand.
Negating the result can be written `(:same?.not? Handle &first &second)`.

A shared record marked `(scoped-loan)` lends a `Sync` record or a shared slice. Its
array field declares the referent type and cannot be projected or constructed
directly. The caller retains the original storage. A field declared as
`(items [][]u32)` lends an `&[]u32` view with the original bounds, even
when the caller supplies a subrange.

```wove
(struct Lease (@pragma (shared) (scoped-loan)) (fields (items []Config)))
(let count (struct:scope Lease (fn-ref dispatch) &executor &config))
```

The dispatcher takes `&Executor` and `&Lease` and returns `u32`. It can clone
the lease for independent operations. A reader uses
`(struct:visit Lease (fn-ref read) &lease (&mut state))` to call a Wove
function taking `&Config` and `(mut State)` and returning `u32`. Both calls
keep their references local. The scope waits for every clone to drop before
returning the dispatcher's result, including after a partial refusal. Always
allow submitted work to finish independently. Keeping a clone until after
the scope returns would prevent that return.

Use `(scoped-items)` instead of `(scoped-loan)` to lend a mutable slice of
`Send` records. The dispatcher can give copies of its handle to different
operations. A successful claim calls the visitor with the supplied context
and exclusive access to the next element. Claims advance in index order
and never repeat an element. Completion order may differ.

```wove
(struct Range (@pragma (shared) (scoped-items)) (fields (items []Item)))
(let count (struct:scope Range (fn-ref dispatch) &executor (&mut items)))
```

Inside the dispatcher or a deferred operation,
`(struct:claim Range (fn-ref update) &range &config)` calls a Wove function
taking `&Config` and `(mut Item)` and returning `void`. The claim returns
`false` on exhaustion without calling the visitor. The dispatcher chooses
its own result. Dropping the last handle restores access to the entire
slice, including any unclaimed suffix.

For a standalone `(mut Item)`, declare `(scoped-item)` and pass
`(&mut item)` as the final scope operand. Exactly one claim can succeed
across all copies of the handle. If no claim succeeds, the original
record remains untouched. The handle never owns or drops the record.

A handle lends a read-only view. Moving out, replacing or mutably borrowing
the field is rejected, even on a mutable binding. A synchronized element
can still be visited under its own checked mutex. Cloning and releasing
handles work across threads when the contents satisfy the usual thread
capabilities. The final release drops every live element and frees the
storage. The handle itself cannot declare a drop hook or carry external
loans. Cloning does not allocate and aborts on reference count overflow.

An independent Wove record whose fields are all owned dynamic arrays can be
exchanged through a mutable reference. The record must be fully initialized,
with no live conflicting loans or custom drop hook.

```wove
(let saved (struct:try-take T (&mut frame)))
(if saved.none? (then (return false)))
(let original (move (optional:unwrap saved)))
(let displaced (struct:replace T (move original) (&mut frame)))
```

`struct:try-take` prepares an empty array for each field, retaining its element
layout and cleanup. Failure returns `none` and leaves the original record
intact. Success installs the empty arrays and returns the original in `some`.
`struct:replace` consumes an explicit move before borrowing the destination.
It returns the displaced record without allocating, so a failed operation
can restore the original even under memory pressure. Both forms accept a
concrete record or a generic type specialized to an eligible record.

An owned array field can be an element-store receiver directly, for example
`(state/items.set 0u32 value)` or `([]:set state/items 0u32 value)`, when its
original record place is writable. The operation borrows that field before
evaluating the index and value, preserving their order, exact element type,
bounds checks, and owner cleanup. Shared, immutable, moved, or conflicting
borrowed places stay invalid; a plain field read still cannot copy its owner.
Nested field paths and mutable record references use the same place rules.

`(data.replace index value)` (or `([]:replace data index value)`) writes the
exact element type and returns the previous value. The receiver must be
writable and the index exactly `u32`. The receiver, index and replacement
are evaluated once in that order, using the same array-write checks as `set`.
Bounds and owner-slot initialization are checked after the replacement is
captured. An invalid index or vacant owning slot traps at the replacement;
a captured incoming owner is released before that trap.

Replacement transfers an old owner without dropping it and installs the new
owner exactly once. Length, capacity and every other slot remain unchanged;
there is no allocation, tail shift or deep copy. The result has ordinary
ownership and scope cleanup, and the same move, loan and alias restrictions
as other array writes. Unlike `set`, `replace` requires an initialized old
owning slot. Use `set` to fill an initially vacant or previously moved slot.


A helper accepting `(row (& Row))` can borrow `(& rows[index])` from a heap
array, readable view, or eligible fixed array when `Row` supports the same
reference as a named value. This lends the original checked element address;
the index runs once and keeps its bounds check. Ordinary reads such as
`(let item rows[index])` still copy copyable values. For a mutable local heap array of ordinary unscoped Wove records,
`(&mut rows[index])` lends the original element to a mutable parameter.
A shared view of the same array cannot supply this exclusive loan.

A shared indexed record loan can continue through its fields, for example
`(call inspect (& rows[index]/leaf))` or `(& rows[index]/leaf/bytes)`.
Each step uses the same reference or array-view capability as the corresponding
named record field. The index is evaluated once with its original bounds check,
and the loan keeps the parent array alive. Unknown indices conservatively
overlap the parent array for mutation and ownership checks.

An ordinary Wove struct field can retain an initialized shared reference to
an eligible Wove struct, such as `(struct Holder (fields (link &Leaf)))`.
Imported names and generic fields retain the exact pointee identity.
Construction requires every field; copying a holder copies its pointer and
keeps the original referent borrowed for the holder's block. A copy can outlive
another holder slot when the referent still outlives the copy. Replacing a
pointer field keeps surviving copies and the existing conservative loan
history. Making the holder mutable does not make its shared pointee writable.

A scoped result still needs an explicit `(from parameter)` contract. A shared
Wove reference formal can supply that source; a local referent cannot escape.
The contract preserves the actual lender obligations, but does not identify a
callee-selected pointer solely from its nominal type. Operations needing
unavailable retaining pointee facts remain rejected. Mutable borrowing fields
follow the [move-only Carrier rules](#move-only-borrowed-carriers) below. Native
reference fields and default/null reference values retain their separate
boundaries. An unfilled array slot retains its existing initialization guard.

Fallible allocation also accepts Wove records that own their storage and
carry no external loans. For example, `([]Box:try-alloc 2u32)` returns
`none` on allocation failure. On success both slots are initially unfilled.
Storing a value makes its slot live. Replacing it drops the previous value,
and destroying the array skips slots that were never filled.

A declared native pointer owner that can occupy an ordinary struct field can
also be a generic type argument. Substitution retains the exact defining Wove
type and its declared move and destructor contract, including through renamed
imports and owning array arguments. Two declarations remain distinct even when
they spell the same C pointer type. Borrowed native descriptors, caller-backed
native record views and native storage references keep their existing storage
contracts.

A helper parameter can use `(& T)` or `(mut T)` when `T` specializes to an eligible
native pointer owner. Substitution and forwarding preserve the exact owner
identity, declared access mode and ordinary call-scoped loan lifetime.

Generic helper parameters `(& T)` and `(mut T)` can also borrow a declared
native storage owner. Forwarding preserves its exact identity and loan mode.
Storage remains unavailable in bare parameters, results, record fields and
arrays; naming it as a type argument grants no value transport.

For an eligible native pointer owner, a helper result can use `(& T)` with
`(from source)` when that source is a shared parameter of the same native
pointer-owner type. Its
specialization uses the concrete result's existing carrier and lender checks.

`(enum:ordinal value)` evaluates a fieldless enum value once and returns the
zero-based declaration position of its active variant as `u32`. Reordering
variants changes their ordinals. Keep declaration order stable when writing
ordinals into a public protocol. Payload enums cannot be used here.

Fieldless enum values support equality and inequality only with the same canonical
enum type. Use `(:eq? left right)` and `(:ne? left right)`, or the corresponding
`left.eq? right` and `left.ne? right` receiver forms. Canonical `(enum:eq? left right)` and `(enum:ne? left right)` take the same
two values.
The result is `bool`; operands evaluate once, from left to right. Imported aliases
and generic specializations preserve nominal identity. Equal ordinal values from
different enum types cannot compare. Payload enums and enum ordering are not
supported by these operators.

Copyable enum values can be fixed array elements, including through imported
names and generic struct fields. A fixed array copies its elements by value;
changing a copied array leaves the original unchanged. Nested fixed layouts
and heap arrays of those layouts preserve the enum's nominal identity. Inline
layout cycles remain invalid.

In value expressions, `&name`, `&row/bytes`, `&rows[index]`, and `&rows[index]/field` spell the corresponding canonical `(& operand)` borrow. The prefix consumes the entire attached path, index, and receiver chain before borrowing it. An adjacent parenthesized operand, such as `&(struct:get row bytes)` or `&([]:range bytes start end)`, borrows that complete expression. Index and helper expressions are evaluated once, with the same original backing, cleanup, permissions, bounds, and lifetime checks as the canonical form. Computed values and temporary escapes remain invalid wherever their canonical borrows are invalid. Type positions still interpret `&T` as a shared type. Keep the explicit wrapper when attaching metadata to the borrow, and retain `(&mut buffer)` for mutable loans. A standalone `&` cannot bind a whitespace-separated expression; compound type prefixes remain type-only.

A borrow in a call lasts through the call. Binding a borrow with `let` holds the loan through the block. Exclusive loans require writable storage and exclude other access to the same place. Views can require an exact length, as in `(& ([] u8 4))`.

Shared byte views can be stored in local heap or fully initialized fixed arrays.
A nonowning Wove record containing such a view can also be stored in another
record, a local heap array, or a fully initialized fixed array. Copies, shared
aliases, and owner moves retain the original backing loan. The backing must
outlive every container holding it, including the container's cleanup order;
its mutation, exclusive borrowing, and move remain blocked until the containing
block ends. Reading the value for the last time does not end that loan.

Heap slots for these nonowning records start uninitialized. `set` initializes a
slot, and reading or removing an uninitialized slot traps. Destroying a vacant
slot is safe. Copies and cleanup of an initialized payload never destroy the
borrowed backing. Empty shared-view descriptors retain their existing default
value. Scoped record elements do not support `replace`, mutable indexed record
references, or element iteration. This local storage support does not introduce
new parameter, return, native, worker, or optional transport capabilities.

Local fixed and owned arrays can also hold initialized shared references to
ordinary Wove records, such as `([] (& Leaf) 2)` and `([] (& Leaf))`.
Initialize fixed elements explicitly; populate owned slots with `push` or `set`.
A vacant owned slot has no default reference, and reading it traps. Reading,
replacing or removing a populated element copies its shared reference and keeps
the actual referent's loan. The copy may outlive its container when the referent
outlives the copy. Container cleanup never destroys the referenced record.
Imported names and generic specializations preserve their exact nominal types.
The original referent remains protected from mutation and move, and a mutable
container grants no permission to mutate it through a shared element.

An existing record result with a declared `from` source can forward such a
reference only when every possible referent comes from that source. Direct
reference results and new array parameter, native, worker or indirect transports
remain unsupported. Whole fixed-array views and `&refs[index]` for these
reference elements remain unsupported; an ordinary element read returns the
stored reference. Unavailable pointee contents remain unavailable after copying
or joining references.

An immutable local can retain a shared record reference, including a field of an
owning record: `(let child (& parent/child))` or `(let view &record)`. The reference
keeps the original place and its exact record type. It owns no fields and holds
its shared loan until the block ends. Reads and disjoint field updates can
coexist; moving or mutating the borrowed place or an enclosing owner conflicts
with the live loan. An explicit `(&record)` initializer uses `let`.

Admitted mutable pointer values may be replaced only when the replacement's actual referent and every retained
parent outlive the destination binding. Value copies taken before replacement
retain their original referents; changing the pointer grants no mutation of a
shared pointee. A block-local referent cannot escape through a longer-lived
pointer binding.

In statement position, `(place.set value)` assigns to the same writable place as
`(set place value)`. This includes scalar bindings, whole owning bindings and
supported field paths or mutable references. The receiver is the original place;
it is not read as a value before assignment. Existing type, loan, move,
initialization and cleanup rules still apply. The form produces no value.

One explicit value selects place assignment. Two explicit operands retain array
element assignment: `(data.set index value)`. Attached metadata does not count
as an operand. Immutable/shared places, temporary values and unsupported indexed
assignment targets remain invalid.


Shared helper formals can read nested readonly records and inline fixed arrays,
including imported and specialized layouts. A readonly array result can name
that shared formal as its source:

```lisp
(struct Snapshot (generic (type T)) (fields (text &[]T)))
(struct Batch (fields (items ([] (specialize Snapshot u32) 2u32))))
(fn first (params (batch &Batch)) (returns &[]u32 (from batch))
    (body (return (& batch/items[0u32]/text))))
```

Each actual argument must have all its required initialized fields and elements.
Nested fixed arrays keep their exact element types and extents, including empty
arrays. An indexed selection conservatively retains every possible element's
backing lenders; constant indices do not establish disjointness. Returned views
keep those lenders and the required source record's lifetime through copies,
optional unwrap and helper forwarding. A local or materialized source record
cannot escape through a result whose source contract names another value.
Mutable transport, storage and cleanup retain their existing type rules.

An ordinary struct field can own an array of readonly captured values, such as
`Envelope { rows: []Window }` with `Window { values: &[]u32 }`. Ordinary and
concretely specialized fields preserve the exact element identity. Constructing
and moving the whole owner keeps every captured lender alive; borrowing its
array storage does not transfer ownership of the captured backing. Nested
readonly values and fixed arrays retain the same obligations. A readonly value
loaded from an element can return through its declared source only when all of
its actual retained lenders satisfy that source contract.

An ordinary struct can store a shared reference to a nonowning readonly capture,
including a target containing nested readonly records or fixed arrays:

```wove
(struct Snapshot (fields (text &[]u32)))
(struct Capture (fields (snapshot Snapshot)))
(struct Holder (fields (capture &Capture)))
(fn read (params (holder &Holder)) (returns u32)
    (body (return holder/capture/snapshot/text[0u32])))
```

Local construction, readonly pointer copies and ordinary shared helper forwarding
preserve each actual target's initialized fields and backing lenders. Imported,
renamed and specialized layouts keep their exact nominal and element identities.
Finite stored-pointer chains use the same checks at every followed pointer;
unused recursive pointer fields remain opaque.

The slot holding the pointer, the referenced Capture slot and the underlying
view allocations have separate lifetimes. Copying a pointer preserves its real
Capture parent, so the copy may outlive a temporary Holder while that Capture
remains live. Copying the readonly Capture value itself retains its view parents
without borrowing the old wrapper slot. A pointer to a local Capture cannot
escape that slot merely because its underlying buffer remains live. Shared
access grants no mutation, and every argument evaluates once in source order
while earlier arguments retain their loans through later argument effects.

A readonly captured value loaded from an initialized array or inline fixed array
can be returned under its ordinary `from` contract. Returning one of its views
keeps that field's actual backing parents; returning the whole value keeps every
retained component. The container's storage supplies no permission to outlive a
lender.

A local record can own fields while retaining readonly array views. Moving its
complete initialized value transfers the owned storage and preserves the views'
actual backing parents; the old local becomes unavailable. A live loan of an
owned field still prevents that move. A captured readonly view may be projected
and returned under its ordinary `from` contract, preserving its actual source
through the move. The record's separately owned allocation keeps its local
cleanup lifetime.

Finite owning enum values can move through containing records and ordinary Wove
helper parameters and results. A payloadless alternative still belongs to the
move-only enum type. Consuming statement matches transfer the active payload;
matching, restoring or replacing a value never makes a consumed old binding
available again. A present empty owned array remains an owned descriptor and is
distinct from a payloadless alternative.

This independent aggregate transfer covers ordinary finite record/enum shapes
whose array leaves have origin-free elements. It does not add borrowed enum
pointee, native ABI, worker or retained-reference transport. Existing default
allocation rules remain: owning enums need an explicit variant, while an
admitted unfilled ordinary record slot must be initialized before it is read or
moved. A shared view of an owned array field remains shared; an explicit mutable
field view retains its checked exclusive mode and all overlapping-loan and
lifetime restrictions.

### Move-only borrowed Carriers

An ordinary Wove struct can retain mutable array views and mutable references
to ordinary Wove values, including borrowed Carriers. Such a struct is a move-only borrowed Carrier:

```wove
(struct Window (fields (bytes (mut ([] u8)))))

(fn project (params (window (mut Window)))
    (returns (mut ([] u8)) (from window))
    (body (return (&mut window/bytes))))

(let-mut storage ([]:alloc u8 1u32))
(let-mut window (Window:new (bytes (&mut storage))))
(let-mut next (move window))
([]:set next/bytes 0u32 42u8)
```

Initialize every field explicitly. A Carrier cannot be copied or defaulted;
`move` transfers the complete initialized value and makes the old place
unavailable. The borrow retains its original lender and lifetime. It creates
no backing allocation, ownership of the referent, or referent destructor.
Affinity propagates through inline nested structs and concrete generic
substitutions, including renamed imports. It stops at shared references.
Shared-only records retain their existing copy rules.

A stored mutable view or pointer is reborrowed through its current field.
Writable access requires a mutable local Carrier or mutable outer reference,
as well as the field's own mutable permission. A shared outer reference permits
shared access only. Borrowing a field keeps the actual containing capability
alive and restricts conflicting parent access until the child ends. Static
disjoint ordinary field paths can coexist; dynamic indices and ranges retain
their conservative overlap rules. Exclusive fields cannot be copied, taken
individually, or replaced independently of the complete Carrier.

Whole local replacement evaluates the incoming value first, then transfers its
complete obligations. Replacing a suspended parent is invalid. Whole self-move
and replacement preserve the original lender restrictions and shared capture
histories. Lexical scope exit retires obligations only after dependent children;
the last read does not shorten a borrow. Ordinary origin-free payload fields
and supported pure pointees keep their normal checked read/write behavior.

A synchronous helper may borrow `&Window` or `(mut Window)`, or consume a bare
`Window` passed with `move`. Consuming helpers may return the exact complete
Carrier under `(returns Window (from window))`, or end their argument. A
child-only result from a consumed Carrier is rejected.

Nonconsuming factories may return a fully initialized Carrier from their exact
mutable view or supported mutable place source. A borrowed Carrier parameter
may also supply a fresh Carrier, view, or ordinary nonaffine pointer result.
Every such result names one `(from parameter)` source, preserves its effective
permission, and retains every actual parent capability. All return paths must
prove that source; a local value or another equal-typed parameter cannot
substitute for it. Mutable results require a mutable source. Separate returned
mutable fields must be independently legal in the callee before the caller can
use them as siblings. Repeated execution cannot reuse a borrow site while an
older result or alias still retains its acquisition.

A result cannot outlive an actual local Carrier parent just because the
ultimate buffer is caller-backed. Copies of readonly captures may outlive a
wrapper when their original referents and every retained parent still outlive
the copies. An exclusive source lease keeps its own restrictions while any
result retains it, even after a mutable sibling result ends.

This first slice covers ordinary whole structs, including inline nested,
imported and specialized layouts. Mixed cleanup-owning Carriers, partial takes,
array/enum/optional storage of Carriers, native retention and asynchronous
transport remain closed. Existing shared capture representation limits still
apply. An initialized shared `&Carrier` field can be copied, read and passed to
ordinary synchronous helpers while its actual target remains live. The slot
holding the pointer, the referenced Carrier slot and its backing buffers retain
their separate lifetime and permission requirements. Shared access never copies
or transfers the target's mutable capabilities.

Immutable original-formal projections and unchanged shared forwarding preserve
these requirements, including through existing shared wrapper formals. Mutable,
reassigned or ambiguous delegated aliases and recursive paths that follow
stored pointers remain unsupported. Unused recursive reference fields do not
require traversing their targets.
An initialized stored mutable Carrier reference retains one unique pointer
occurrence. Moving its containing value transfers that occurrence, while the
referenced Carrier keeps ownership of its own field capabilities. Reading,
writing and direct synchronous delegation recheck the actual target and effective
outer permission. A live child suspends the pointer, its required containing
selector and every selected target field; lexical retirement restores access
only through surviving parents. Imported and specialized pointer fields use
the same rules, and unused recursive reference types do not expand their targets.

Concrete stored references may form finite nested receiver chains. Each access
checks its actual containing selectors and referenced slots at every pointer
boundary. A shared outer pointer caps the complete chain at readonly access.
New children retain all selected containing and target parents; those lifetime
restrictions never grant access to unrelated backing or another sibling.
Ordinary payload reads and writes use the referenced physical slot, while the
pointer descriptor itself remains in its containing slot.

A helper may receive the whole Holder through its original shared or mutable
formal and follow finite stored Carrier-reference paths. Every caller proves the
actual complete target occurrences after all arguments evaluate. Mutable targets
retain distinct incoming field owners; a shared formal or shared pointer caps all
following access at readonly permission. Unchanged synchronous forwarding, immutable named aliases and
checked mutable-to-shared reborrows preserve that established contract, current
owners and every source-slot lifetime. A conflicting live child blocks forwarding
even when omitted from the arguments; lexical retirement restores access.

An explicit whole move of a bare consuming Holder formal into a local preserves
its actual stored-reference capabilities. Readonly access works through an
immutable local; mutation requires its mutable declaration. Finite downstream
helper requirements also support move-then-forward calls without a redundant
field read. Current values, complete field ownership, every pointer parent and
source-slot lifetime are checked at each use; an initial move never certifies a
later replacement or revives the consumed formal. Named borrowed helper results
retain the same exact selected occurrence and permission limits.

Reassignment and control-flow joins must still establish a complete unambiguous
current value independently. Unknown replacements, moved-from locals, active
children, readonly-to-mutable escalation and escaping local source slots remain
rejected. A nonaffine shared wrapper may forward alongside exclusive arguments when its
finite original-source requirements have a complete current occurrence mapping.
The ordered call checks each evaluated argument, every referenced target and
retained backing parent before comparing all argument occurrences. A shared
wrapper does not establish disjointness by its type, containing slot or forwarding
witness; unavailable or ambiguous mappings remain rejected. Pure readonly
forwarding retains its existing compact witness protocol.

An ordinary helper may return the same Carrier target as its declared borrowed
source. Use `(returns &Window (from window))` with an `&Window` or `(mut Window)`
source, or `(returns (mut Window) (from window))` with a `(mut Window)` source.
Direct reborrows, immutable aliases and finite synchronous helper forwarding
preserve the exact target and its complete current field payload. A shared result
caps permission; a mutable result retains exclusive access. Each result keeps the
source slot and all field parents alive, and pointee fields keep their owners.
The same checks apply to imported, specialized and unused declarations.
A completed Carrier-reference result may be passed directly to another ordinary
synchronous helper with the exact reference type. The original source and every
selected slot parent stay live through the containing operation. Arguments still
evaluate once from left to right, and later arguments cannot invalidate an earlier
result's current authority. Shared results cannot satisfy mutable formals.

A helper may also return a selected inline or stored Carrier subobject of its
declared borrowed source. The checked source-relative route retains every real
pointer hop, exact nominal field occurrence and source-slot parent. Immutable
named results and finite helper composition preserve that route; shared pointers
cap all later access at readonly permission. Every actual call still proves its
current complete payload, field ownership, effective caps and parent lifetimes.
A local caller source can support such a result within its valid lexical scope;
the result cannot escape that source slot.

A return from a local or consumed callee source, an unresolved recursive route,
disagreeing selected siblings, or a reassigned mutable alias remains unsupported.


## Record cleanup

A concrete record that already owns storage can name one cleanup function
in its defining module. The function takes an exclusive reference to that
record and returns `void`.

```wove
(struct Batch
    (@pragma (drop flush_batch))
    (fields (pending []u8)))

(fn flush_batch (params (batch (mut Batch))) (returns void)
    (body (call flush &batch/pending)))
```

The example assumes a `flush` function that accepts `&[]u8`. The compiler
calls `flush_batch` once before releasing the fields of each live batch.
It also runs when a containing array or option releases its payload.
A whole-value move transfers this responsibility to the destination.
The previous slot and absent options have no cleanup call. An explicit
call to the function is an ordinary call and leaves the owner live.

Move the whole batch. Moving out `batch/pending` would leave the cleanup
function without its input and is rejected, including through a nested
field path. The hook requires an existing move-only record with no borrowed
fields. A generic record names a generic hook with the same arguments in
declaration order. For example, `(specialize Box i32)` with `(drop dispose)`
requests `(specialize dispose i32)` in the defining module. Its parameter
must be `(mut (specialize Box i32))`. The compiler checks every concrete
owner, including uses through imported aliases. Records with hooks cannot
cross a `Send` or `Sync` boundary. Cleanup may block, so release any locks
needed by the operation before the owner leaves scope.

### Retaining a native operation and its storage

A concrete two-field owner can transfer a live join right and the array
borrowed by its operation together.

```wove
(struct Pending
    (@pragma (drop dispose) (retain id frames))
    (fields (id Joinable) (frames []Frame)))
```

The native handle must declare both `c-ext-obligation` and
`c-ext-transferable`. The latter promises that moving the handle value
preserves the operation's identity. Address-sensitive native objects must
stay in their original slots.

After a successful launch with `(&mut frames[0u32])`, construct the owner
with `(Pending:new (id id) (frames (move frames)))`. The two direct locals
must identify the same operation on every incoming path. Moving the array
descriptor keeps the elements at their original addresses.

Collect the storage with `(let frames (move pending/frames))` on an owned
local or by-value parameter. This calls the hook before returning the
array. Later cleanup skips the consumed hook. Borrowing or reading the
array while it is retained is rejected.

After a successful join, the hook can read a copyable result directly
with `(let result pending/frames[0u32])`. This lets cleanup verify callback
completion for collection and abandonment alike. The hook cannot write
through the array or lend it to another function.

The fields stay private to the cleanup protocol. Only the drop hook can
present the right directly to a join. It must prove success before returning.
A failed join leaves the right live for retry or a nonreturning failure path.
Explicit calls and function references to this hook are rejected. Dropping
an array of pending operations joins each live element before releasing
its storage.

## Record options

`optional:none?` and `optional:some?` inspect presence and return `bool` without
consuming the optional or its payload. Their inferred forms are `(:none? value)`
and `(:some? value)`; atomic receivers use `value.none?` and `value.some?`.
`some?` complements `none?`, evaluates its operand once, and preserves the same
storage, borrowing and lifetime checks. A following Boolean receiver observes the
predicate's Boolean result, for example `record/value.none?.not?`.

Canonical formatting uses `optional:none?` and Boolean negation. The Boolean
operator preference also renders an unannotated negation of absence as
`optional:some?`; metadata on an inner absence query keeps that query separate.
The unary receiver preference applies the same atomic and compound head rules as
other unary operations. These predicates do not replace the `optional:none` and
`optional:some` value constructors.

`(optional T)` stores explicit presence beside its exact by-value payload. The
payload can be a builtin scalar, a checked native scalar alias, an enum, an
ordinary Wove record or a supported function value. `some 0`, `some false` and a
present enum's first variant remain distinct from `none`. Native scalar aliases
and nominal enum types retain their exact identities; target availability still
applies to the payload type.

Copyable payloads give copyable options; an owning record or enum payload
requires an explicit move both into `some` and out of `unwrap` when it is already
named. Fresh owning constructors and results can enter `some` directly.
Replacing an owning option evaluates the new value before dropping the previous
present payload, and scope exit drops a payload only when present. A failed
unwrap reports its written source span.

Value options support locals, direct Wove parameters and results, struct fields,
and heap or fixed-array elements, including imported payloads and checked generic
payload parameters. Optional owned arrays can also be stored in fields and array
elements. An initialized absent owning element remains distinct from an unfilled
or moved-out slot. Presence checks inspect stored options without consuming their
payloads; an owning option must move out before its payload is consumed by
`unwrap`. Replacement, removal and scope exit retain the ordinary move and loan
rules.

Option references, indirect calls, callbacks, worker endpoints and shared-library
signatures retain their existing restrictions. Native aggregate and scoped record values retain
their existing restrictions and option forms.

Readonly array views have a scoped ordinary option form, for example
`(optional &[]u32)` or `(optional (& ([] u8)))`. It stores presence beside the
normal exact view descriptor. A present empty view remains distinct from
absence. `optional:some` takes a checked readonly view; an exact expected option
type also supplies the payload's view context. `optional:none` names its payload
type and evaluates no view expression. Unwrap checks presence before payload
access, including for an explicitly absent value.

These options support immutable locals, readonly copies and direct ordinary
Wove helper parameters. A borrowed helper result must declare `(from parameter)`;
that one complete input carrier can retain several backing lenders, all of which
follow its copies and source-derived results. A readonly copy does not acquire
mutable access to backing storage. Presence tests do not end lexical loans.
Explicit absence is initialized and loan-free; an unknown representation cannot
stand in for absence. A callee's result contract retains its input's possible
backing obligations without assuming that input and result have equal presence.

Readonly-view options currently exclude mutable bindings, mutable payloads,
aggregate/array/heap storage, consuming moves, native bridge or export ABI,
indirect calls, callbacks and worker endpoints. Existing independent value
options keep their broader storage support. These scoped options do not change
native record-reference representation or authorize an unbounded native pointer
to become a view.

Mutable array views have an affine ordinary option form, for example
`(optional (mut []u32))`. Direct Wove helpers, including concrete generic
specializations, may consume these options. Their elements must satisfy the
existing origin-free value rules. The descriptor retains its exact element
type and runtime length, including a present empty view. Explicit outer count promises remain closed; this option
form uses an unbounded descriptor.

`optional:none` evaluates no payload and allocates no placeholder storage.
`optional:some` transfers an actual exclusive view into the option. Immutable
locals may retain it; passing a named option requires `(move option)`, including
when its value is known to be absent. An implicit copy is rejected. A presence
test does not consume an available option or release its loans, and cannot read
a moved option. `option.unwrap` checks presence before reading its descriptor,
consumes the option on its normal successor and transfers the exclusive view.
Unwrapping absence still traps at runtime.

A value `if` may choose a fresh option or explicitly move a named one in each
arm. A present/absent join preserves its one conditional payload. Two present
arms may forward the same current occurrence; different acquisitions remain
nontransportable even when their backing happens to be the same. A join with
one consumed predecessor does not restore availability. Fresh temporary absence
may be constructed repeatedly in a loop after its previous consumer completes.
Named loan histories retain their existing lexical lifetime rules.

This slice provides no references to optional slots, mutable option bindings or
replacement, optional reborrows, returned options or borrowed child results,
aggregate/array/heap storage, native bridge or export ABI, indirect calls,
callbacks or worker transport. Extracted raw views retain their existing borrow
and lifetime rules; these options add no new shared-loan shortening.

### Caller-owned record output pointers

Declare the native pointer and the record it can point to on the same bridge.
The named mutable slot passes the address of the caller's pointer directly.
It must follow the record it borrows. Other parameters, such as a separate
native error output, may follow the slot. Only one record slot is allowed.
The function returns its native integer status.

```lisp
(type GroupResult
  (@pragma (c-ext-scoped pointer) (c-ext-record-slot Group))
  (c-type "struct group *"))

(fn getgrnam_r
  (@pragma (c-ext-cstr name) (c-ext-bytes buffer length)
           (c-ext-record-out buffer result))
  (params (name &[]u8) (entry (mut Group)) (buffer (mut []u8))
          (length Size) (result (mut GroupResult) (from entry) (writes maybe)))
  (returns i32))
```

With a caller-owned record, scratch bytes and a checked length in scope,
use a separate mutable slot for the result.

```lisp
(let-mut result (GroupResult:null))
(if (call getgrnam_r "staff" (&mut entry) (&mut buffer) length (&mut result)).nez?
  (then (return 1i32)))
(if result.none? (then (return 2i32)))
(let group result.unwrap)
```

Only a direct status comparison proving zero permits observation of the slot.
A successful call writes either null or the address of the supplied record.
A failed or unchecked call leaves the slot unreadable even if a previous call
succeeded. The null initializer alone grants no read. A present view and its
projections retain the original exclusive record and scratch loans. End their
scope before reusing that storage. The slot cannot be copied or returned.

A caller-backed native record may declare a nullable text pointer field as
`(text (optional cstr))`. The C field remains a pointer. Reading it from a
present `c-ext-record-out` result eagerly constructs an ordinary
`(optional &[]u8)` value: NULL is absent without reading scratch bytes; a
non-NULL pointer must lie inside the captured supplied byte interval and have
a terminator before its declared count ends. An empty string, including a
terminator at the final in-range byte, is present. A later terminator elsewhere
in the physical allocation does not extend the declared range. Ordinary `cstr`
fields continue to reject NULL.

The field value, its readonly copies and source-derived helper results retain
both the original record and scratch loans, including when the native pointer
is NULL. This conservative lifetime differs from an explicitly constructed,
loan-free `optional:none`. Presence-only use still performs the field bounds
check. The native status code, absence of the native record, and absence of one
text field are separate results. Passing the present record to a readonly
native consumer validates all bounded pointer fields first.

The bounded value requires the original checked record-out constructor with
its actual record address, scratch view and count. A raw `&Entry` formal cannot
project these fields, and a helper cannot return them while declaring only
one of two separate record/scratch formals as its source. Pass the already
projected ordinary option by value to a Wove helper instead. This field syntax
adds no optional native reference ABI or mutable/storage/indirect-call option
transport.

A caller-backed record can declare `(addresses (byte-rows width))` for
a null-terminated native `char **` with a mandatory `(width i32)` member
on the same record. Project the table from a present result. Projection
requires a positive width, complete pointer slots through the null sentinel
and every payload inside the supplied scratch count. Slots may be unaligned.
The table and its read-only byte views borrow both the record and scratch.
Records containing these fields cannot be forwarded to native readers.

Use `(native:rows-len addresses)` or `(addresses.rows-len)` to read the
validated count. `(native:rows-load addresses index)` and
`(addresses.rows-load index)` check the index and lend a single row in
constant time. Zero bytes are part of the row. Use `cstrs` for text tables.

## Worker pools

The Wove library provides [thread](../vendor/wove-lib/worker/thread/thread.wove),
[transfer](../vendor/wove-lib/worker/transfer/transfer.wove) and [pool](../vendor/wove-lib/worker/pool/pool.wove)
modules for POSIX threads. With the library mapped to `lib`, import just the
operations you need, for example

```lisp
(use wove-lib "lib:worker" (only (type Worker) (type PoolFactory)))
(use wove-lib "lib:worker/pool" (only (type Pool) open_pool open_lazy_pool try_map_owned_on try_close))

(impl PoolFactory Worker
    (type Pool Pool)
    (fn open-pool open_pool)
    (fn open-lazy-pool open_lazy_pool))

(impl Pool
    (fn map (specialize try_map_owned_on Context Job Result run))
    (fn try-close try_close))
```

For a module defining `Context`, `Job`, `Result` and `run`, these bindings give
`(Worker:open-lazy-pool 4u32 8u32)` and `(pool.map &context (move jobs) 4u32)`.
Bindings are local. Give each additional specialization its own operation
name, as in the [module renderer](../stage-2/emit/modules/schedule.wove).
The [worker examples](../vendor/wove-lib/worker/README.md) cover dedicated threads and receipts.

The [concurrent callback rules](#concurrent-native-callbacks) apply to each
specialized handler and its reachable helpers. Jobs and results must satisfy
`Send`. Shared contexts must satisfy `Sync`. A disallowed native call,
indirect call or implicit native cleanup reports `thread.entry_effect` at
the offending operation.

### Deferred operations

Use a deferred record to put different kinds of work into a single
move-only collection. The handler takes ownership of an array of
`Send` elements and returns an `i32` status. Each binding checks the
handler's reachable operations under the concurrent callback rules.

```wove
(struct Job (@pragma (deferred)) (fields (input []u8)))

(fn sum (params (numbers []i32)) (returns i32)
    (body (return (:add numbers[0u32] numbers[1u32]))))

(fn run (params (numbers []i32)) (returns i32)
    (body
        (let job (struct:bind Job (fn-ref sum) (move numbers)))
        (return (struct:invoke Job (move job)))))
```

The single `[]u8` field reserves an opaque array descriptor. Its element
type at binding must match the handler exactly. The array keeps its original
storage and element cleanup. Only the handler receives it, with its original
type. Direct construction, field access, cloning and exchange are rejected.

Invocation consumes the job and calls its handler once on the current thread.
Dropping a job before invocation releases its input without running the
handler. Binding and invoking introduce no scheduler or additional allocation.

### Dedicated threads

Use `spawn` for a moved job or `spawn_copy` for a copyable value. Check
`accepted` on the returned submission before consuming it with `finish` for
a result or `recover` for the original refused job. Dropping an accepted
submission waits for completion and releases its result. Collect a whole
array of accepted submissions with `join_all` to preserve input order.

For a FIFO, construct a `queue` and call `try_enqueue`. A present refusal
owns the original job. Only accepted jobs contribute to `queued`.
Call `take_first` on a nonempty queue to wait for the oldest result.

### Pool lifetime and completion

`open_pool` starts the team eagerly. `open_lazy_pool` starts service threads
on demand. Both take positive `u32` limits for threads and waiting slots
and return an optional pool. Borrow the pool for submission. A permit from
`try_reserve` or `reserve_wait` occupies a waiting slot until used or dropped.
`try_close` needs exclusive access and can be retried after outstanding
permits have been consumed. Closing drains queued work. A task may still
be collected after the submission owner has been released.

Use a `task_group` for completion order. Submit frames with `submit_frame`,
poll with `task_ready` or take the next completed task with `take_task`.
Each group observes only its own submissions. A refused transfer leaves the
frame with its caller.

### Blocking maps

`try_map_owned_on` takes a borrowed pool, a shared context, an owned job
array and a positive width. Its handler takes the shared context followed
by one job and returns one result. A shared array view retains its original
offset and length. Every admitted callback finishes before the loan ends.
Empty input needs no thread. Even a single lane runs on a service thread.

Success returns an array in input order. Admission failure returns an empty
option after draining accepted work and releasing partial results and
unconsumed jobs. The operation consumes the input in both cases. Handler
traps are process-fatal.

## C interop

Inside a C bridge, `(type PublicName ImportedName)` publishes an explicit forward
to a visible native type. The right-hand side is one bare type name, resolved in
that bridge's selected local and private import scope. Import renames and chains
of explicit forwards retain the terminal declaration's exact native identity,
representation, record layout, initialization, ownership and lender contracts.
Independent native declarations remain distinct even when their C spellings
match. Private imports do not become public through this form.

A forward can carry documentation and ordinary `cfg` selection metadata. It
cannot add availability, representation, lifecycle, borrow or initialization
metadata to override the canonical declaration. Unknown, inactive, ambiguous,
nonnative and cyclic references reject at their authored right-hand sides.

| Native declaration | Rule |
| --- | --- |
| Bind a native scalar typedef | `(type Sample (c-type "sample_t"))`. Clang classifies the underlying integer, `float`, `double`, or `long double` in the selected header and target context. The native spelling and ABI remain intact through Wove parameters, results, locals, and borrows. Native integer aliases also retain their exact identity in Wove struct fields, including records nested inside other value layouts. |
| Describe a native inline scalar field | `(struct Record (c-type "NativeRecord") (fields (words ([] Sample 4))))`. A positive literal, a native integer constant declared in the same provider, or `(c-count)` supplies the extent. `([] Sample (c-count))` uses the actual native inline member's count. Existing `char` and `u8` fields keep their byte access behavior. |
| Lend a native owner to a helper | An ordinary Wove function can take `(& File)` or `(mut File)`, then use `&` or `&mut` to forward the loan to another helper or native call. The exact defining owner type is preserved, including through import aliases. |
| Return a shared native handle | A Wove function can declare `(params (source &File)) (returns &File (from source))` and return `(& source)`. A generic helper can use `(& T)` in both positions when `T` specializes to that owner. The result keeps the exact defining pointer-owner type and the caller's original lender loan. |
| Pass an absent native handle loan | A fixed native function with `(params (stream &File))` and `(c-ext-nullable stream)` accepts explicit `null`, as in `(call fflush null)`. Absence uses the declared native pointer type and creates no owner or loan. A present argument keeps its exact owner identity, single evaluation and call-scoped shared loan; a null owner still cannot be borrowed. The same contract applies to user bridge pointer-owner types. |

Ordinary native declarations invoke the actual C function even when its header
also defines a function-like macro of that name. An explicit `c-ext-macro`
declaration invokes the macro expansion. This selection is the same in combined,
module and foreign-unit emission; macros retain their original native context.

A `c-ext-macro` parameter declared as `c-comparison-token` takes exactly
one of `<`, `>`, `<=`, `>=`, `==` or `!=` inside `(c-comparison OP)`.
For example, `(call timercmp &left &right (c-comparison <))` passes the
literal operator without evaluation. The header defines the comparison.
For portable `timercmp` calls prefer `<` and `>`. Some systems implement
`>=`, `<=` and `==` incorrectly.

An explicit macro can take the existing readonly or mutable scalar and plain
native-record references, including `c-ext-nullable` native references. Each
argument evaluates once before expansion and retains its exact native pointer
type, original storage, access permission and call-scoped loan. Explicit absence
uses the declared typed null pointer. Callback, owner, scoped-output and result
transport keep their separate admission rules.

The zero-operand `(c-count)` form is available only as the extent of a declared
native inline scalar field. It preserves the authored fixed-array contract and
the element's exact defining type. A checked field access lowers the count to
`sizeof(member) / sizeof(member[0])` in the original native record type. Clang
checks a direct compile-time assertion that the result is positive and fits
`u32` before the existing bounded descriptor is constructed. No runtime count
query or native declaration audit is added. `(c-count)` adds no native
observation to `check`; existing target and native scalar facts keep their
normal requirements, without requiring this native member to exist.

Required and optional fields share this deferred path: an unused optional field
creates no native member reference. An actually used missing or incomplete
member fails ordinary native compilation. Pointer or flexible-array declarations
do not acquire a bounded inline-array contract. Immediate `.len`, `.get` and
`.set` retain their existing bounds, mutability and lifetime checks; a member
descriptor cannot escape. Native record construction and copying still use the
whole native object. Literal and named extents, including imported native
constants such as `NCCS`, retain their existing behavior.

A shared native handle result can be forwarded, retained in an immutable local,
and passed to an exact shared native-owner formal. Immutable copies preserve
the original lender; they do not borrow the preceding pointer variable's slot.
The original owner alone performs cleanup. Its move, close, replacement,
initialization and exclusive borrowing remain blocked through the retaining
local's block, even after its last read. A local owner cannot escape through a
return contract naming another formal. A source formal must be explicitly
shared and name the same original owner declaration; equal C spellings do not
make two declarations interchangeable.

This result form applies to declared pointer owners whose shared parameter
carrier is already supported. Mutable results, native storage-owner references,
aggregate fields, arrays, callbacks and exported C results
do not acquire new transport support. Native pointee contents remain opaque;
operations requiring unavailable retaining facts remain rejected.


A native function can declare type parameters before its runtime signature fields:

```wove
(fn checked_add
    (@pragma (c-ext-macro))
    (generic (type R) (type A) (type B))
    (c-name "ckd_add")
    (params (result (mut R)) (left A) (right B))
    (returns bool))
```

Call it with explicit arguments, for example
`(call (specialize checked_add i8 i64 u32) (&mut result) -1i64 2u32)`.
The result place and the two operands retain three independent types. Concrete
and instantiated native signatures accept the same builtin scalar types. A native
signature can also use the same type parameter for an input and its result.
Selected native aliases retain their canonical declaration identity, and aliases
of one function share an instance for equal arguments. Native names and header
context remain attached to the original bridge.

A direct native call can infer bare scalar inputs when every type
parameter occurs as a bare input and the result is a fixed builtin.
Other inputs must be builtin scalars. Each operand retains its checked
type, including nominal native scalar aliases. Repeated occurrences of
one type parameter must agree. Distinct parameters can have different
widths, as in `(call isgreater 2.0f32 1.0f64)`. The explicit form
`(call (specialize isgreater f32 f64) 2.0f32 1.0f64)` remains available.
Use explicit specialization for dependent results, loans, arrays and
other composite signatures.

This supports type parameters in native value, named-reference and typed-array
element positions. For example, `(data (mut []T))` with an explicit
`(c-ext-array data 1)` specializes the element while preserving the original
view permission and element bound. Generic arrays use the same element
admission rules as concrete native arrays; specialization does not turn owners,
scoped values or Wove aggregates into plain native elements.

Existing synchronous native callback leaves also accept checked substitutions:
by-value native-alias and readonly native-alias or plain native-record inputs keep the same concrete type admission,
nominal identity and callback ABI. Readonly callback inputs remain invocation
loans for a fixed receiver; specialization does not make them storable, retained,
mutable, worker-safe or dynamically selected.

It does not add operation parameters or new callback/view/result transports.
Existing native argument, ownership, borrowing and lifecycle rules
still apply to the concrete signature. In particular, ordinary shared scalar
loans retain their fixed-function requirement. Specialization does not select
a C dialect or make an unavailable native interface available.

A fixed synchronous native operation can associate each ordered readonly callback
input with an original outer source formal:

```wove
(@pragma (c-ext-array data count) (c-ext-callback-sync compare)
    (c-ext-callback-source compare (object key) (element data))
    (c-ext-element-size data width))
```

Each `(object key)` names one native named-reference formal; each
`(element data)` names an existing typed-array formal with a declared element-size
relationship. The number and order of roles must match the complete
callback signature. After specialization, each pointee has exactly the source's
canonical type. A key type may differ from the array element type. Equal C
spellings or byte widths do not replace nominal identity. Duplicate, unknown,
missing and incompatible relationships are rejected at their authored operands.

An exclusive scalar reference can supply a mutable callback context.
Declare the outer parameter as `(context (mut C))`, name it as
`(object context)` and use `(mut C (@pragma (c-ext-void-ptr)))` for the
corresponding callback input when its native type is `void *`. The receiver
takes `(mut C)`. The source must be present and exclusive, and cannot
supply any other input of that invocation. Array elements stay readonly for synchronous comparators.
For `qsort_r` on macOS, the context precedes the comparator and is
its first input. On GNU/Linux it follows the comparator and is its last
input.

A synchronous bridge can also declare `(c-ext-nullable context)` on this
pair. Use the same generic type parameter only in the two direct mutable
positions above. An ordinary scalar specialization still requires an exclusive
borrow. To supply literal `null`, specialize that parameter to a named
`(c-ext-scoped pointer)` alias for `void *`. The Wove callback receives this
alias by value and may only test presence. For example, specialize the
context as `SortContext` for `qsort_r` or `HookData` for Darwin `iconvlist`.
The native function must pass the original context unchanged, including null.

For a present source the trusted promise supplies a nonnull, aligned, live, initialized object
from that source for each receiver invocation. The original source loans remain
active for the whole native call; readonly callback children may alias and end
with each invocation. They grant no mutable, stored, retained, dynamic, worker,
whole-array or returned access. Ordinary argument evaluation, permissions,
logical subview bounds and native operands remain unchanged.

`(c-ext-element-size data width)` requires an original by-value integer width
formal and checks it against the target-native size of the exact eligible
element. The check preserves sign and high bits and follows the original array
bound check before native entry. It does not replace the raw width or count.
By default it also applies at zero count. The additional explicit promise
`(c-ext-array-zero-access data)` means that when this array's named count is zero,
native code neither accesses any object through `data` nor invokes any callback.
Only that promise suppresses this width equality at zero. Other count, pointer,
initialization and lifetime obligations remain independent. Named mutable count
loans use their existing once-read input snapshot; native post-call mutation of
that count remains visible. Conditional nullable-array/mutable-count composition
and literal or constant zero policies are not supported by this first form.

These are trusted native contracts, not C-header or runtime pointer-membership
audits. Synchronous means every invocation completes before the native operation
returns; it does not imply thread affinity or arbitrary callback thread safety.
Nested and joined native entry still obey the existing receiver/runtime rules.
No result projection or standard collection provider is implied by these input
relationships.

Bridge declarations are trusted 100%, for bundled and user bridges alike. Wove checks
calls, types, arity, ownership, and lifetimes against the declared Wove bridge.
Native type spellings are opaque. It does not compare bridge declarations with
C headers, prototypes, macro shapes, or record layouts. Clang diagnoses native
mismatches while compiling the emitted calls; C-legal conversions can succeed.
The legacy `c-ext-optional` and `c-ext-prototype` annotations perform no native
availability or compatibility audit. `check` checks the Wove graph and the
native facts required for lowering, without validating bridge correctness.

A bridge can require an earlier native header without importing any Wove
provider declarations:

```lisp
(bridge c-header "<consumer.h>"
    (include c-header "<prerequisite.h>")
    (fn consume (params (value i32)) (returns i32)))
```

The `include` member accepts exactly `c-header` and one string. Ordinary target
metadata can exclude it. Active prerequisites retain authored order, precede
the owning bridge's header, and share normal include deduplication and selected
native contexts. Clang diagnoses missing headers and native declaration errors.
The header key never triggers Wove provider lookup, prerequisite traversal,
declaration imports or new nominal identities, even when a provider exists.
This behaves identically in bundled and user bridges.

Bridge-local `use` keeps its existing behavior: an empty `(only)` still follows
a present provider's prerequisites; selected types/constants keep their exact
defining identity and remain private. Genuine Wove dependency cycles still
reject. Use `include` only when the dependency is a native header prerequisite.

Private type exports are resolved when a selected public member needs them,
including signature types, native record fields, explicit type forwards and
native type metadata. Selecting a member counts even when no Wove call uses it.
An independent member can therefore use a bridge whose private type provider
omits an unrelated type. A demanded missing type still reports the original
private selector and selected provider; a user replacement never falls back to
a bundled type it does not export. Successful aliases retain canonical type and
layout identity. Private value selections remain eager, as do selector syntax,
provider discovery, native include order and prerequisite-cycle checks.



Native inline extents may also name a native `(const COUNT i32)` or an admitted
native integer constant alias in the field's defining provider, as in
`(bytes ([] u8 COUNT))`. The selected header, target, flags and profile supply
the C integer constant expression; it must be positive and no greater than
`UINT32_MAX`. Entry-module import renames retain the original C spelling.
A bridge can select a constant from another provider with
`(use c-header "<header.h>" (only (value (as COUNT LocalCount))))`.
The alias is private to that bridge and retains the original defining constant
and C spelling; it is not re-exported by the consumer. Native array extents use
that declaration under the same ordered header context. Type and value selectors
keep separate namespaces. Callable and mutable-global imports remain outside
this bridge-local constant rule.

A bridge can expose another provider's functions, values and types with
`(re-export c-header "<sys/select.h>" (only select))` or
`(re-export c-header "<stddef.h>" (only (value NULL)))`. Bare export names
select functions. Write `(value NAME)` for a native constant, macro or global.
Use `(re-export c-header "<pthread.h>" (only (type Mutex)))` to share
a native type. Import it with `(type Mutex)` or `(type (as Mutex Lock))`.
The original type keeps its identity, including ownership and cleanup rules.
Each requested name resolves through the original provider and keeps
its native spelling, types, availability, macros and argument contracts.
A caller can rename the import with `as`. Unqualified imports prefer functions.
Paths to the same native value declaration share a local binding. Distinct
value declarations with the same local name conflict. Chains may forward the same name through several
providers. A cycle for that name is invalid. An unrelated export does not
activate its provider, and private type imports remain private.

A native function may tie a selector to the nominal type of a shared
or exclusive record parameter. For example, with the original constants
and record types in the declaring bridge's scope,

```wove
(@pragma (c-ext-selects family address (AF_INET IPv4) (AF_INET6 IPv6)))
```

requires an ordinary integer parameter `family` and a record loan
`address`. Each constant and each record can occur only once in the
relation. Wove resolves the record after specialization. Callers must
supply the corresponding native constant, as in
`(call (specialize inet_pton IPv6) AF_INET6 &text (&mut address))`.
Import aliases and immutable local chains preserve the original declaration.
Mutable locals, parameters, arithmetic and equal numeric values supply no such proof. The native call receives
the caller's selector and original storage unchanged. A mutable
specialized record loan also supports `c-ext-record-storage` for an
explicit native storage pointer type. The concrete pointee must be a
complete native record.

A fixed native function can accept selected records in addition to its
ordinary bounded byte view. Declare the original array relationship and a
table keyed by one integer argument anywhere in the signature, or by
two earlier integer arguments in signature order. For example, a family
argument following the buffer and its size can select the address type.

```wove
(@pragma
  (c-ext-array address size)
  (c-ext-array-selects family address
    ("<sys/socket.h>" AF_INET (type "<netinet/in.h>" IPv4))
    ("<sys/socket.h>" AF_INET6 (type "<netinet/in.h>" IPv6))))
```

With two selectors, the entire pair must match a row. A nonzero
`c-ext-array-spare` requires a byte view. An exact native object has
no spare elements beyond the declared size.

```wove
(@pragma
  (c-ext-array value length)
  (c-ext-array-selects level name value
    ("<netinet/in.h>" IPPROTO_IP IP_TTL OptionInt)
    ("<netinet/in.h>" IPPROTO_TCP "<netinet/tcp.h>" TCP_NODELAY OptionInt)
    ("<netinet/in.h>" IPPROTO_IP IP_ADD_MEMBERSHIP (type Membership4))
    (SOL_SOCKET SO_REUSEADDR OptionInt)
    (SOL_SOCKET SO_LINGER Linger)
    (SOL_SOCKET SO_RCVTIMEO Timeval)
    (SOL_SOCKET SO_SNDTIMEO Timeval)))
```

A header key before the first selector applies to both selectors unless
the second has its own key. A key before just the second selector leaves
the first local to the function's bridge. The caller imports the native
constants. Each declaration must match its own provider and original
name, even through an import alias. The row creates no import, include or prerequisite. Module-relative
keys such as `"./options.h"` cannot establish provider identity across
directories and are excluded here. Unqualified rows continue to resolve
through the bridge declaring the function.

A guard on a whole row selects it before either constant or the storage
type is resolved. For example, `(SOL_SOCKET (@pragma (cfg (os "macos")))
SO_SNDLOWAT OptionInt)` admits this pair only on macOS. Inactive rows
do not participate in duplicate checks. At least one row must remain active.

In a qualified row, a bare storage name still resolves in the function's
bridge. Use `(type Name)` to require the named type from the same provider
as the last selector. Use `(type "<header.h>" Name)` to specify a type
provider independently. The caller supplies the actual native integer or
plain native record. An identical declaration in another provider does
not match, even if it uses the same C spelling.

If a pair supports several object types, put them in a single row.
For example, the following row accepts the indexed form on Linux.

```wove
("<netinet/in.h>" IPPROTO_IP IP_ADD_MEMBERSHIP
  (one-of (type Membership4) (type IndexedMembership4 (@pragma (cfg (os "linux"))))))
```

List at least two alternatives and keep at least one active on each
target. Bare names use the function's bridge scope. Qualified type
alternatives can carry a target guard. Repeating an active type through
an alias or repeating a selector pair is an error. The selected type supplies the
native size for the loan.

For a direct loan, all selectors and the nominal native record or
integer alias must match the same row. A different alias with the same
size cannot substitute for the declared object. For `c-ext-array-selects`,
import aliases and immutable local chains preserve the original native
declaration. Mutable locals, parameters, computations and equal-valued
constants from other declarations cannot select typed storage. The original
byte view determines whether the loan is shared or exclusive. For a named
count on `c-ext-array` or count-only `c-ext-bytes`, supply initialized
storage and an exact byte size, for example
`(int:convert SockLen (native:sizeof &setting))`. The call checks the
captured length or incoming mutable count against the complete object
size before dispatch. The caller still checks native status and returned
length before interpreting output fields. Success alone does not establish
a full write. Ordinary byte views keep their existing bounds and allow
dynamic selectors. This form excludes callback and element-size contracts.

With a scaled byte array the caller supplies the original count. For
example, `(c-ext-array network (scaled bits 1 7 8))` permits a prefix
of a selected object. The captured count must fit the declared scale
and the native object. A four-byte object accepts 0 through 32 bits.
A negative count or 33 bits fails before native entry. The count and
the explicit destination capacity remain separate.

A fixed function can restrict a later reference to a native record or
integer alias. For example, `(c-ext-selects request output (RTLD_DI_LMID
(mut LoaderNamespace)))` requires the named request and an exclusive
reference to the declared namespace type. Only a nullable formal permits
a `null` arm.

```wove
(@pragma (c-ext-nullable status)
         (c-ext-selects command status
           (IPC_STAT (mut QueueStatus)) (IPC_SET (mut QueueStatus))
           (IPC_RMID null)))
```

Ordinary reference arms must agree with the declared parameter type and
permission. A null arm still takes an explicit argument. The same
canonical constant rules apply to the selector.

For commands that use a common C pointer type for different complete records,
combine a fixed mutable reference with an explicit carrier.

```wove
(@pragma (c-ext-record-storage output (c-type "struct base *"))
         (c-ext-nullable output)
         (c-ext-selects command output
           (BASE (mut Base)) (WIDE (mut Wide)) (NONE null)))
```

Pass a direct exclusive loan of the exact selected native record. Alternate
records must be independent values with no borrowed fields, cleanup or
special initialization rules. The bridge promises the command accesses that
object through the appropriate native type. Clang checks that the original
record alignment suffices for the carrier before the pointer conversion.
The object stays in place. The ordinary loan and alias checks still apply.
Only a nullable formal with a matching null arm accepts explicit null.

A required mutable query record can combine a carrier and selector with
`(c-ext-zero-output)` on its formal. Each command selects either that exact
query record or a native integer alias. For example, `dlinfo` uses a
`void *` carrier with `Dl_serinfo` for `RTLD_DI_SERINFOSIZE`, `Lmid_t` for
`RTLD_DI_LMID` and `size_t` for `RTLD_DI_TLS_MODID`. Only a successful
record query makes its declared fields readable. Integer arms borrow
initialized storage. Check the return status before using a new result.

A field-bearing native record can request `(@pragma (c-ext-align-max))`.
Each automatic local then has at least the alignment of `max_align_t`
and retains any stronger natural alignment. The type layout, array stride
and native ABI stay unchanged. For a direct mutable loan of that local,
Clang checks the alignment of the actual object against the selected
carrier. A more strictly aligned carrier can still fail this check.
Field loans, array elements and forwarded references get only the
ordinary type alignment guarantee.

An open native prototype can require scalar output pointers by combining
`(c-ext-variadic ...)` with `(c-ext-scalar-outputs)`. Each tail operand must
lend a distinct initialized mutable local, such as
`(call sscanf "42" "%d" (&mut number))` with `(let-mut number 0i32)`.
The native arguments are pointers to the original scalar objects. This
supports built-in integers up to 64 bits, native integer aliases, `f32` and
`f64`. It grants synchronous write access for the duration of the call only.

For the narrow and wide scanning functions, match the exact number and
native type of all destination pointers to the conversions, including
length modifiers and assignment suppression. Inputs must be representable
in the corresponding destination. Use no buffer, allocation or pointer
conversions. Wove does not interpret formats. Clang diagnostics cannot
establish the safety of a dynamic format. Check the original signed result
for EOF, zero or a partial assignment count before interpreting the values.
A later mismatch leaves earlier assignments visible.

A C caller can pass an active `va_list` to a Wove function marked
`(c-ext-export)`. Use a fieldless bridge type such as
`(struct Arguments (@pragma (c-ext-va-list)) (c-type "va_list") (fields))`.
Declare the exported parameter by value and pass it directly to the
matching parameter of a fixed native function, for example
`(call vprintf "%d" arguments)`. The original formal reaches C directly,
including on targets where the typedef is an array.

Each path can forward the parameter at most once. A branch that may have
used it rules out a later use at the join. Wove cannot construct, copy,
store, return or lend the list. The C caller owns `va_start` or `va_copy`
and the matching `va_end`. It must provide an independent active list for
each consumption, with the exact promoted argument types, number of
arguments and valid pointees required by the format. Dynamic formats
remain the caller's responsibility.

A named variadic tail can be optional as a unit. For example,
`(c-ext-variadic mode (required-if flags O_CREAT))` allows omission
starting at `mode` when the captured integer `flags` does not contain
the complete native mask. Each additional mask independently requires
the entire tail. A partial list or omission with a directly named required
mask fails during checking. The omitted form
checks the original flag value once before entering C and traps at that
operand if a mask matches. A buffer in the fixed prefix cannot depend
on a count or width in the optional tail. No arguments are synthesized.

The first tail operand is an integer. Subsequent operands may be integers
or nullable shared native record references. Full calls retain their
declared types and C default promotions. For example, `sem_open` takes
both mode and initial value with `O_CREAT`. For `mq_open`, pass the mode
and either a borrowed attribute record or explicit null. Close an open
handle independently of unlinking its name.

A terminated string list starts at the last fixed shared byte view.
Declare `(c-ext-variadic ... (cstr first null))` to prepare `first` and
zero or more following strings. The caller must pass literal `null` for
the native `char *` terminator. Each string rejects embedded NUL bytes.
With `(c-ext-variadic ... (cstr first null cstrs))`, one shared vector of
owned byte rows must follow the terminator. For example,
`(call execle &path &name "argument" null &environment)` uses the caller's
environment. The call releases its temporary copies if it returns.
A command selector cannot also control the same tail.

A fixed `c-ext-terminated-array` input may precede an open variadic
tail. Its temporary terminator lasts through the call. For example,
`swprintf` takes a wide format and a destination capacity measured in
`WChar` elements including space for the final zero. Check for a negative
result before treating the destination as a terminated string. Callers
must match the format to the promoted arguments.

For synchronous input, pair `(c-ext-variadic ...)` with
`(c-ext-terminated-tail)`. This admits shared views of nominal native
integer elements alongside ordinary promoted scalars. Each view is
copied once in its exact native element type, including a final zero
even for an empty view. Embedded zeros are rejected. The callee must
only read the copies during the call and must neither retain nor return
their addresses. This excludes output conversions and scanning.

For example, `(call printf "%s%d%ls" &label 2u8 &wide)` requires a
`Char` view for `label` and a `WChar` view for `wide`. Supply the exact
native types, order and number of operands required by the format,
including precision and width arguments. Wove does not parse formats.
Clang cannot verify the contents of a dynamic format.

For an open variadic call, use `...` as the destination to select the
entire tail by command.

```wove
(@pragma (c-ext-variadic ...)
         (c-ext-selects command ... (UL_GETFSIZE) (UL_SETFSIZE LimitBlocks)))
```

A command alone requires an empty tail. An integer type requires one
operand of that exact built-in or nominal integer type before C promotions.
A synchronous reference to a native integer alias or a plain record may
be shared for input or exclusive for input and output. For example,
`(F_SETLK (& Lock))` reads a lock and
`(F_GETLK (mut Lock))` reads the initialized request and updates it.
The record must be complete and independent of borrowed or owned fields.
For integer storage, `(F_GET_RW_HINT (mut UInt64))` requires a mutable
loan of the exact native alias. A scalar value or a reference to a
built-in integer of the same width cannot substitute for that loan.

A command can also take one mutable contiguous view. For example,
`(F_GETPATH (mut ([] Char PATH_MAX)))` requires the exact native integer
element type `Char` and a bridge constant `PATH_MAX`. Before the call,
Wove checks the captured view's capacity in elements, including when
the view spans only part of an allocation. C receives the original
element pointer alone. The bound gives no guarantee about how many
elements were written or whether they include a terminator.

One selector controls the whole tail. Commands may share a signature.
For both fixed references and variadic tails, pass a listed native constant
directly, by import alias or through immutable local bindings to that same
declaration. A mutable local, computed value or unlisted command cannot
prove the signature, including
for `fcntl` and `fcntl64`. A null-only formal in the fixed prefix of an
open variadic function requires a selector for the entire tail. A bridge
without a selector keeps its ordinary scalar tail.


### Native union inputs

Declare a native union view with `(c-ext-union-input)` inside a C bridge.
For a by-value integer input, choose exactly one member in a direct constructor at the call site.

```wove
(struct Choice
    (@pragma (c-ext-union-input))
    (c-type "union choice")
    (fields (small i32) (large i64)))

(fn consume (params (item Choice)) (returns i32))
```

For example, `(call consume (Choice:new (large 42i64)))` initializes
`large`. Clang supplies the native layout and passes the union by value.
The caller must choose the arm expected by the native function. Wove adds
no tag. Use a payload enum for tagged alternatives in Wove.

Fixed native function inputs accept these constructors. A variadic bridge
may also name the union in a selected operand, for example
`(c-ext-selects command ... (SETVAL SemaphoreValue))`. The caller must pass
a direct constructor of that exact type for this command. An unrestricted
variadic tail does not accept unions or ordinary records. The integer
expression is evaluated once. There is no separate ownership or cleanup
for the overlapping members. A single-arm view may also initialize a field
of a native record with `c-ext-complete-case` below. Reading or borrowing
that field, independent union storage and returns remain unsupported.

A selected variadic command can instead declare a single reference arm.

```wove
(struct InputArg (@pragma (c-ext-union-input))
    (c-type "union argument") (fields (buf &Request)))
(struct OutputArg (@pragma (c-ext-union-input))
    (c-type "union argument")
    (fields (buf (@pragma (c-ext-zero-output)) (mut Report))))
```

Name each nominal view in its own command row. For example, a row
`(FETCH OutputArg)` takes `(OutputArg:new (buf (&mut report)))`.
The native function must return `i32`, take only integer fixed arguments,
and neither retain the pointer nor return an alias. Supply the direct address
of a whole local. The shared arm reads an initialized native value record.
The native implementation must respect read-only access even if the C member
type is an unqualified pointer. The mutable arm requires a
`c-ext-query-record` and promises that zero initializes its exposed fields.
Test the call or its immutable result for zero before reading. Another attempt invalidates
the previous proof even if it fails. A reference arm cannot be used with a
fixed parameter, embedded in a record or received as a callback payload.

A bridge can also mark a single-arm input union with
`(c-ext-callback-payload)`. This promises that every invocation of a
retained callback field receives that exact initialized arm. Declare a
`void` receiver with one parameter of the union type. It may read the
integer directly, including on another thread. The union itself crosses
the ABI by value. References, C exports and other arms are excluded.

### Asynchronous native callbacks

Use `(c-ext-callback-async action)` for a retained `void(void)` address
or an `i32` entry with one scoped pointer parameter. Supply a direct
noncapturing `fn-ref`, or explicit `null` when the same parameter has
`(c-ext-nullable action)`. An entry cannot access the pointer. The
reachable Wove bodies may call direct zero-argument helpers and return
a status from an integer literal or a checked helper. Void actions use
empty returns. Recursive calls, host entry setup, locals and implicit
cleanup, indirect calls, control flow and operations that might allocate
or trap are excluded.

A fixed native `void(void)` leaf needs both `(c-ext-thread-safe)` and
`(c-ext-async-safe)`. These are trusted promises covering all work in
the leaf. The native build must preserve those guarantees, including any
instrumentation added by external compiler flags.

An exclusive native allocation parameter can require a one-past address
with `(@pragma (c-ext-request end-address 16))`. The positive integer
declares the required byte alignment of both endpoints. Pass
`(native:end (&mut allocation) size)` directly in that position. Use the
same immutable native byte count as the successful aligned allocation.
The count must be positive, the range must fit the address space, and the
owner must be live and unreserved. The bridge promises to use the range
only within the call and never release or replace the allocation. A
private process copy may survive the call independently.

On Linux x86-64 and AArch64, use
`(call clone (fn-ref child) (native:end (&mut stack) size) SIGCHLD null)`
for a downward-growing stack with 16-byte alignment. The alignment check
covers only the native entry convention. Size the allocation for the
entire child call graph, including runtime and signal handling needs.
Only the empty variadic tail with exactly `SIGCHLD` is supported. The
parent receives the native integer result and must arrange to reap a
positive child PID. Use a waitable child disposition, exclude competing
waiters and retry an interrupted `waitpid` with that exact PID.

`pthread_atfork` takes three independently nullable handlers and returns
the native integer status. Wove conservatively applies this restricted
subset to prepare, parent and child alike. Registration retains the code
addresses, so keep the defining code loaded for their full lifetime.

### Native process storage

In an executable's unexported entry function,
`(let state (native:static ([] i32 32)))` declares a private aligned object
with 128 bytes of capacity. It has one address for the process lifetime,
including when execution revisits the declaration. Each declaration has
its own identity. The binding is opaque. It cannot be copied, indexed,
borrowed, returned or passed as an ordinary array.

On a fixed native function with an immediate presence-only pointer result,
`(state (@pragma (c-ext-state-init size 8)) CharCursor)` names a count
formal and a positive minimum in bytes. Wove evaluates the actuals once,
then checks the captured size against the minimum and storage capacity.
Before native entry it marks that object spent. A second attempt traps at
the new call, even if the first call failed. The bridge promises a non-null
result means successful initialization throughout the checked size range.

A selector in the same bridge declares
`(state (@pragma (c-ext-state-select initstate)) ConstCharCursor)`.
It accepts only the original object on paths where the named initializer
returned non-null. Neither operation makes the returned pointer readable.
The bridge must support later reselection of successfully initialized objects
and preserve their validity on failed switches. Callers must externally
serialize all access, including foreign calls and callbacks. The attempt
guard does not provide synchronization.

### Concurrent native callbacks

A native value record may store retained callbacks in named fields such as
`(close (@pragma (c-ext-callback-thread) (c-ext-nullable)) (fn-type (params Context) (returns i32)))`.
Supply every field explicitly. For a callback use `null` or a direct
`(fn-ref receiver)` matching the declared ABI. The compiler checks the
receiver and its callees for thread entry even when the native library
invokes it during cleanup. Opaque pointer parameters grant no access to
the memory behind them. Pass the table by value directly or from an
immutable local. Individual addresses cannot be read, replaced or called
through the table.

A fixed native command can retain the address of a callback table when
its bridge declares both the selector and the handle that keeps it alive.

```wove
(@pragma (c-ext-nullable payload)
         (c-ext-retain-selected owner payload)
         (c-ext-selects request payload
           (QUERY (mut Number)) (INSTALL (mut Actions)) (CLEAR null)))
```

The prototype takes a mutable pointer owner and a mutable native integer
reference. Integer commands borrow for the call. A selected callback table
must be a complete mutable local initialized before the owner. In the owner’s
block, supply a direct exclusive reference and bind the call status.
A scoped pointer field marked `(c-ext-null)` requires explicit `null`.
Only an explicit null arm admits a null payload.

The owner cannot move or be replaced while it retains a table. Every
installation attempt pins its original table until automatic cleanup or
an unconditional close in the same block, even if a later command fails
or replaces it. The bridge promises that close ends all uses of those
addresses before returning. Bind the close status separately before
reusing the tables.

A callback field can borrow an initialized scalar as `(mut T)`. The native
caller must supply an exclusive, non-null pointer to the exact scalar type
for the duration of the invocation. The receiver can read the original
value and assign through the parameter with `set`, including when `T` is a
nominal native integer. The address cannot escape.

A callback field may lend a single byte buffer through its original pointer
and integer capacity parameters. Name each parameter by a bare type spelling
that appears exactly once in the signature. For example, a field with
`(fn-type (params Context Destination Size) (returns SSize))` can include
`(c-ext-callback-output Destination Size) (c-ext-output-count)` alongside
the thread and nullable markers. The bridge promises an exclusive writable
region of that size for the invocation. Write bytes with
`([]:set destination index value)`. Start at zero and extend the initialized
prefix one byte at a time. Rewriting earlier bytes is allowed. Holes, writes
past capacity and positive results greater than the initialized prefix trap.
Short results, zero and negative errors are forwarded unchanged.

Use `(c-ext-callback-input Source Size)` for a readable initialized region.
Read a byte with `([]:get source index)`. The native caller must keep both
kinds of storage live through return. The pointer must be a scoped alias.
The capacity is a nonnegative native integer or u32. For a counted output,
Wove checks that the result is i32 or a native integer alias. The bridge
author chooses the alias and is responsible for its signedness. Use a
signed type when the callback can return negative errors. An unsigned
alias such as size_t can report zero or a positive count. Clang compiles
the declared native signature. Wove does not infer signedness from C.
Positive counts must fit uintmax_t. All uses of a receiver must agree on direction and formal
positions. Ordinary calls, exported entries and derived pointers do not
provide this proof.

On a synchronous callback's inline `fn-type`, declare
`(@pragma (c-ext-callback-cstrs Table u32))` for a scoped pointer to a
counted table of C strings. Each named type must identify exactly one
parameter. The count may also use a native integer alias. For a present
table, the caller guarantees a nonnegative count and keeps that many slots
and their non-null terminated strings readable until return. A null table
is absent regardless of count. Test `names.is-null` separately from zero
count. Only reference parameters need callback source roles.

Use `(native:copy-cstr names index)` on the original callback parameter.
The u32 index must be below the count and the table must be present.
The copy yields absent for a null slot and owned bytes for a present
string, including an empty one. The table cannot be saved or forwarded.

Use `(@pragma (c-ext-callback-thread run))` on a fixed C function when
`run` may execute on another thread. Supply a direct `fn-ref` with the exact
declared signature. The native caller can retain the code address.
A standalone callback parameter may also declare `(c-ext-nullable run)`
to accept null. A present callback keeps the same concurrent checks.
A nullable callback cannot supply a thread root or a borrowed frame.
In addition to scalar signatures, an entry may accept one opaque scoped
pointer. If it returns that pointer type, each return must supply the
typed null directly. The input cannot escape through a return.

A bridge can name a thread callback signature with its native typedef.
For example, given the scoped pointer type `SpecificPointer`, declare

```wove
(type Start (fn-type (params SpecificPointer) (returns i32)) (c-type "thrd_start_t"))
```

Use `(run Start)` on a fixed native function with
`(c-ext-callback-thread run)`. Clang initializes the declared native type
from the checked argument. The same direct-reference, nullability and
thread-entry rules apply as for an inline signature. The name grants
no permission to store, return or indirectly call a callback.

A fixed bridge may mark the parameter immediately following a single-pointer
thread callback with `(c-ext-thread-input)`. Require `c-ext-static-mut-cstr`
on this payload and optionally allow null with `c-ext-nullable`. The bridge
promises to forward that same pointer unchanged to the receiver and never
write its contents or expose a writable alias. The private terminated array
satisfies a native `void *` ABI without casting away const. It stays live
after detach. Supply a direct NUL-free string literal or an allowed null.

```wove
(fn start (params (input SpecificPointer)) (returns i32)
    (body
        (let value (native:copy-cstr input))
        (if value.is-null (then (return 0i32)))
        (let bytes (move value.unwrap))
        (return (int:convert i32 bytes.len))))
```

The copy owns its bytes. Null gives absence and an empty literal gives
present empty bytes. Only the original pointer formal of an internal
receiver can supply this copy. All references to the receiver must be
checked thread callbacks with the forwarding promise. An ordinary call,
an exported receiver or another callback role prevents the copy.

A thread callback may also borrow builtin scalars for one invocation.
For example, a receiver taking `&i32` and `i32` can implement
`(fn-type (params (& i32 (@pragma (c-ext-void-ptr))) i32) (returns i32))`.
The native caller promises initialized, aligned storage that stays live and
unchanged throughout the invocation. If it borrows from the enclosing Wove
call, it must finish every reader before returning. The callback may use a
typed pointer or the explicit erased ABI above. Each argument is a builtin scalar or a
readonly reference to one. The result is a builtin scalar or `void`.

A generic bridge can also lend a Wove record as an opaque, readonly
`const void *` for one call. Write `(& T (@pragma (c-ext-void-ptr)))` on
the formal and on the corresponding thread callback input. The Wove
receiver takes `&T`. Each substituted record must satisfy `Sync`, including
all fields reachable through its owned arrays. The native implementation
may pass the address back to the exact typed receiver and must drain
readers before returning. It must preserve the identity, extent and
alignment of the original record. The marker grants no right to reinterpret
or retain the address. Generic Wove wrappers can require `(type T Sync)`
to check this at specialization.

For an exclusive invocation, declare both the outer record parameter and
the receiver input as `(mut T (@pragma (c-ext-void-ptr)))`. Add
`(c-ext-callback-source run (object frame))` alongside
`(c-ext-callback-thread run)`. The substituted record must satisfy `Send`.
Only one callback input may receive the exclusive frame. Native code must
leave it untouched during the invocation, wait for the handler to finish
before returning, and never retain its address. Only the code address may
outlive the call. A generic Wove wrapper can require `(type T Send)`.

To transfer independent storage across calls, use
`(c-ext-callback-exchange run)` with the same exclusive object source.
The only callback input is a mutable erased `Send` record with one or more
direct owned dynamic arrays and no other fields. The adapter releases each
array directly, so the record must have exclusive ownership and no drop
hook. The callback returns void.
Native code receives a `wvrt_exchange_adapter` from `wove_runtime.h`.
Initialize a `wvrt_exchange` to zero and call the adapter with the exchange,
the caller's frame and `WVRT_EXCHANGE_PREPARE`. Failure leaves the caller
untouched. Success binds the concrete operation and creates empty arrays.
`WVRT_EXCHANGE_SWAP` swaps the owned arrays with a matching frame in the
same compiled program. A different nominal type returns false without
changing either value. Reverse the swap on launch refusal.

Only the exchange may outlive the call. Never retain the caller's address.
Use the bound adapter with a null peer for `WVRT_EXCHANGE_INVOKE` and
`WVRT_EXCHANGE_DROP`. Serialize access, wait for the invocation to finish
before collecting, and drop every prepared exchange exactly once, including
abandoned results. The native owner must never duplicate the exchange.

An exclusive thread callback may also take one element of a writable
array of inline Wove records. Declare the original formal as `(mut []T)`
with `(c-ext-array items count)` and `(c-ext-element-size items width)`.
Use `(c-ext-callback-source run (element items))` with the same erased
mutable receiver as for a single record. The compiler checks the count,
native element width and concrete `Send` type. The native operation must
only lend initialized elements within that range, keep concurrent loans
disjoint and drain all callbacks before returning. Owning records use
wrapped slots and cannot cross this contiguous array boundary.

For either inline or owning records, use the indexed form
`(c-ext-callback-source run (indexed items))` with `(c-ext-array items count)`
and `(c-ext-callback-thread run)`. Omit the element width. The final callback
operand must be the exclusive record reference. An earlier shared context
retains its `Sync` requirement. The C function receives an opaque view pointer
and passes it unchanged to the adapter followed by a zero-based `uint32_t`
index. The adapter checks the view bounds and any slot live flag before
lending the record. The callback cannot consume the slot.

The native dispatcher must keep each index below the declared count, admit
it at most once, and wait for every admitted callback before returning even
on partial failure. The exclusive view and any shared context expire at
return. Bounds checks alone cannot establish disjointness.

A shared generic object source can also specialize to an array. Declare
both ends as `(& C (@pragma (c-ext-void-ptr)))` and name the original
formal in `(c-ext-callback-source run (object context) ...)`. The fixed
thread bridge passes the opaque pointer unchanged. The callback receives
the original shared slice, including any subrange bounds. Its elements
must satisfy `Sync`. The bridge must drain every reader before returning.

The compiler checks every reachable concrete Wove helper. Scalar locals,
independent Wove records and local owned arrays satisfying `Send`, integer
arithmetic, direct calls and recursion are supported. Helpers can reborrow
exclusive slices of `Send` elements and read immutable module values. Enum
payloads, fixed arrays and by-value options must satisfy the same storage
requirements as their contents. Calls through stored function values, shared
mutable state and native owner cleanup remain excluded.
A `thread.entry_effect` error points to the unproved operation. Ordinary
`c-ext-callback` declarations retain their existing contract.

A fixed native function can declare `(@pragma (c-ext-thread-safe))` when
the bridge author guarantees concurrent invocation under its existing
contract. Blocking is allowed. The entry check admits scalar values,
native integer aliases and exclusive call-scoped outputs to whole mutable
scalar locals. A shared `&[]u8` input with a checked `c-ext-bytes` extent
can also be read during the call. Pointer retention, aliases and projected outputs remain
excluded. The declaration does not transfer ownership of external resources.
For example, the caller must still assign each child PID to one waiter.

Native scalar constants are readable. Use
`(let-mut errno (@pragma (c-ext-thread-local)) i32)` for a native scalar
lvalue whose storage is private to the calling thread. This permits reading
the value in concurrent code. Capture the error before another native call.
Writes to native globals remain excluded.

A thread-safe producer with a `c-ext-thread-local-record` contract can supply
an immediate `native:copy-record` when the entire copy satisfies `Send`. The
native pointer stays inside that operation. Helpers can read immutable Wove
record or array loans whose contents satisfy `Sync`.

### Explicit native obligations

For a fixed native function returning a signed integer handle, declare a
fieldless record with `(@pragma (c-ext-integer-obligation))` and its actual
C type. Bind the direct result once with `let`. Test `key.ltz?` or
`key.not-ltz?` directly. A negative result owns nothing. Zero and positive
values require explicit release. The handle cannot be copied or borrowed.

A fixed native function returning `i32` can observe a live handle by value
at any position with `(key (@pragma (c-ext-request observe)) Key)`. Use
`(key (@pragma (c-ext-request discharge 0)) Key)` on the first formal for
release. Check the original status directly. Failure keeps the handle live
for retry. Success retires it. An unchecked release permits neither retry
nor return. The compiler inserts no release call.

A fixed native `i32` operation with `(c-ext-region-bytes base length)` may
take a live integer with `(key (@pragma (c-ext-request retain-region)) Key)`.
The exclusive sized region must be an original mutable local. The call
pairs it with the key even on failure, since a prefix may have changed.
The key remains observable. Neither endpoint can be moved, replaced,
paired again or left to implicit cleanup. Release the entire region with
`c-ext-end-region` and test that call directly against zero. Failure keeps
the pair for retry. Success permits separate key discharge. An unchecked
release or a join with incompatible associations proves no detachment.

For deferred POSIX cancellation, save the previous state in a mutable
`i32` local and restore it exactly once after cleanup. A new thread starts
with its own cancellation state. Protect its entry independently.

```wove
(let-mut previous 0i32)
(let-mut scratch 0i32)
(if (call pthread_setcancelstate PTHREAD_CANCEL_DISABLE (&mut previous)).nez? (then (call abort)))
(if (call pthread_setcancelstate previous (&mut scratch)).nez? (then (call abort)))
```

The first parameter's `(c-ext-request mask PTHREAD_CANCEL_DISABLE)`
contract requires a fixed native signature with a signed integer selector,
a mutable signed integer output and a signed integer status. Test each
call directly with `.eqz?` or `.nez?` in an `if`. After a successful disable,
only the matching restore may read the saved state. A failed restore
leaves the obligation active. Use a separate output local on restoration.
Complete every join and release local owners before restoration, which
may deliver pending cancellation. The caller must ensure that no enclosing
cleanup depends on execution continuing past that point. Asynchronous
cancellation is unsupported.

Declare an opaque native record with `(@pragma (c-ext-obligation))`.
Its mutable local starts empty with `struct:alloc`. The first formal of
a fixed native function returning `i32` carries a request marker.

| First formal | On success | On failure |
| --- | --- | --- |
| `(slot (@pragma (c-ext-request acquire 0)) (mut Handle))` | Live, even for a zero handle | Empty |
| `(slot (@pragma (c-ext-request discharge 0)) Handle)` | Empty | Still live |
| `(slot (@pragma (c-ext-request join 0)) Handle)` | Empty, frame released | Still live, frame exclusive |
| `(slot (@pragma (c-ext-request discharge-output OK)) Handle)` | Empty, result readable | Still live, result unreadable |

A fixed native observer returning `i32` can accept either its ordinary
native identity or a live slot at an explicitly marked position, as in
`(left (@pragma (c-ext-request observe Joinable)) Thread)`. The bridge
promises that the same native value can be passed by value without
consuming, changing or retaining the handle. Each slot argument must be a
direct live local. Observation gives no conversion for storage or return.

For the output form, supply an additional mutable `i32` local by exclusive
reference, or explicit null if the bridge permits it. Use a fresh result
slot for a retry. Test the original call directly against zero or the
declared success constant from the same bridge. An unchecked result
permits neither reuse nor another discharge. A live or uncertain obligation
cannot leave its scope on a returning path. There is no implicit release.

```wove
(let-mut slot (struct:alloc Joinable))
(if (call pthread_create (&mut slot) null (fn-ref start) null).nez?
    (then (return 1i32)))
(if (call pthread_equal slot (call pthread_self)).nez? (then (call _Exit 3i32)))
(if (call pthread_join slot null).nez? (then (call _Exit 2i32)))
```

A raw thread root with an acquiring first parameter and a trailing
`c-ext-thread-input` may also accept a direct receiver over a mutable
`Send` record. The entry receives the original record address through a
single opaque pointer. When the native result is the same pointer type,
the Wove receiver returns `void` and the entry returns null. For an `i32`
result, as in `thrd_create`, the receiver must return `i32`. Its value passes
unchanged to the native thread implementation. The bridge must invoke the
callback once on success and never use its input after a successful join.

```wove
(let-mut frame (Frame:new (value 41i32)))
(if (call pthread_create (&mut slot) null (fn-ref increment) (&mut frame)).nez?
    (then (return 1i32)))
(if (call pthread_join slot null).nez? (then (call _Exit 2i32)))
(return frame/value)
```

Here `increment` takes `(mut Frame)` and returns `void`. Supply a whole
mutable local, directly reborrow an exclusive record parameter, or lend
an element of a mutable local owning array with `(&mut frames[index])`.
An element loan suspends access to the whole array so that its allocation
cannot move during execution. Failed creation restores access. Until successful join,
the caller cannot read, move or overwrite the frame, detach the thread,
or leave the scope of either local. A failed join retains both obligations.

### Explicit native thread termination

Mark a raw launch with `(c-ext-thread-root)` alongside
`(c-ext-callback-thread run)`. The bridge promises that terminating the
entry thread skips no enclosing adapter or handler that needs to resume.
A fixed void function in that same bridge may declare `(c-ext-thread-exit)`
with one argument matching the entry result. Supply explicit null for an
opaque pointer result or an i32 for an integer result.

Every path into a terminating helper must originate in a matching raw
entry. The check follows direct calls through recursive helpers and checks
all references, including uses outside the entry graph. Use standalone
calls with simple scalar arguments or the declared null operand. Finish
owned scopes before calling. A suspended caller with pending cleanup,
a nested argument computation, an indirect call or an exported helper
prevents the proof. Regular return and ownership checks still apply.

`(call pthread_exit null)` ends only the current POSIX thread. On Linux,
`(call thrd_exit status)` supplies the result to a successful C11 join.
The launching thread must still join or detach the thread.

### Intrusive list nodes

Declare a fieldless native record with `(@pragma (c-ext-link-slot))` and
allocate each node in a mutable local using `struct:alloc`. A fixed void
function takes two exclusive addresses of the same type marked
`(c-ext-request link)` and `(c-ext-request predecessor)`, in that order.
An explicitly nullable predecessor may receive null to start a singleton.
Otherwise the predecessor must already belong to a list. A second fixed
void function takes one exclusive address marked `(c-ext-request unlink)`.
It must remove that node and repair adjacent links before returning.

Membership is independent of pointer contents. A singleton still requires
removal, and removal makes the node available for insertion again even if
its old links remain in storage. Each linked node must stay in its original
slot until removed. All incoming paths must agree on membership before
either operation. No automatic unlink occurs.

### Recoverable native storage

Use `(let-mut lock (native:try-alloc Mutex))` for a fixed native
owner with address or value storage. Test `(owner:is-null lock)` before passing the slot to its
initializer. A failed allocation releases partial storage and returns a
missing owner. An allocated slot is still inactive until initialization
succeeds. The ordinary lifetime checks apply on both paths.

`native:alloc` retains its allocation trap. Variable layouts, scoped slots
and pointer handles keep their existing construction rules.

### Native allocation roots

A fieldless native record with `(@pragma (c-ext-root-slot))` represents a
noncopyable root whose zero initializer denotes an empty collection. Use
`(let-mut root (struct:alloc TreeRoot))`. The bridge declares one slot
formal per operation with `(c-ext-request ROLE)`.

- `root-insert` takes the original mutable address. A null immediate
  presence result on the first attempt leaves a proven empty slot. A
  duplicate key or later failure can leave existing allocations live.
- `root-observe` uses the address or the root value without changing
  ownership. `root-remove` takes the address and may leave other nodes.
- `root-destroy` takes the original value first. It must accept an empty
  root and unconditionally consume the complete collection, returning void.
  Any possible allocation requires this explicit operation on returning
  paths. A consumed binding cannot be reused.

Add `(c-ext-cstr-keys)` to a root record when every insertion retains
an immutable terminated key. Each `root-insert` declaration must have one
`(c-ext-static-cstr KEY)` input. The bridge promises to retain that key
or keep a previously inserted key and to preserve the same invariant
during removal. A key need only compare equal to the lookup argument.

For a synchronous comparator, place `(c-ext-cstr-pair)` on its `fn-type`
with two readonly `&u8` arguments erased by `c-ext-void-ptr`. A fixed
insertion, lookup or removal must supply exactly one non-null key through
`c-ext-cstr` or `c-ext-static-cstr`. Insertion still requires static text.
The bridge promises that both references start at terminated keys and
stay valid throughout comparison. Either formal may be read as a byte
or copied with `(native:copy-cstr a)`. Ordinary calls and unmarked
callbacks prevent text copies through that receiver.

A `root-insert` or `root-observe` function may mark its immediate scoped
result with `(c-ext-cstr-slot)`. A synchronous callback on a `root-observe`
function can declare `(c-ext-cstr-slot Node)` on its `fn-type`, naming
one unique scoped pointer input by type. The bridge promises that a
present address starts with the stored key pointer and remains readable
for the immediate copy or throughout the callback. Every call to a
copying receiver must supply this same guarantee at the same position.

Use `(native:copy-cstr (call tfind key (&mut root) (fn-ref compare)))`
or `(native:copy-cstr node)` in a visitor. A missing node produces an
absent result. A present node requires a non-null key. The owned bytes
remain usable after destruction. The node address cannot escape.

A fixed native scoped pointer return with `(c-ext-discard-result)` is
usable only as a direct call statement. This preserves the actual C
signature and checks every operand without storing or testing a possibly
invalid return value. Other nonvoid calls still require a result consumer.

A synchronous void callback may receive opaque scoped pointers alongside
scalar arguments through a direct, exactly typed Wove function reference.
The pointers grant no ownership or dereference and cannot escape the call.
For Linux `<search.h>`, use a consistent comparator on the first byte of
each immutable static key. Do not mutate the tree during traversal or
release key storage from the explicit `tdestroy` callback. For a mutable counter use
`(call (specialize twalk_r i32) root (fn-ref count_visit) (&mut count))`
with a final `(mut i32)` receiver parameter. The tree and counter stay
borrowed through the walk.

A native template with a single type parameter shared by a nullable
mutable object and one synchronous callback input can infer the scoped
pointer type from a resolved Wove function reference. For example,
`(call twalk_r root (fn-ref visit_r) null)` uses the final `TreePointer`
parameter of `visit_r`. The null literal alone supplies no type. A live
context still needs an explicit specialization.

### Process termination

A fixed native function with a void result and ordinary scalar inputs can
declare `(@pragma (c-ext-process-exit))` if it always terminates the entire
process. Wove checks all operands before excluding that direct call's edge
from ownership joins. The call stays explicit. A thread exit, a nonlocal
transfer or a callback that can return control to the caller cannot make this
promise. Any registered handlers must respect the same guarantee. Ordinary
void calls and indirect references confer no exemption.

### Retained static character inputs

`(@pragma (c-ext-static-cstr text))` passes a direct, NUL-free string literal
as immutable, terminated static storage that native code may retain. Named
strings, borrowed views and temporary or local storage remain ineligible.
Present retained strings require an executable image.

Adding `(c-ext-nullable text)` to the same fixed bridge formal allows literal
`null` and native null constants such as `NULL`. Absence passes a native null
pointer without creating backing storage or a loan. The formal remains
`&[]u8`, and every present argument keeps the same static-storage restrictions.
The contract does not apply to macros, variadic calls or mutable formals.

Use `(c-ext-static-mut-cstr text)` on a fixed function for a retained
writable pointer. The same literal restrictions apply. Each call site has
its own writable static byte array initialized once. Native writes persist
on later visits to that site. Callers must coordinate concurrent access.
The original Wove literal remains immutable.

A fixed `value-storage` owner may opt into field moves with
`c-ext-transferable`. Its destructor receives the stored value, including
a live zero. Adding `c-ext-thread-safe` to that owner promises concurrent
reads by value and final destruction on any thread. Calls borrowing such
a handle on a worker still require their own `c-ext-thread-safe` contract.

### Thread-specific storage

Create an empty key with `(native:alloc SpecificKey)`. Pass its mutable
address to `pthread_key_create` or `tss_create` with `null` or a direct `fn-ref` taking one
`SpecificPointer` and returning `void`. The callback and its callees must
meet the concurrent entry rules. The pointer carries no permission to
read a payload. Success
activates either kind of key even when its native value is zero.
An inline callback with one opaque scoped input and a void result may
declare `(c-ext-null destroy)` to admit only an absent function pointer.

The setters take a direct literal or null to clear the calling thread's
association. POSIX uses immutable static bytes. C11 uses writable static
bytes for its mutable pointer parameter. The getters support only immediate
presence tests. Deleting a key consumes the key without invoking a destructor.
Coordinate all key uses before deletion or automatic cleanup.

### Allocating byte outputs

A native `char *` alias with `(c-ext-owned allocated-bytes)` owns a replaceable
allocation released with `free`. Use `(let-mut line (native:alloc ByteOutput))`
for an initially empty slot. The native call receives its address as `char **`.

* `(c-ext-resize-bytes line capacity)` also takes the caller's mutable
  `size_t` through a `size_t *`. For reuse, keep the capacity returned with
  this allocation. A failed line read can leave an allocation to free.
* `(@pragma (c-ext-allocate-bytes))` on a mutable output requires an empty
  slot. Negative status discards the unspecified output without reading it.
* A nonnegative result gives the readable byte count, excluding the trailing
  NUL. Embedded zeros count as data. Use `(native:tail-report &line)` and
  `(native:tail-load &line index)` for a checked `u32` length and single-byte
  reads. The report traps if the native length exceeds `u32`. A `u32` or
  `u64` index is checked against the full initialized byte count before
  accessing the allocation, independently of the report.
* Each writer requires exclusive access and invalidates the previous count.
  A presence check reports allocation ownership alone. It never authorizes
  reads after failure. The slot cannot lend an escaping pointer or byte view.

### Retained native stream buffers

A bridge can give a fixed pointer factory a `(c-ext-fresh)` promise. It allows
one configuration of the original immutable local before other operations.
`(c-ext-before-use stream buffer)` marks the configuration. Check for null
first. Keep the configuration in the same block as the factory. Intervening
calls, including calls inside configuration operands, cannot prove freshness.
A failure status from configuration does not authorize early reuse.

On a factory's mutable array formal, `(@pragma (c-ext-retain-result))`
lends that array to the returned owner. Both retention forms require an
explicit nullable array contract with a native count or constant bound.
Null keeps the supplied scalar operands unchanged. Declare each non-null
backing array before the handle so automatic cleanup closes it first.
Use separate storage for the stream contents and buffering.

```wove
(let-mut bytes ([]:alloc Char 64u32))
(let-mut scratch ([]:alloc Char BUFSIZ.to-u32))
(let file (call fmemopen (&mut bytes) (int:convert Size bytes.len) "w"))
(if file.is-null (then (return 1i32)))
(call setbuf &file (&mut scratch))
(let written (call fputc 65i32 &file))
(let status (call fclose (move file)))
```

For output streams, `(c-ext-defer-elements result count)` pairs an empty
`(c-ext-owned allocated-elements Element)` pointer slot with a mutable native
`size_t`. Both slots must be whole locals. The native call receives both
original addresses. A failed setup retains no handle. On success the two
loans last until the declared destructor runs, even across a flush.
Declare the destructor in the handle’s bridge with one consuming handle
parameter and an `i32` return, including for automatic cleanup.

* Bind an explicit closing status in the same block, or let the owner close
  at block exit. A zero status transfers the final allocation to the slot,
  including an empty allocation. Its cleanup uses `free` exactly once.
  A failed setup or close restores the previous size without reading either
  failed output. A failed close still consumes the stream.
* After close, check the slot for presence. The count excludes the terminator
  and measures `char` elements for `open_memstream` and `wchar_t` elements for
  `open_wmemstream`. `native:tail-report` checks the native count fits `u32`.
  Use `(native:tail-load &output index)` for a zero-based `u32` or `u64`
  index checked against the native element count and addressable range.
  Declare `u8` for unsigned byte access or a native integer alias such as
  `WChar` for typed reads. Embedded NULs count as data. The trailing
  terminator is outside the readable range.
* Keep the original handle in its local binding. Reopening, escaping, moving
  to a different owner or using retained storage before close is unsupported.
  A failed setup still requires leaving the binding scope before slot reuse.

### Returned native regions

A bridge can give an opaque `void *` result the owner contract
`(c-ext-owned (drop munmap) (sized-region -1))`. The acquisition's native
`size_t` formal carries `(@pragma (c-ext-region-length))`. The owner retains
the original byte count and base address. Only the declared minus-one
sentinel means failure. A successful zero address remains live.

* `(c-ext-region-bytes base length)` checks the native byte count against
  the owner before entry. Use a mutable loan for protection changes.
* Mark the mutable release formal with `(@pragma (c-ext-end-region))`.
  Release requires the original size. The native `i32` status passes through.
  Zero retires the owner. Failure preserves it for retry or scope cleanup.
* `(c-ext-owned (drop shmdt) (region -1))` models an address without a
  known extent. Only the matching exclusive release can borrow it.
* Mark the exclusive original with `(@pragma (c-ext-replace-region))`
  and pair it with the original length using `c-ext-region-bytes`.
  The function must return the same sized owner type and mark its new
  length with `c-ext-region-length`. Both counts must be nonzero and the
  old count must match exactly. The bridge promises the old range stays
  live on failure. Success retires the original even at the same address.
  Only the returned owner then carries the new cleanup extent.
* `(c-ext-allow-bits flags MREMAP_MAYMOVE)` permits zero or any subset
  of the named mask. It rejects all other bits before the native call.
* `(c-ext-forbid-bits flags MAP_FIXED)` rejects a captured `i32` flag word
  with any of the specified bits set. The caller still supplies the flags
  and the explicit null address hint.

Region owners grant no direct memory access. An inactive owner has no
automatic release obligation. A live one releases the complete acquisition
on scope exit.

### Synchronized native controls

```wove
(use c-header "<pthread.h>" (only (value PTHREAD_ONCE_INIT) pthread_once))

(let ready (native:static PTHREAD_ONCE_INIT))

(fn start (params) (returns i32)
    (body (return (call pthread_once &ready (fn-ref initialize)))))
```

Declare the control at module scope. Each binding creates a distinct object
initialized by its native macro. Imports of that binding use the same address.
The binding cannot be reassigned, copied, embedded in a record or array, or
borrowed beyond a direct synchronized call. The native operation may change
the control internally. The initializer callback takes no arguments and
returns normally without recursively entering the same control.

In a bridge, mark an opaque native struct with `(c-ext-static-control)`
and declare the initializer as a `let` macro of that exact type. Mark each
shared control parameter with `(c-ext-synchronized)`. The bridge promises
synchronized access through the original address. The callback uses
`c-ext-callback-sync`. The C11 equivalent uses `ONCE_FLAG_INIT` and
`call_once`, which returns void.

### Native integer prefixes with byte payloads

A bridge can declare a signed or unsigned native integer prefix followed
immediately by payload bytes. Construction requires the supplied `i64` to fit
the native type. A native writer must return prefix values representable as
`i64`. For example, `<sys/msg.h>` uses signed `long` in
`(type Message (@pragma (c-ext-owned byte-prefix)) (c-type "long"))`.

* `(native:alloc Message 3i64 "abc")` checks the prefix conversion and
  copies the shared bytes. `(native:alloc Message 7u32)` reserves space
  for seven bytes and the prefix without making either readable.
* On a fixed native call, `(c-ext-prefix-bytes buffer count)` pairs the
  storage loan with a native integer byte count. A shared loan requires
  initialized storage and checks against the readable length. A mutable
  loan checks capacity and invalidates previous contents before entry.
  Its native signed result must be negative on failure or give the number
  of bytes initialized, excluding the prefix. Zero publishes just the prefix.
* `(native:tail-load &message)` reads the prefix as `i64`.
  `(native:tail-report &message)` returns the readable length as `u32`.
  `(native:tail-load &message index)` reads one byte below that length.
  All three require initialized storage. Moves transfer the allocation,
  and scope exit releases it.

### Terminated original character inputs

`(@pragma (c-ext-cstr-view text))` on a fixed synchronous bridge function lends
an original ordinary character view after checking that its supplied extent
contains NUL. The formal's shared `&[]u8` or exclusive `(mut []u8)` permission
selects `const char *` or `char *` respectively. A resolved Wove native alias
explicitly declared with `(c-type "char")` is also eligible; imported and renamed
aliases retain their defining identity. Other integer/record elements and fixed
views remain rejected. No width inference or C-header inspection classifies a
native typedef. Existing initialized-value, exact element identity, overlap,
exclusive/shared loans and parent lifetimes remain required.

The view extent includes its own terminator. The check searches only that
extent, preserves errno, and passes the original whole-view or subview address.
It allocates no argument storage, copies nothing and appends nothing. NUL may
occur before the end: trailing bytes and the original view extent remain
unchanged. A present empty or unterminated view traps at the authored input
argument before native code runs, even if neighboring backing contains NUL.
A mutable call may consume its terminator; the pragma promises no post-call
termination, and a later call checks the current original bytes again.

A separate `(c-ext-bytes text capacity)` may constrain the same builtin-u8
formal, in either directive order. Termination is checked within the complete
supplied view, independently of the strict byte bound. The terminator may lie
beyond capacity, including capacity zero. Native operands and the original
view extent remain unchanged. Exact repeated directives are accepted; conflicting
bounds, nonpositive policies, void-pointer adapters and copied-string modes
cannot replace this composed contract. Its storage must be present.

An explicit `(c-ext-nullable text)` may appear in either metadata order for the
unbounded original-view contract. An absent argument passes the exact declared
native pointer null without scanning storage or adding a loan; a present empty
view still fails. Without that declaration, null is rejected. All operands retain
existing single-evaluation, element-identity, lender and loan rules. An original
mutable view grants only its already declared call-scoped exclusive permission.

An opaque `(type Timer (@pragma (c-ext-owned (drop timer_delete) value-storage)) (c-type "timer_t"))`
keeps initialization separate from the native bits. A `c-ext-init` operand
receives the original slot address. After zero status, a shared reference
passes the stored identifier by value, even if it is zero. A consuming
parameter or scope cleanup passes that same value once to the destructor.
An inactive slot has no destructor obligation. Mutable access after
initialization and nullable handle arguments are unavailable in this mode.

A native record reference formal may declare
`(@pragma (c-ext-require-field sigev_notify SIGEV_NONE))`. The named direct
`i32` member must equal the native constant before the call. The check uses
the captured address and leaves the record unchanged. With explicit
`c-ext-nullable`, a literal null passes through without reading any field.

A bridge can add `(c-ext-callback-case sigev_notify SIGEV_THREAD)` to
the complete case below. Both alternatives select the same integer member
with distinct constants. The callback case takes exactly that selector,
one `c-ext-callback-payload` union, a direct thread callback accepting the
same union and returning void, and every pointer marked `(c-ext-null)`
as literal `null`. Omit the callback and its null-only pointers for the
ordinary alternatives. The ordinary complete case then counts only its
own fields. Partial callback groups are invalid.

The native API must copy the selected value and function address or keep
the request pinned through its last access. The caller must keep code
loaded through all deliveries, including invocations that outlive removal
or overlap each other. No callback captures the registration's storage.
A notification never proves completion or joins previous invocations.

A native record can declare `(@pragma (c-ext-complete-case sigev_notify SIGEV_SIGNAL))`.
For a guarded reference to that same member, a directly constructed local
with every field explicitly initialized selects this alternate constant.
The selector must be an `i32`. Other fields may be integers or single-arm
integer input unions. Omitted fields never establish the alternate case.
A mutable binding requires a fresh constructor with no intervening access
and no loop back-edge across the borrow. Otherwise the original guard
applies. Clang resolves both native constants.

```wove
(let event (TimerEvent:new
    (sigev_notify SIGEV_SIGNAL)
    (sigev_signo SIGUSR1)
    (sigev_value (TimerValue:new (sival_int 0i32)))))
(let status (call mq_notify queue &event))
```

A managed native storage type may declare one initializer predicate:

```wove
(type Object
 (@pragma (c-ext-owned (drop destroy) storage)
          (c-ext-init-bit ignored Flags NATIVE_IGNORE))
 (c-type "native_object"))
(fn initialize
 (@pragma (c-ext-init object)
          (c-ext-capture-init-bit object ignored flags))
 (params (object (mut Object)) (flags Flags))
 (returns i32))
(fn consume
 (@pragma (c-ext-array output count (unless-init-bit object ignored))
          (c-ext-nullable-when-no-access output))
 (params (object &Object) (count Size) (output (mut []Record)))
 (returns i32))
```

The declared selector is an exact builtin or native integer type. The initializer
binds its ordinary by-value flags formal to that same type and native constant;
Wove does not inspect private native fields or interpret constant values. After
all actual argument effects and successful validation, the original typed
`(flags & NATIVE_IGNORE) != 0` result is staged without allocation or failure.
Only the existing successful initializer status rule publishes its evidence.
Failure, unmarked reinitialization, public preparation writes and other native
operations that may mutate the represented state invalidate it. Local moves
retain the same resource and evidence; replacement adopts the incoming resource;
existing supported ownership, lender, lifecycle and cleanup rules remain in force.

A consumer requires an ordinary nonnullable active readonly storage loan and the
same declared predicate. Matching successful set evidence suppresses the original
array count before narrowing or overflow checks. Missing, invalidated, clear or
mismatched evidence keeps the ordinary original-count obligation. Native pointers,
counts, flags, results and backing remain unchanged. Other selected obligations
remain independent: a first-record input interval still requires one present,
initialized native record even when output access is suppressed or count is zero.

The new explicit `c-ext-nullable-when-no-access` policy permits null only when
all selected obligations access zero elements. It composes with the conditioned
ordinary by-value array form above; it cannot replace an existing unconditional
or original-zero absence promise. `c-ext-nullable-when-zero` continues to require
the original count to be zero, even when initializer evidence suppresses output.
The initial slice accepts one predicate per storage type, success-selected
storage initialization and ordinary fixed-prototype counted arrays. Reference,
literal, canonical-constant, capped and spare count contracts, independent element
widths, always-active initialization and macro/variadic calls require separate
composition support. Duplicate or malformed declarations are rejected.

A fixed native function may read an original byte interval from the first
record of an ordinary native array:

```wove
(@pragma (c-ext-cstr-view text)
         (c-ext-array records count)
         (c-ext-cstr-range text (first records start end)
           (when-bit flags NATIVE_CONST)))
```

When the captured native bit is set, Wove validates the original array count,
presence, capacity and native element layout before reading either direct field.
The first record is required even when `count` is zero. Both declared integer
offsets are read once after all argument effects, preserving native width and
negative values. They must satisfy `0 <= start <= end <= text.len`. Empty and
one-past intervals are accepted; the original source base, array pointer, count,
flags and native result are unchanged. When the bit is clear, the original bounded
NUL check remains required and neither record field is read. Existing borrowing
and native array initialization rules remain in force.

Use `when-defined-bit` for an explicit macro-absence fallback, with the same native
constant policy described below. This slice requires a nonnullable readonly
variable source view, direct signed builtin or declared native-integer fields,
an ordinary native record array, an ordinary by-value integer count and selector,
and one source relation per array. Native aliases retain Clang's declared
semantics. Literal, constant, reference, capped and spare count contracts,
independent element widths, macro/variadic calls, copied or independently bounded
source views and duplicate relations are rejected. Array nullability remains its
existing separate promise: an interval-selected call always needs a first record,
including at zero count; `c-ext-nullable-when-zero` still tests the original count
on the ordinary path.

A fixed native storage initializer may additionally declare:

```wove
(@pragma (c-ext-init object)
         (c-ext-cstr-view text)
         (c-ext-cstr-end text object endpoint (when-bit flags NATIVE_CONST)))
```

This contract replaces NUL-delimited input with the original half-open interval
`[text, object.endpoint)` when the caller's captured native flags satisfy
`(flags & NATIVE_CONST) != 0`. Clang evaluates that authored predicate using the
actual native constant and captured native-typed flags, including compound or
computed values. Wove neither interprets the constant's value nor recognizes
library flag names. The bridge author promises the corresponding native behavior.
When the bit is clear, the original bounded NUL check remains required and the
endpoint is neither read nor required to be prepared.

Use `(when-defined-bit flags NATIVE_CONST)` instead when the bounded behavior
exists only while the canonical native name is a preprocessor macro. Clang's
`defined` predicate selects the entire conditional check when that macro is
present; otherwise only the original NUL-view check remains. The bridge's Wove
metadata is still validated unconditionally. Enum constants count as absent under
this explicit policy; ordinary `when-bit` continues to accept them. An optional
constant annotation alone does not select this policy. A defined but unusable
macro and direct use of an absent constant remain native compiler errors.
Imported aliases use the defining native name, with argument capture and
initializer lifecycle ordering unchanged.

The source must be a nonnullable readonly ordinary character view. The owner
must retain its exact existing storage-initializer contract, and `endpoint` must
be its explicitly selected preparation field with a nominal byte-cursor type.
The selector is an unadapted by-value integer formal; its bit operand names an
authored native integer constant. Imported aliases retain defining identities.
Nullable, mutable, copied-string, independently bounded, macro and variadic
adaptations and duplicate clauses are outside this contract.

Arguments evaluate once in existing order. After every argument effect, the
bounded branch requires the exact still-current original allocation, a definite
current constructed cursor member, and independently valid equal exact source
windows with all current read permission, lenders and lifetime obligations.
Missing evidence makes a selected bounded call trap before any member load or
native entry; a dynamic flag-off call can still use the ordinary NUL contract.
Runtime checks require present source and endpoint pointers and inclusive
containment through one-past. A present empty interval is allowed subject to the
native API's own behavior; a null-backed empty view is rejected. No endpoint
byte is read, and the original source address, bytes and native flags are passed
unchanged. All call checks finish before initializer count preparation; only
the actual native return updates existing initialization and cleanup state.

This slice recognizes existing exact whole immutable formal, module and current
owner descriptors, including supported immutable copies and same-window joins.
An ordinary same-type borrowed return retains its declared lenders, but `(from source)`
proves lifetime rather than equal descriptor bounds. Such calls do not retain an
exact-window witness, even if a particular callee returns its whole input.
Direct descriptor copies retain their independently established identity.
Readonly ranges captured in non-repeatable checked regions retain their exact
original parent descriptor, canonical element and the once-evaluated start and
end capture. Copies and equal joins preserve that capture; nested ranges retain
the complete parent chain. Later writes to the original bound variables do not
change an already captured descriptor. Independently captured ranges do not gain
equality from equal owners, bounds or pointer bits.

Ranges created in loop bodies, conditions or bounds can retain exact window proof
when both checked endpoint expressions are literal u32 values and the parent is
an incoming or module whole descriptor, optionally narrowed by captures made once
before the loop. The original site, endpoint rows, canonical type and complete
parent identity remain part of the proof; different capture sites stay distinct.
Bounds read from bindings or computations, owner allocation occurrences and
unknown parents remain unsupported. A descriptor captured once before a loop may
still be copied in it.
Mutable range authority, ordinary borrowed-result identity and opaque or null-mixed
constructor alternatives remain outside this slice.
An initializer invalidates current member knowledge even after failure; retained
source history and ordinary move, replacement and cleanup rules remain in force.
For example, an authored Darwin `regcomp` bridge may select `re_endp` and
`REG_PEND` without a detached C-string copy; native status and flag-off behavior
remain those of the complete raw API.
An explicit existing scoped result may retain the original present lender; it
gains no pointee, position, extent or ownership authority. Existing native
alias-output declarations keep their separate readonly source admission.
Copied `c-ext-cstr`, `c-ext-cstr-raw`, static-string and pointer-offset adapters
retain their separate contracts and are not composed with this mode.


Native call array bounds use the same canonical native integer constant
contract: `(c-ext-array buffer COUNT)` accepts a constant in the defining
bridge, including a bridge-local imported or renamed constant. A same-named
parameter takes precedence and retains its existing integer/access checks.
Literal and parameter bounds keep their existing behavior. The native bound
is evaluated once by the width-preserving extent check before entering C;
negative, oversized and insufficient capacities trap without truncation.
The original pointer and other native operands are unchanged. Shared and
mutable views retain their element identity and ordinary loan rules.
An authored exact read-only integer expression macro such as
`(let LIMIT (@pragma (c-ext-macro)) Size)` may also supply a call bound.
Call bounds also resolve ordinary visible native value imports in the declaring
Wove module, including renamed imports. Bridge-local declarations and private
selectors take precedence; the caller's imports do not supply missing names. The
canonical native declaration, integer type and required headers remain attached
to the bound. A missing native expression remains a compilation failure even
when an explicit null DATA argument suppresses its runtime read.
The current native expression is evaluated once for each present bounded
argument, after all actual arguments have been evaluated. Explicit nullable
absence skips this unused bound expression and reaches the original native
null path. Plain storage globals and noninteger expressions remain invalid. Converted
`c-ext-macro-lossless` values retain their separate conversion contract and
cannot supply this native call bound.
This runtime call contract does not admit expression macros in inline array
layouts or native bit selectors, which retain their constant requirements.

A bridge can declare a brace initializer as
`(let IN6ADDR_ANY_INIT (@pragma (c-ext-initializer)) IPv6)`. For a plain record each read
forms a C compound literal of the declared native record type. Clang
expands the original identifier. The bridge promises an independent value
including any hidden fields. Declared nested fields must also be plain
values. Pointer loans, union arms and fixed-location
controls cannot be initialized this way. For a shared or mutable address,
bind the result to local storage first. A native object such as
`in6addr_any` still has its own global address.

For an address owner with a destructor and no variable tail, the same
marker promises a complete, active native object with default state.
Use it directly in a mutable local, for example
`(let-mut lock PTHREAD_MUTEX_INITIALIZER)`. The native object is initialized
at its block address on each entry. Loans and explicit destruction use
that address. The binding cannot be copied, moved to another owner or
replaced. Normal scope exit destroys a still-live object before its
storage expires. Release outstanding holds first. This form does not
create a shared module static.

A byte copy can declare
`(@pragma (c-ext-array destination (through-byte source character count)))`.
The original shared `&[]u8` source and writable `(mut []u8)` destination
must both cover the prefix through the first matching byte, inclusive,
or all `count` bytes when there is no earlier match. A match can stop
the scan before either view reaches the count. The count must be a
nonnegative by-value integer. Both views require backing even at zero.

For an unbounded search,
`(@pragma (c-ext-array input (require-byte character)))` requires a
match inside the original shared byte view. Missing matches trap at the
input. Both forms compare the low byte of the supplied `i32` selector,
capture the arguments once and pass the original pointers and scalar
values unchanged to the fixed native function. An explicit interior
result may retain the search input. A copy result can retain the
destination without promising an in-view position.

Use `(c-ext-array input (through-zero))` on a shared or mutable integer
view to require a zero element within the original storage. The check
preserves the original pointer and examines whole elements. Explicit null
skips the search only with `(c-ext-nullable input)`. Present empty views fail.

A fixed native function can derive a writable element requirement from an
original typed source with
`(@pragma (c-ext-array destination (through-zero source)))`.
The destination is a mutable view and the source is a shared view with the
same canonical built-in or native integer element identity. The relation also
defines the source's native pointer transport; no separate source bound, count
operand, copied terminator or preliminary native length call is needed.
All actual arguments are captured once in their existing order before extent
checks. At the first related destination check, the source's original backing,
element width and representable byte extent are validated, then whole typed
elements are searched within that view through the first zero. The resulting
required element count includes the zero and is reused for other destinations
that name that same source formal. Missing termination traps at the source
actual; insufficient destination capacity traps at the destination actual.
Trailing source storage after the first zero is not part of the required copy.
The native call still receives the original pointers and every original operand;
checks do not change native results or errno. Existing loans, overlap checks and
explicit result lenders remain in force. This initial relation requires fixed
arity and present, unadapted views; nullable, macro, variadic, byte-string and
scratch terminated-array compositions retain their separate contracts.

For concatenation, use `(c-ext-array destination (append-zero source))`, or
`(c-ext-array destination (append-zero source count))` to bound the copied
source prefix by an original by-value integer formal. The destination must
already contain a typed zero within its writable view, including when COUNT
is zero. At each destination's existing extent frontier, its zero-inclusive
prefix is checked first. The source's nonzero prefix is then captured once
and reused by other destinations naming the same source formal and policy.
The remaining destination capacity must fit that copied prefix; the check
subtracts from capacity rather than adding potentially overflowing counts.

The counted form reads at most COUNT source elements. It accepts an earlier
typed zero or exactly COUNT nonzero elements, without requiring an extra
source terminator. Exhausting the source view first fails at the source
argument. A negative count fails at the count argument. Large unsigned counts
can succeed when a zero occurs within the source view. COUNT zero performs
no source element read but still requires original nonnull backing and the
declared element width. The native pointer and count are forwarded unchanged.
Source and destination have the same canonical integer element identity;
existing loans, overlap checks and explicit result lenders remain in force.
Conflicting source policies or different count formals cannot share a source.
The fixed, present, unadapted-view restrictions of `through-zero` also apply.

For a fixed function with `(c-ext-array buffer count)`, write
`(buffer (@pragma (c-ext-positive-count)) (mut []Char))` to require
`1 <= count <= buffer.len` before entering C. The same rule works on shared
views. The count must be a named by-value integer and is evaluated once.
With `(c-ext-nullable buffer)`, explicit `null` skips the bound and forwards
the original count. A present empty view still fails. Ordinary array bounds
continue to allow zero. This marker cannot combine with spare capacity,
conditional absence, a computed extent or a mutable count slot.

A fixed native function can additionally declare
`(c-ext-array-spare buffer count N)`. Pair it with the exact existing
`(c-ext-array buffer count)` relationship, in either metadata order. DATA must
be a present writable typed view; COUNT is the same admitted by-value integer
or original mutable integer-reference formal. N is a complete unsigned decimal
literal from 0 through 4294967295. Exact repeated declarations are accepted;
conflicting counts or amounts, nullable DATA, macros and variadic signatures
are rejected.

After the ordinary sign, high-bit, element-layout and prefix checks, the bound
requires `N <= buffer.len - initial_count`. It reuses the once-read original
COUNT snapshot and avoids `count + N` overflow. The native pointer, count,
width, argument evaluation and loans remain unchanged. The extra elements
must already be initialized inside the supplied original writable view;
this contract does not allocate, resize the view or initialize storage.
Every invocation requires the declared margin, including an empty prefix or a
call that ultimately finds an existing element. Existing explicit zero-access
promises and element-width obligations retain their separate meaning.

A fixed native bridge can independently declare an inclusive count domain:

```wove
(@pragma
  (c-ext-array buffer count)
  (c-ext-count-domain count 0 IOV_MAX)
  (c-ext-nullable-when-no-access buffer))
```

The domain names the original by-value integer count formal. Every explicit
ordinary array relation using that count receives the same interval, regardless
of metadata order. The interval decision precedes descriptor-sized count
conversion and is captured once per original count. Native signedness and
width are preserved, including integers wider than `uintmax_t`.

Outside the interval, the bridge author promises that the native call accesses
no array elements. Wove skips the corresponding capacity checks and forwards
the original count and pointer. The native call still determines its result
and errors; this declaration supplies no success or native-input-validity promise.
Inside the interval, the original element, extent, permission and lifetime
requirements remain in force.

Endpoints are bare unsigned decimal literals in `0..=4294967295` or selected
native integer `const` declarations in the defining bridge. Native constants
retain their original identity and value in C. Their availability depends on
the actual header, target and feature namespace: `IOV_MAX` must be available
where this example is used. Missing or unresolved endpoints are failures and
never evidence that a count lies outside the interval. Runtime expression
macros and `sysconf` results have no interval-bound contract in this slice;
an indeterminate runtime limit cannot suppress an access check.

Null permission is independent. `c-ext-nullable-when-no-access` admits explicit
null when the original count is zero or outside the interval. An existing
`c-ext-nullable-when-zero` policy still requires exactly zero, even outside the
interval; unconditional `c-ext-nullable` retains its existing promise.
This first slice does not compose domains with capped, initializer-conditioned,
spare-margin or referenced-count relations, macros or variadic signatures.

A fixed native signature can use
`(c-ext-array vector (ceil-div length getpagesize))` to require one element
per complete or partial group of bytes. The last name designates a native
zero-argument function returning `i32`. The bridge promises its result is
stable for the operation. Bind it explicitly, for example
`(let page (call getpagesize))`, before `(call mincore &area length (&mut vector))`.
The nearest preceding immutable direct result in the current or an enclosing
block supplies the divisor. A renamed import retains the native symbol.
A mutable binding, a derived value or a result confined to another branch
cannot establish the bound. The compiler neither invokes the producer nor
adds an argument. Before the native call the check rejects nonpositive
divisors and counts outside the unsigned 64-bit range. It computes the
quotient plus one for a nonzero remainder before checking the captured
view capacity. The original count is passed unchanged.

A fixed native signature can declare
`(c-ext-array buffer (scaled count factor bias divisor))`. The required
element count is `floor((count * factor + bias) / divisor)`. The three
coefficients are unsigned decimal u32 literals with positive factor and
divisor. The original by-value integer count is captured once and forwarded
unchanged. For present storage, Wove rejects negative counts and counts above
u32 before evaluating the formula in u64, then checks the result against the
view length. An unconditional `c-ext-nullable` skips this check for null.

For example, `(scaled bits 1 7 8)` requires enough octets for a bit prefix.
The NSAP formatter needs two digits per octet, a dot after each odd octet
that has a successor, and a final NUL. The bound is `(scaled length 5 2 2)`
on Linux and `(scaled length 5 6 2)` on Darwin to include the `0x` prefix.
Its result is immediate even with a caller destination because null selects
shared storage.

A bridge can author a capped maximum access requirement with
`(c-ext-array buffer count (cap N) (negative cap))`. This fixed-prototype
contract requires an original by-value integer count formal and an unsigned
u32 decimal maximum. Both policy forms are required. For nonnegative counts,
the required capacity is `min(count, N)`; for negative counts it is `N`.
The original count is still captured once and forwarded unchanged to C.
The cap is applied before narrowing the mathematical access requirement into
the descriptor domain, including native aliases and integers wider than u64.

This describes maximum possible access, not an actual write count or a promise
that the output is initialized. The bridge author must assert the bound and
native valid-input domain for the target; a bounded access requirement does not
make otherwise invalid native requests valid. No API name is recognized by the
compiler. Existing element identity, size, backing, permission and lifetime
checks remain in force after all argument effects. Exact-prefix spare-capacity
and callback/count relations are separate contracts and cannot be substituted
with a cap. Native macros, variadic tails and reference counts are excluded in
this slice.

A capped contract can compose with explicit unconditional native nullability,
or with `(c-ext-nullable-when-zero buffer count)` naming the same original
count. Zero access alone never authorizes a null pointer. Under conditional
nullability only the original zero count admits explicit absence; negative
counts remain nonzero even when the authored cap itself is zero. A present
zero-capacity view still retains the normal descriptor and loan checks.

An authored `(c-ext-nullable buffer)` can accompany `c-ext-array` in either
order on a fixed native function prototype. It accepts the existing explicit
`null` argument without constructing a view or lending storage. Only that
absent argument skips its descriptor capacity check; other operands are still
evaluated once in source order and passed unchanged, with no count-zero rule.
A present empty or short view retains the ordinary bounds checks and shared
or mutable loan rules. An absent argument cannot supply a required borrowed
return source or scratch lender. This adds no optional array value or nullable
borrowed result transport. Returned `cstr` snapshots still distinguish null
from a present empty string and own their copies before native backing reuse.

For native functions that permit null only at a zero count, use
`(c-ext-array buffer count)` together with
`(c-ext-nullable-when-zero buffer count)`. Both directives name the same
by-value integer formal. Either order and exact repeats are accepted;
unconditional nullability, different count formals, literal or selected-constant
bounds, count references and other count adaptations cannot replace this
relation. Macros and variadic functions remain excluded.

Every operand is captured once in source order. An explicit null argument then
checks the original typed count against zero, without narrowing, before native
entry or adaptation scratch preparation. A nonzero count traps at the authored
null argument. This includes negative signed counts and high bits of native or
128-bit integers. A present view still uses the ordinary element capacity,
permission and loan checks, including at count zero. Zero never implies absence;
empty storage and pointer bits do not select the null path. Required borrowed
return sources and scratch lenders still need concrete storage. There is no
general predicate language or new optional-array representation.

Native inline fields support immediate `len`, `get`, and `set` operations on
the original record storage. Scalar typedef elements retain their nominal
identity, selected native size and C qualifiers. Stores require mutable Wove
storage; Clang also enforces the native declaration's qualifiers. A field view
cannot escape into a binding or a call argument.

Native scalar fields of complete non-owning records support assignment through
mutable locals and existing writable record references, for example
`(set settings/c_lflag flags)` or `(set (struct:get settings c_lflag) flags)`.
The value must have the field's exact declared Wove type, including native alias
identity. Nested native fields retain their original C names. The assignment
stores in the caller's original object after evaluating its value once; it does
not copy and replace the record. Native field access conservatively excludes
loans of the whole record rather than claiming that native members are disjoint.
Clang enforces the actual member's qualifiers and addressability, including
`const`, missing members and unsupported bitfields. Native owners, aggregate
replacement, unions and additional escaping reference lifetimes are outside
this scalar-store rule.

`c-ext-bytes buffer count` checks a byte view against its captured integer
count; `c-ext-bytes buffer size count` checks the product. Negative factors
are errors even when another factor is zero.

A typed array bound `(@pragma (c-ext-array data count))` may name an existing
mutable integer reference as `count`, for example `(count (mut Size))` with
`(type Size (c-type "size_t"))`. DATA may be shared or writable independently
of the count pointer's native mutability. The original count pointer is passed
unchanged to C. A strict byte product, `(@pragma (c-ext-bytes data width count))`,
supports the same count reference; its original `width` stays a by-value integer.

The initial referenced value is read once, at the first present bound using that
formal, after argument evaluation and earlier bounds. Further bounds for the
same count formal reuse that value. Negative factors fail even when the other
factor is zero; products must fit the original view, with checked native width
and signedness. Updating the count in C does not resize a Wove array, enlarge a
view or establish newly initialized elements. This contract supplies no spare
insertion capacity. Readonly, nullable or erased count references remain
unsupported; unary byte counts and `c-ext-bytes-nonpositive` retain their existing
by-value count contracts. Count mutation grants no additional access to shared
DATA; its existing leases remain in force independently.

A bridge may explicitly declare `(c-ext-bytes-nonpositive buffer count)` when
the native function accesses no buffer bytes for a nonpositive count. Positive
counts retain the ordinary byte bounds check. This count-only policy changes
the access extent used for checking, never the original native-typed argument:
the call still runs with that value and preserves its other effects. It does
not allow null, overlapping exclusive loans, an incompatible element type or
an escaping borrow. Argument expressions are captured once in their existing
order. The policy applies equally to project and bundled bridges and may
compose with `c-ext-void-ptr`; it does not apply to a size/count product.

`c-ext-nonnull buffer` independently requires a bounded original `u8` view's
actual backing pointer to be non-null, even when the accessed extent is zero.
It accepts shared or mutable variable views with byte, nonpositive-byte or
`u8` array bounds, including the existing void-pointer composition. Multiple
formal names may be listed. It changes neither the native argument nor its
extent, permission or result lifetime. Native availability remains independent;
nullable policies, repeated facts and unsupported adaptations are errors.

All original arguments and bounds are checked before this runtime requirement,
which reports the original argument span before C is entered. Logical emptiness
alone proves neither presence nor absence. Unannotated user APIs retain their
existing NULL-plus-zero contract; no temporary backing is substituted.

A bridge parameter may name a complete non-owning native `struct` directly.
The argument retains its canonical declared C type, including imports and
renamed selectors. Wove evaluates it once in the existing argument order and
passes its captured value; Clang applies the native aggregate ABI. Native
callees may modify their local copy without changing the caller's record.
Ordinary type, value and loan checks still apply. An owner, owning field or
caller-backed borrowed descriptor does not become an implicitly copyable
native record. A native readonly `let` may expose a complete non-owning record
object. Function-local reads and copies keep its canonical type; `&object` lends
the original native storage to an exact shared native or Wove helper formal for
the call. Local mutable copies can change without changing the native object.
A readonly expression macro or a fixed-arity macro call may also produce
a complete independent native value, including a fieldless representation
such as C `double complex`. The value is copied at its declared native type.
An expression supplies no addressable global storage. Lossless numeric macro
conversion, writable globals, integral `const` and handle contracts remain separate. Clang owns
native completeness and the actual declaration. A record is never an integer extent.

A fieldless native record with `(@pragma (c-ext-equatable))` promises
that its native representation supports equality. Use `(:eq? left right)`
or `(:ne? left right)` with the same nominal type. This grants no ordering,
numeric conversion, dereference or invocation. On a fixed native call,
`(c-ext-accepts action SIG_DFL SIG_IGN)` limits the by-value formal
`action` to those direct header macros or their resolved import aliases.
A local copy or returned value cannot satisfy the list, even after an
equality test. A declaration can expose other values of the type for
comparison alone. For example, `SIG_ERR` is a possible result of
`signal` and `sigset`, while only `sigset` also accepts `SIG_HOLD`.

A pointer-valued header macro such as
`(let FE_DFL_ENV (@pragma (c-ext-macro)) &Environment)` can denote a
sentinel without accessible storage. A native parameter such as
`(environment (@pragma (c-ext-sentinel)) &Environment)` accepts either an
ordinary shared borrow or the named macro directly. The native record or
handle type must match exactly. For example, `dlsym` accepts
`RTLD_DEFAULT` and `RTLD_NEXT` as alternatives to `&library`.
Neither macro acquires a handle or permits a call to `dlclose`. The call passes the original expression to C. Wove cannot
store, return, address or dereference the sentinel, or use it to back a
borrowed result or a retained request.

Ordinary native scalar typedefs and complete non-owning native records can also
occupy Wove struct fields, fixed arrays and owned arrays, including nested and
generic layouts and Wove helper parameters and results. These storage forms
retain the original declared native type and its value representation; two
declarations remain distinct even when they spell the same C type. Native
values copy normally, while an enclosing owner still moves and runs its existing
cleanup. Slot initialization and loan checks still apply. Clang requires a
complete native representation when compiling storage by value. This does not
admit borrowed-only descriptors, managed native storage references or implicit
copying of embedded native owners.

Wove helpers may borrow ordinary native values with `&Sample` or `(mut Sample)`,
including native scalar typedefs and complete non-owning native records. Pass
`&value` or `(&mut value)` to lend the caller's original storage, and reborrow
the formal when forwarding to another helper or a native call. The exact
declaring type remains significant even when two aliases spell the same C
type. Mutable loans require writable storage; overlapping loans retain the
ordinary access rules. These call-scoped formals add no returned reference,
stored-reference field, callable-signature or owning transport capability.

Existing scalar and independent native value elements in fixed and owned arrays
may lend their original initialized storage to immediate shared or exclusive
reference formals. Indexed loans retain exact nominal identity, original backing,
alignment, checked bounds and once-only receiver/index evaluation. An exclusive
loan requires writable storage and keeps the containing array's conservative
conflict/lifetime boundary through all later operands and the call.

This does not add mutable reference-slot or retaining-payload write-through
support. A returned scoped alias from an indexed mutable native-record address
still needs its separate represented retention proof and is rejected when that
proof is unavailable ([composition audit #1357](https://github.com/wove-lang/wove/issues/1357)).
The equivalent already-supported named native-record source remains distinct.

The bundled `memcpy`, `memmove` and `memset` declarations return an opaque
`MemoryCursor (from destination)`, retaining the original mutable destination's
exclusive restrictions. Their counts use native `Size`; `memset` takes the full
native `i32` character operand. Original view extents and non-null backing are
checked even at zero count. Copy-source loans end with the call. Ordinary loans
still restrict overlapping `memmove` views, and the result supplies no pointer
access or position recovery.

Optional `mempcpy` retains its actual native destination-derived end pointer
under the same original-view contract. An exact-fit result may be one-past the
destination; this remains an opaque value without pointer arithmetic,
dereference or position recovery. Native header/profile availability applies.

An unowned native alias may declare `(@pragma (c-ext-scoped))` to carry
lender obligations while keeping its exact native by-value ABI:

```wove
(type Cursor (@pragma (c-ext-scoped)) (c-type "cursor_t"))
(fn select (@pragma (c-ext-cstr-view input))
    (params (input &[]u8)) (returns Cursor (from input)))
```

A fixed native function supplies the trusted result contract. An ordinary
Wove helper returning this type must declare its source and prove that every
returned loan derives from that exact parameter. Direct by-value parameters,
immutable local copies and helpers such as
`(fn relay (params (cursor Cursor)) (returns Cursor (from cursor)) ... )`
retain the caller's actual captured lenders. They grant no ownership,
pointee layout, bounds or dereference rights. Another raw alias with the same
C representation cannot erase the scoped capability.

A fixed native function can instead declare `(@pragma (c-ext-static-result))`
with a nominal `(c-ext-scoped pointer)` result. The bridge promises that
a non-null pointer refers to immutable storage valid for the program's
lifetime. No input supplies a lender. The original pointer can be tested
for null, copied and passed to a matching native input. This promise
supplies no length, writable storage, destructor or position relative to
an array. It cannot describe text invalidated by a later call, a locale
change or thread exit.

A fixed native function returning a nullable record borrowed from an
exclusive handle can declare `(@pragma (c-ext-cstr-field FIELD LENGTH))`.
The bridge promises an accessible integer member LENGTH giving the readable
record size in bytes and an inline terminated byte field FIELD. For example,
`readdir` returns a stream-backed entry. A live entry loan excludes another
read, repositioning and closing that stream. To keep the name independently,
copy it at the call site.

```wove
(let name (native:copy-cstr (call readdir (&mut directory)) d_name))
```

The operation requires the direct call and its declared field. It calls
the producer once and returns an optional owned byte array without the
terminator. Native null stays absent. The copy preserves the producer's
`errno`, so callers can clear it before the read and check it on absence.
The byte count must fit `u32`, cover the length member and extend past
the native offset of FIELD. The search stops at that count even for records
shorter than the declared struct. Invalid bounds, a missing terminator
or allocation failure trap at the copy.

For a fixed immediate pointer result, `(c-ext-thread-local-record Layout Outcome)`
promises that the record and its nested data remain readable on this thread
until the next lookup. `Layout` names a bridge snapshot schema and `Outcome`
names its owned two-variant enum. On Darwin, for example,
`(native:copy-record (call getgrnam &name))` evaluates the direct call once.
Null selects the empty variant. A present result copies the fields, including
optional text and each string in a terminated vector, before the next call.
A failed copy traps. The original call still returns a native pointer.

Pair `(c-ext-presence-only)` with `(c-ext-immediate-result)` for a pointer
whose contents may change concurrently. By default only a direct null test is permitted,
even when the consumer declares `c-ext-immediate-reader`. This prevents
copying or reading shared storage without proven exclusion.

On a fixed immediate pointer producer, mark one nullable writable byte
array with `(c-ext-text-destination)` on its formal. Its extent must be
a native constant or a scaled bound that reserves at least one byte even
at count zero. The bridge promises a null result or terminated text at
the start of the supplied buffer. For example,
`(native:copy-cstr (call tmpnam (&mut buffer)))` checks the native
bounds before the call and copies from the captured buffer on success.
The copy checks byte width, address identity and termination within the
view. A null result leaves the destination unread. An explicit null
argument never grants a copy, so a presence-only producer still permits
only a null test when it selects private storage.

A fixed native function with both markers may add `(c-ext-handle-query)`.
Its sole parameter must be a shared native handle with `(c-ext-null name)`.
The bridge promises that the scoped pointer result and read-only native
`let` values of that handle family have comparable identities and that
observing those values cannot invalidate the result. Use the direct call
on the left of `:eq?` or `:ne?` and a matching native binding on the right,
as in `(:eq? (call uselocale null) LC_GLOBAL_LOCALE)`. This grants no
ownership, storage, forwarding or dereference rights.

A native `let-mut` with `(c-ext-static-mut-cstr)` and a scoped pointer type
exposes a replaceable nullable pointer to NUL-terminated text. Use
`program_invocation_name.is-null` to test the current GNU name or
`(native:copy-cstr program_invocation_name)` for an independent optional byte
owner. Each operation reads the global once. A presence test grants no
authority over a later read. The pointer cannot escape or pass to another
call. Assignments require a string literal without embedded NUL and install
writable storage with static lifetime. Callers must exclude concurrent
replacement and mutation of the backing bytes during access, including
through native aliases. Existing project declarations with
`(c-ext-snapshot cstr)` and an optional byte owner retain implicit copies.

On a fixed function returning a scoped native pointer or nullable pointer owner,
`(@pragma (c-ext-cstr-result))` promises that a present pointer addresses
readable NUL-terminated text. `(native:copy-cstr (call getenv &key))` copies
the bytes before the terminator into an optional owner, preserving native
null, a present empty string and the call's `errno`. The operand must be
the original call. A pointer type or immediate-use restriction alone gives
no permission to scan for text. For example, `nl_langinfo` may return binary
data. A destination-backed result keeps its lender through copying, and the
owned copy remains usable after the destination changes.

For a fixed scoped pointer with `(from text)`, `(c-ext-terminated-result text)`
requires the same original view as the lender. It can be a checked
`(through-zero)` input or a writable `(through-zero source)`,
`(append-zero source)` or `(append-zero source count)` destination.
The bridge promises null or an alias into the view with a whole zero
element remaining. The cursor keeps the original loan. An explicit
`(native:copy-cstr (call wcsstr &text &needle))` copies the matching
suffix into an optional `[]WChar` and ends the call's loans. A match at
the original zero produces a present empty copy. For a writer, copying starts
at the actual returned pointer after the write. For example, `wcpcpy` returns
the final zero and gives a present empty copy. On a writable integer view with
`(c-ext-array text count)`, the explicit result marker promises a terminator
within the supplied count on every non-null return. For example, `fgetws`
supplies that guarantee. A count bound alone, as on `wcsncpy`, cannot
establish termination. An independent offset
remains available to project declarations via `c-ext-return-offset`.

For a fixed immediate pointer result, `(c-ext-terminated-result input)`
names the mutable integer view declared with `(c-ext-array input (through-zero))`
and `(c-ext-nullable input)`. The final `c-ext-resume` slot must retain that
same input. The bridge promises null or a pointer into this backing with
a whole zero element before the end of the backing. The native operation
may insert that zero. A continuation uses the same live exclusive loan.
Wove trusts this promise and does not retain a second runtime bound.

`(native:copy-cstr (call wcstok null &delimiters (&mut state)))` copies
the elements before the zero into an optional `[]WChar`. Both start and
resume take their exact element type from the input formal. The copy
preserves native null, present empty text and `errno`. Stored pointers
cannot be copied by this contract.

For a fixed nullable native owner, `(c-ext-terminated-result source)`
names a `(c-ext-terminated-array source)` formal. Its integer element type
also describes the independently owned result. The bridge promises a null
pointer or a separate allocation terminated by a whole zero element.
`(call wcsdup &text)` returns the native owner. An explicit
`(native:copy-cstr (call wcsdup &text))` consumes it, returning an optional
`[]WChar`. A present allocation is released once even when copying fails.
Null requires no release. A copy failure traps after cleanup.

For an immediate pointer whose representation depends on a selector,
mark one by-value native formal `(item (@pragma (c-ext-text-selector)) Item)`.
The bridge defining that nominal type marks each suitable constant, for
example `(const RADIXCHAR (@pragma (c-ext-text-choice)) Item)`. Together
these promise that a present result for that choice is readable through
its first NUL. The promise applies to every opted-in function using that
selector type. A function with different guarantees must use a separate
type or omit the marker. Unconditional text and presence-only contracts
cannot be combined with this one.

`(native:copy-cstr (call nl_langinfo RADIXCHAR))` copies the selected text
before any other call. A renamed import or immutable local chain retains
the constant's identity. An unmarked constant, mutable local, parameter
or computed item permits no such copy.
Keep the explicit locale live through the call and copy. Callers must
exclude concurrent changes to the locale or returned storage, including
other native lookups that can replace it. The resulting owned bytes are
independent of later lookups.

When the original call acquires a native pointer owner, the explicit copy
consumes the result and releases a present pointer once with its declared
destructor. A bare call such as `(call strdup &text)` keeps the native owner.
Only null can signal failure for a terminated text owner.

An immutable local initialized directly by such a call may be transferred
to an explicit copy. For example, after `(let saved (call strdup &text))`,
`(native:copy-cstr (move saved))` consumes the owner and returns independent
optional bytes. A null result stays absent. A wide producer keeps its native
element type. A presence test before the move is allowed. A previous loan,
even a shared handle loan, can expose the contents to native writes and
prevents the copy. A move inside a loop requires the initializer in the
same loop. Forwarded owners, mutable slots and stored borrowed pointers
carry no allocation proof for this operation.

A bridge can declare `(c-ext-allocated-when-null destination Owner)` together
with `c-ext-cstr-result` on a fixed scoped pointer result `(from destination)`.
The named destination must be a nullable writable array with a checked extent.
Literal `null` selects the named pointer owner. A supplied view lends the
original storage, which the compiler never releases as a native allocation.
For example, `(native:copy-cstr (call realpath &path null))` copies and releases
a successful allocation. Passing `(&mut buffer)` instead requires at least
`PATH_MAX` characters and keeps the buffer borrowed through the copy.

A native function marked `(c-ext-ambient)` either returns one optional
borrowed descriptor or accepts one bare descriptor. It preserves the
ambient environment. For example, an ambient lookup and reader use the
same nominal type as the explicit-locale pair.

```wove
(let maybe (call wctype "alpha"))
(if maybe.none? (then (return 1i32)))
(let letters maybe.unwrap)
(let first (call iswctype a letters))
(let second (call iswctype b letters))
```

A reader requires the original ambient lookup to remain valid on every
path, including while evaluating its other arguments. Pure operations and
native calls promising `(c-ext-preserves-ambient)` keep the proof. Other
calls and implicit native owner cleanup invalidate it. Ambient and
explicit owner sources are distinct.
Callers must prevent concurrent changes to the ambient environment from
lookup through the last use. For wide descriptors this includes changes to
the current locale and its character classification rules.

A native descriptor source declared with `(from owner)` and
`(c-ext-nullable owner)` promises a single fixed default for that owner
type when the caller supplies null. For example, on Darwin a descriptor
from `(call wctype_l "alpha" null)` pairs with `(call iswctype_l a letters null)`
after the presence check and unwrap. An explicit owner pairs only with
itself. Neither origin can substitute for an ambient lookup. Leave the
owner nonnullable when null selects changing state.

In an executable entry with `(args &[]&[]u8)`, use
`(let table (native:static args))` to retain a private, permutable table.
Only the original entry parameter qualifies. Each declaration constructs
one process-lifetime copy and traps on repeat execution. Native code sees
the complete argument bytes including the executable name and empty
arguments, one NUL per row and a final null pointer. Reordering the
pointers leaves the Wove views intact.

For a fixed native scanner returning i32, declare the table as an opaque
scoped pointer and mark its formal as in this glibc example.

```wove
(let-mut optind i32)
(let optarg (@pragma (c-ext-current-cstr getopt)) CharCursor)

(fn getopt (params (argc i32)
    (argv (@pragma (c-ext-permuted-sequence argc spec
      (reset optind 0) (end -1) (errors 63 58))) ArgumentTable)
    (spec &[]u8)) (returns i32)
  (@pragma (c-ext-static-cstr spec)))
```

The bridge promises that the native scanner only permutes pointers to
the original rows and returns current text within those rows or null.
The caller supplies `(int:convert i32 args.len)` as the count. The captured
value must equal the retained row count before each call. Reset writes
must be explicit and ordered. Use `(set optind 0i32)` on glibc. Darwin
requires `(set optind 1i32)` followed by `(set optreset 1i32)` and a
profile exposing both globals.

For `(let flag (call getopt argc table "ab:"))`, first branch on
`(:eq? flag -1i32)` to stop. The nonterminal edge permits another step
with the same scanner, table and literal spelling. Only a specific
successful equality such as `(:eq? flag 98i32)` permits
`(native:copy-cstr optarg)`. Choose an option that takes an argument.
Wove does not interpret the specification or infer fresh text for options
without arguments. The nullable copy requires one unambiguous top-level
table, checks membership and bounds the scan to that original argument,
including a suffix or an empty string. No pointer escapes. A subsequent
step, global assignment, intervening call or possible native cleanup
revokes the earlier result. Callers must exclude concurrent and reentrant
access across the entire scan, including foreign code.

Use `(c-ext-ambient-resume)` on a fixed native function with one nullable
`c-ext-static-mut-cstr` operand and an immediate `c-ext-cstr-result`. A
literal starts a sequence. Each literal site owns one private writable
copy initialized once. Revisiting the same site sees the previous edits,
even after exhaustion. The original literal stays unchanged.

For example, after `(if (call strtok "a,b" ",").is-null (then (return 1i32)))`,
`(native:copy-cstr (call strtok null ";"))` copies the next token.
A direct null test or a test of the latest immutable copy establishes
permission on its present branch. Each continuation consumes that proof.
Only the same resolved declaration can continue. Another start replaces
the sequence. Other calls, possible native cleanup and inconsistent
branch or loop paths revoke the proof. Only direct testing and copying
are supported. The caller must exclude concurrent and reentrant access
to the native state and retained input across the entire sequence.

For ambient storage, `(@pragma (c-ext-immediate-result))` restricts the
original nullable pointer to a direct `.is-null` test, an explicitly granted
text copy or one argument
of a fixed native function marked `(@pragma (c-ext-immediate-reader))`.
The reader promises to accept null and to read a present pointer without
writing, invalidating, retaining or returning it. The reader takes one
matching nominal pointer and returns an integer or void. Other arguments
may be integer literals, locals, parameters or direct exclusive borrows
of opaque local records marked `c-ext-positive-output` on the formal.
For example, `(call dladdr (call dlsym &library "malloc") (&mut info))`
keeps the handle live through the query. No intervening expression can
call back into native code.

For example, with `one` already bound to the native size value,
`(call mblen (call ptsname master) one)` passes the original pointer
once, including a possible null. A null test on a separate call cannot
prove presence. Neither the pointer nor its inputs may be captured by
the reader. Callers must serialize conflicting external activity.
An opaque item result may contain binary data. It grants no string,
extent, position or write permission.

A native result source must use an original byte/array view or
present `c-ext-cstr-view` (with or without an independent byte bound), or be another scoped alias passed by value. An
original mutable byte/array view retains its exclusive source restrictions
through the opaque result; it does not make that result a mutable view or
transfer an exclusive access grant. Copies, helpers, replacement histories
and null tests preserve the caller's actual captured restrictions and all
applicable parent lifetimes. Ending the argument's temporary occupancy does
not release a restriction still retained by a result or copy. Existing native
alias-output declarations keep their separate readonly source admission;
passing an already scoped value preserves its actual captured restrictions.
Detached
`c-ext-cstr` copies and unadapted raw inputs cannot lend a retained result.
Even a result whose native bits are null retains the declared conservative
loan. The lender cannot be mutated, moved, replaced or retired while that
loan is live; its binding's enclosing scope determines the loan duration.

A separate initialized scalar may lend its original whole storage through an
already admitted shared reference while a native call returns an alias from
another argument. Builtin and native scalar identities keep the same readonly
call-scoped lease. Earlier argument loans remain live while later arguments
evaluate; after the call, the scalar can be reused or leave scope while the
result continues retaining its declared destination. This adds no scalar
result source, projected address, pointer access or extent authority.

A checked shared native-handle argument can accompany a separate scoped
buffer result without retaining that handle after the call. Its original
resource lease remains live while later operands evaluate. A later close or
consume conflicts with that lease; a later use of an already consumed handle
remains invalid. When only the output buffer is an authored result lender,
the caller may close the unrelated handle while keeping and copying the buffer
pointer. A named handle borrow still restricts its actual resource independently
of the buffer result. These rules do not depend on declaring an additional
function that returns a borrowed handle.

Native owners received from checked owning calls can initialize ordinary
record fields even when a later call returns a scoped buffer pointer. Moving
that owner into another field transfers the original resource and invalidates
the old slot. Native-owner fields keep their original root when borrowed;
a copied named resource borrow still blocks moving, closing or replacing its
owner until the borrow's scope ends. A buffer result whose only declared lender
is the output does not retain an unrelated resource. These rules also cover
nullable native results and preserve the existing cleanup behavior; they do not
make an owner copyable or grant access to native resource contents.

A scoped alias whose author declares native pointer/null authority may use
`(@pragma (c-ext-scoped pointer))`. This qualifier is an explicit bridge
contract, trusted equally for user and bundled declarations; Wove does not
infer it from C spelling or revalidate it against a header. Bare
`(c-ext-scoped)` remains an opaque scoped value and may represent a native
integer or aggregate as well as a pointer.

A pointer-qualified result may also retain an original exclusive reference to
a complete native record: `(params (output (mut NativeRecord)))` with
`(returns NativePointer (from output))`. This uses the checked record address
and its actual exclusive lease; copies and helpers keep the source restricted
until the last retaining scope ends, even when the native result is null.
Readonly, by-value, nullable and adapted record arguments cannot supply this
result source. The separate alias-output slot contract remains readonly.
An independent initialized native-record value carries no borrowed contents;
reading or copying its source still checks live loans in evaluation order.
The returned opaque pointer gains no field, indexing or position authority.

The pointer-qualified value supports `cursor.is-null`, `(cursor.is-null)`,
`(:is-null cursor)` and `(owner:is-null cursor)`. A computed operand is evaluated
once through the ordinary initialized-value path. The result is a bool and
preserves exact nominal identity, captured lenders and old/new possible lender
history. Testing null does not release loans on either branch or grant ownership,
conversion, dereference, bounds or a readable uninitialized slot. Repeated,
unknown or conflicting pointer qualifiers are Wove pragma errors.

`(Cursor:null)` explicitly constructs a null value of an authored
`c-ext-scoped pointer` alias. The qualifier resolves to that exact nominal
type; unqualified scoped values, raw aliases, owners and aggregates do not
gain null construction or default allocation. The producer emits a null pointer
conversion to the declared C type and creates no backing, lender or destructor.
Ordinary copies preserve its certified null fact. Native `null`/`NULL` call
argument rules remain separate.

An authored scoped pointer alias may explicitly opt into original byte cursor
construction with a separate type-level marker:

```wove
(type Cursor
  (@pragma (c-ext-scoped pointer) (c-ext-byte-cursor))
  (c-type "const char *"))

(let cursor (Cursor:at &input index))
```

The source must be an admitted exact original `u8` or native `char` window,
borrowed with `&input` or explicitly with `(&mut input)`. The index must have
exactly type `u32`; both operands are evaluated once,
in written order. The runtime checks the inclusive boundary `0..=input.len`
before calculating an address. The result has the exact authored nominal type,
points into the original backing without copying, and retains that source's
lenders and exact-window relation. The length boundary is one-past and grants
no dereference authority. A present-empty source produces its nonnull boundary;
a null-backed empty source produces null at zero without null arithmetic.
An out-of-bounds index traps at the authored constructor before its consumer runs.

An explicit mutable source acquires its own derived loan before the source
operand ends. Cursor copies retain the same acquisition; they do not acquire a
second permission or revive an ended loan. Overlapping source reads, writes,
replacement and moves remain subject to ordinary exclusive-loan checks. The
cursor's lexical scope bounds its acquisition, and a loop may acquire a fresh
cursor only after the previous acquisition and retained occurrences have ended.
An unretained cursor retires after its final completed consumer releases it,
including a native consumer in a loop condition. A surviving cursor copy keeps
the original loan active; uncertain retention conservatively keeps that
restriction without granting access. The lexical scope remains an upper bound.
This supplies neither a Wove pointee view nor a native extent relation. Native
scatter access through descriptor arrays is not yet provided by this cursor
contract.

The opt-in is trusted bridge metadata, independent of the C spelling. Generic
`c-ext-scoped pointer` alone grants no construction, and raw aliases, opaque
scoped values and unrelated nominal aliases do not acquire this capability.
The marker accepts no operands and cannot be repeated. Pointer bits supply no
ownership, arbitrary native cast or additional native field authority.
Whole source/cursor copies retain established facts; distinct or ambiguous
windows, range-derived sources and unproved ordinary helper window transfers
remain unavailable under the existing position rules. A checked Wove helper
that returns its original pointer parameter, or an unchanged immutable copy,
on every return preserves the caller's established cursor and window facts.
Mutable cursor links still require their original grant to be live and
authorized; forwarding does not acquire another grant. Helper declaration
order does not change this relationship. Mutable local results, changed or
unresolved return paths, and native declarations retain the opaque path.
An ordinary `(from ...)` dependency alone preserves lifetime restrictions
without proving pointer identity or acquiring writable authority.

An authored scoped pointer alias can instead opt into read-only original typed
array construction. The element is an exact primitive or ordinary native array
element type resolved in that bridge's namespace:

```wove
(type ConstWideCursor
  (@pragma (c-ext-scoped pointer) (c-ext-array-cursor WChar))
  (c-type "const wchar_t *"))

(let cursor (ConstWideCursor:at &input index))
```

This separate marker requires one named element operand and cannot coexist with
`c-ext-byte-cursor`. The source must be a shared exact whole original descriptor
with that canonical element and initialized backing; an explicit mutable source
is unavailable. The exact u32 index has the inclusive boundary `0..=input.len`.
The runtime checks element stride, alignment, complete extent and overflow before
calculating the original address. One-past supplies no dereference authority;
present-empty and null-backed empty remain distinct without null arithmetic.
Both operands are evaluated once in written order. The authored native pointer
must accept the canonical const element pointer; Clang owns native compatibility.

The constructor checks the exact source window and retains the source's
lenders and conservative history.
It grants no writable acquisition, byte-construction witness, Wove pointee view
or new native-position/prepared-object authority. Existing range, ambiguous and
unsupported fixed-storage window boundaries remain in force. Copies and ordinary
helpers keep their declared lifetime restrictions. Construction does not certify
NUL termination: an original opaque native-pointer API's termination and readable
extent requirements remain the caller's native obligations. No implicit cast to
another nominal cursor or change to a canonical mutable cursor is supplied.

A checked Wove helper can also return a genuine mutable byte-cursor construction
from its declared original mutable source formal, directly or through an
unchanged immutable local. Every return must agree on that construction/source
relationship. The caller acquires a fresh result loan from its still-current,
once-evaluated argument before that operand retires; concrete helper grant IDs
never cross the call. The original constructor evaluates and bounds its index
inside the helper. Forwarding an existing pointer retains its existing loan
instead. Native or changed results, divergent sources, mutable locals and
unresolved recursive results supply no construction certificate. These rules
supply neither an inferred native pointee extent nor ownership of native memory.

Use `(seconds (@pragma (c-ext-readonly)) Time)` for a native scalar
member that aliases other storage. A read evaluates the native member on the
current record. It adds no storage or required initializer. Constructors,
stores and shared or mutable borrows cannot target that member, including
through `struct:get`. Update the underlying field through its ordinary name.

A nonowning native record can explicitly retain a scoped pointer field:

```wove
(struct Span (c-type "struct native_span")
  (fields
    (data (@pragma (c-ext-scoped-field)) Cursor)
    (length Size)))
```

The field marker accepts no operands, cannot repeat, and requires an exact
`c-ext-scoped pointer` alias. Raw pointers, opaque scoped values and owners
cannot acquire this role. The native record keeps its original C layout and
array stride. Construction, copies, assignments and initialized array elements
retain the actual field's lenders, storage history and available cursor/window
facts. A native value member containing such a record retains those obligations
transitively. Missing provenance remains unknown. Default positive-count
allocation does not construct initialized scoped pointer fields; an empty heap
array can receive explicitly initialized records through ordinary insertion.

A readonly Wove helper reference to a retaining record requires a complete
initialized caller payload. It retains all incoming lenders while executing;
its declared type alone supplies no pointer position relation. A pointer copied
out of a record keeps its original referent obligations independently of the
record's containing slot. Native field mutation still excludes live loans of
the whole native object. The marker grants no ownership, writable pointee access,
per-field disjointness, pointee bounds or native pointer/length validity promise.
Clang continues to own native representation and member semantics.

A synchronous native function can return a record by value with
`(returns Datum (from handle))` when `handle` is an active, exclusively
borrowed pointer owner. Each direct `c-ext-scoped-field` pointer retains
that owner's loan, including a null pointer. Other fields must be independent
native or builtin scalars. A named result prevents reuse or release of the
owner for the enclosing scope. An immediate by-value consumer holds the loan
through the call. The native pointer carries no inferred length or permission
to dereference the address.

A synchronous native bridge may additionally declare
`(@pragma (c-ext-interior-result input))` on a pointer-qualified scoped result,
or `(@pragma (c-ext-interior-output output input))` for a native cursor output.
The ordinary `(from input)` and output `(writes always|maybe)` declarations
remain required and independent. The input must be an original readonly byte
or native `char` window passed directly through a bounded byte or string-view
transport. Both relations also accept an original shared integer
view checked by `(c-ext-array input (through-zero))`. The caller must pass
the exact same window to `native:position`. For example, a match at the
second `WChar` of the searched text has position 1 regardless of its byte
width. Mutable views and adapters that copy input remain excluded.

A direct interior result can also refer to a shared `(c-ext-array input count)`.
The call checks every non-null result against the original counted prefix,
even if the native function updates the count. It must point to an aligned
element strictly inside that prefix. An empty prefix permits only NULL.
For integer elements, `native:position` reports the index relative to the
same original view. The result grants no dereference or ownership.

On a shared `(c-ext-array-cursor T)` formal, `(c-ext-array input (through-zero))`
allows an explicit shared view of the same integer element type. Passing
`&input` checks termination in place and lends the original array. Passing
a cursor keeps the native caller's termination obligation and provides no
position proof, even if the cursor was constructed from that array. Only
the checked view can supply a window for `c-ext-interior-output`.

A bridge can restrict its promise to selected values of a separate ordinary
`i32` argument on a `(writes maybe)` output. For example,
`(c-ext-interior-output end text (when base (range 2 37) 0))` guarantees
that a present slot is written on normal return for 2 through 36 and for 0.
The range is nonempty and excludes its upper endpoint. The optional last
operand adds one value. Use bare nonnegative decimal bounds in the declaration.

Wove follows immutable local bindings back to the original integer literal.
When the literal matches the declared domain, a single known destination
carries the original input window and preserves both lender histories.
A missing slot receives no write. Other values and computed selectors keep
the ordinary maybe-write rules and supply no new
window. The compiler emits the original arguments once without a runtime
selector test.

This is a trusted native promise: every non-null returned or written cursor is
an element boundary in that actual input window, or one-past, with the same
array backing. Wove does not inspect the native implementation or verify that
promise by comparing pointer addresses. Violating it is outside the bridge
contract.

`(native:position cursor &input)` returns `(optional u32)`. NULL yields None;
for contracts permitting boundary pointers, a valid non-null empty boundary
yields Some(0), and one-past yields Some(length).
Before typed pointer subtraction, the runtime checks that the original window
length fits the target's `PTRDIFF_MAX`; an oversized window yields None without
subtraction or changing the native call's arguments. The helper neither scans
storage nor dereferences the cursor.

The operation requires the exact original shared window. This slice establishes
window facts for immutable incoming shared descriptors, original whole heap-array
owners protected by their existing leases, and immutable module descriptors.
Whole local view and cursor copies retain an established relation; joins retain
it only when every possible nonnull value has the same exact relation. A
certified constructed null alternative has no nonnull value and does not erase
the other alternative's relation. Null joined with null remains certified null;
unknown or different nonnull relations remain unknown. A pure certified null
can yield None for any admitted readonly integer source, after both
operands undergo their ordinary evaluation, availability and borrowing checks.
A maybe-write preserves both old and new
possibilities, so unknown or different prior relations remain unavailable even
when a pointer happened to be NULL. Lifetime loans remain independent and keep
all original lenders restricted. Readonly non-repeatable range captures also retain their original window for
position checks. Recurrent captures with literal endpoints over independently
stable incoming or module parents retain the same proof at their original site;
distinct sites and dynamic recurring bounds remain unproved.
Mutable windows, unwitnessed inline/field loans, erased element recovery and
unproved ordinary helper transfers are outside this slice. An optional position
is an independent scalar; an ordinary later slice borrow still checks the source's availability and bounds.

A mutable local may hold a scoped alias after initialization from a checked
producer or exact scoped copy. Same-type assignment replaces its current value;
existing copies keep their captured lenders, and overwritten values retain the
ordinary enclosing-block loan history.

An owning array returned by an ordinary direct Wove function can supply the
same retained native lender as a local allocation when its complete element
representation retains no borrowed contents. This includes a real copied
input and a transferred owner. The received owner keeps its own storage
association: an independent copy does not keep its original input borrowed.
A retained alias still prevents mutation, replacement or consumption of the
owner it actually borrows. Nested owning or retaining element contents require
their separate complete return witness.

The bundled `stdlib.h` provider exposes `qsort<T>` with all four native operands
and `bsearch<K,T>` with all five. Supply the original array view, explicit native
`Size` count and width, and a direct readonly comparator. The key K may differ
from T. The comparator must implement the native ordering contract; bsearch's
array must already be sorted under that comparison. Zero count accesses no data
and invokes no comparator, while native pointer-validity obligations remain.
`SearchResult` retains the original base loan. It supports null checks and,
for integer elements, `native:position` against that same shared window.
It grants no element access or ownership. End its enclosing block before
mutating or consuming the borrowed base; the key's call loan ends on return.

For `<string.h>`, select exactly one `strerror_r` signature. Both take
an `i32` error, a mutable `Char` slice and a native `Size` count. The Wove
flag selects a bridge declaration only. Supply matching Clang flags for
the target header. With neither or both Wove flags the name is unavailable.

- On macOS or Linux, `--define strerror_r_posix` selects the POSIX `i32`
  status. Use the buffer as a string only after success. On glibc pass
  `--cflag=-U_GNU_SOURCE --cflag=-D_POSIX_C_SOURCE=200809L`.
- On Linux with glibc, `--define strerror_r_gnu --cflag=-D_GNU_SOURCE`
  selects the GNU `CharCursor`. The count must be positive. The result
  keeps the destination borrowed and may instead point at immutable static
  text. It grants no writable access, offset or length. To own the message,
  use `(native:copy-cstr (call strerror_r error (&mut buffer) count))`.
  Even a one-byte buffer can yield a full static message or an empty
  terminated string after truncation.

The bundled `string.h`, `stdlib.h` and `inttypes.h` providers share the opaque
`CharCursor` declared by `stddef.h`. The four terminated string searches return
the native pointer, including null, borrowed from their searched text. The nine
standard narrow `strto*` functions accept every native argument and retain their
native numeric result and errno. Pass `null` to omit the end destination, or
pass an initialized mutable `CharCursor` slot, including `(CharCursor:null)`.
`strtof`, `strtod` and `strtold` always write a present destination on normal
return, including no-conversion and range cases. Their trusted interior-output
relation permits `native:position` against the original input, followed by
ordinary readonly indexing and parsing. The six integer conversions retain
their `(writes maybe)` contract and both possible lenders, even after an errno
or return-value test. Copies retain their captured lenders after the slot is
overwritten.

These APIs use the original NUL-terminated input view. A caller can make an
ordinary owning copy, append NUL and lend that real owner. The copy does not
borrow its original source. Argument views supplied to `main` exclude the host
NUL, so they require explicit preparation before these calls. Invalid-base
integer conversions leave the end pointer unspecified. Do not read that
slot after such a call. Supply 0 or 2 through 36 as a literal or through
immutable local aliases to use `native:position` against the original text.
A present slot keeps this guarantee even on no conversion or a range error.
This also applies to the four narrow conversions with explicit locales.

A fixed native function can publish a scoped alias into an initialized local:

```wove
(fn advance (@pragma (c-ext-cstr-view input) (c-ext-nullable out))
    (params (input &[]u8)
            (out (mut Cursor) (from input) (writes always)))
    (returns i32))
```

A present `(&mut cursor)` lends the exact native value slot exclusively for the
call, preserving the native `Cursor*` ABI. On normal completion, its new value
captures the actual evaluated source's lenders. The authored `writes always`
promise must hold on every normal return when the destination is present; an
API with error paths that leave the output untouched does not satisfy it.
A native `(writes maybe)` contract instead permits either the old initialized
value or an alias of the declared input. After the call, the slot and copies
made from it retain both possible lenders. This coarse guarantee applies
regardless of the native return value, literal input flags or `errno`; no
status test narrows those alternatives. An always-write call retains its
stronger replacement guarantee. Existing enclosing-block loan history still
applies after later replacements. Both policies require an already initialized
slot and preserve the exact native pointer ABI.

`c-ext-nullable out` permits the explicit native `null` argument without an
ordinary optional wrapper. Absence still evaluates the other inputs once but
publishes no value or retained loan. The source must use the original native
preparation described above; detached string copies cannot escape through an
output. Aliased destinations and overlapping argument access remain rejected.

An initialized named local of an exact `c-ext-scoped pointer` type can also
lend its incoming value to a fixed synchronous native call:

```wove
(fn advance (@pragma (c-ext-nullable cursor))
    (params (cursor (mut Cursor) (from cursor) (writes maybe)))
    (returns i32))
```

This explicit self-source reads the slot's current initialized pointer before
other arguments evaluate. The native function may advance or null that same
supplied slot while retaining the original input lifetime. A previous value's
history does not supply the current pointer's source, and independent copies
keep their own pointers and lenders. The declared write policy still applies;
a native result, error or null observation does not release conservative loan
history or establish a precise pointer position. A null slot argument is distinct
from a null pointer stored in a present slot. This role grants no pointee access,
raw-to-scoped conversion, default initialization or ordinary self-output contract.

On a native self-source parameter, `(@pragma (c-ext-write-through))` also
authorizes writes through the incoming pointer. A non-null pointer must come
from a live mutable byte cursor. Copied pointers to the same storage cannot
supply simultaneous input and output. The bridge promises to keep the updated
pointer within that backing or clear it. A retry retains the backing loan
without a precise position. The caller must supply valid remaining lengths
and combinations of nullable arguments. For example, `iconv` can advance
both cursors and reduce both counts before reporting `E2BIG`.

Declare `(c-ext-cstr-cursor)` on a scoped native pointer to require a
terminated suffix. `(Cursor:at (&mut bytes) index)` checks that the index
is inside the initialized byte or native character view and that a NUL
occurs at or after it within the view. The bridge promises to maintain
this property for every present pointer it produces or updates.
`(native:copy-cstr value)` on a local of this type copies through the first
NUL, excluding it. Null gives absence and an initial NUL gives present
empty bytes. A write through a terminated cursor requires exclusive access
to its original backing, even if another cursor points at a different offset.

A native output such as
`(value (@pragma (c-ext-borrow-incoming)) (mut Cursor) (from slot) (writes maybe))`
borrows the incoming backing of an earlier terminated cursor slot marked
`(c-ext-write-through)`. Both slots must be supplied. The incoming source
pointer is checked for null before the call. The derived pointer permits
reads and grants no independent mutation rights. A possible nonwrite keeps
the output's previous loans as well. Clear the output and any saved aliases
or end their scopes before advancing the source again. For Linux `getsubopt`,
supply distinct option names without embedded NUL, commas or equals signs.

A scoped pointer field with `(@pragma (c-ext-scoped-field) (c-ext-static-mut-cstr))`
requires a direct, NUL-free literal in the native call's by-value record
constructor. Each literal site supplies writable static terminated storage.
Add `(c-ext-nullable)` to allow a typed null. Spell every such field explicitly.
The caller must synchronize access to retained data and preserve any native
invariants, including stable hash keys.

A fixed native i32 function may declare
`(result (@pragma (c-ext-output-nonzero)) (mut Pointer) (from table) (writes maybe))`
with an exclusively borrowed storage owner. Pass a whole local pointer slot
and a whole local table. Test the original call against zero. Only the nonzero
edge makes the output readable, and the slot retains the table loan through
its enclosing scope. A failed or untested call leaves the slot unreadable
even if it previously contained a valid pointer. The pointer alone grants no
pointee access.

An output formal may add `(c-ext-output-cstr key)` alongside
`(c-ext-output-nonzero)`. On success the bridge promises a present record
whose named field is a stable, readable, terminated string pointer throughout
the storage loan. Use `(native:copy-cstr result key)` on the original output
local after testing the call. The same publication and lender must hold on
every incoming path. A cleared slot, alias or different member supplies no
such proof. Only the owned copy may outlive the loan. The caller must
synchronize access and preserve key stability.

For opaque native records, `(out (@pragma (c-ext-positive-output)) (mut Info))`
promises initialization when a fixed native call returns a positive `i32`.
An explicitly nullable output may be omitted with `null`, which establishes
no proof. Compare the call or its immutable local result against zero.
On the positive edge,
`(info (@pragma (c-ext-positive-reader)) &Info)` permits repeated shared reads
of the same mutable local. Assignment or exclusive borrowing invalidates that
proof before the next write. All paths reaching a read must prove success.
The status may pass through immutable locals. A mutable status, a computed
value or a write to another binding cannot establish it.

A native struct marked `(c-ext-query-record)` exposes built-in or native
integers. A complete query can also expose one level of plain native
records containing only integer fields. Read an integer such as
`status/sem_perm/mode` directly. The intermediate `status/sem_perm` cannot
be copied, borrowed or updated. A bounded query still requires direct
integer fields. Allocate it with `(let-mut prior (struct:alloc Action))`. The formal
`(prior (@pragma (c-ext-zero-output)) (mut Action))` promises that a zero
`i32` return initializes every declared field. A `c-ext-positive-output`
formal makes the same promise for a positive return. On the proven
success edge, fields and `c-ext-positive-reader` calls can read the same
local repeatedly. Compare the original call or an immutable alias of its
status with zero. Each new write invalidates prior
success even on failure. Copies, field writes and escaping references are
excluded. A nullable output passed as `null` establishes no proof.
A separate `(c-ext-null request)` on a record reference requires an
explicit null input, as in `(call sigaction SIGUSR1 null (&mut prior))`.

A fixed `c-ext-init` function can establish a property of its native
storage type. Mark the initializing formal with `(c-ext-qualified-init)`
and a shared reader with `(c-ext-qualified-read)`. A reader needs the
original local on a path where the caller proved a zero return. A nullable
reader also accepts explicit null. All qualified initializers for a type
must promise the same property. Shared access preserves it. A mutable
formal marked `(c-ext-preserves-qualification)` promises to preserve it on
every return, including failure, and cannot establish it. Other exclusive
access invalidates it. The property must hold on every incoming path.

An exclusive storage formal can declare
`(c-ext-qualifies-when selector CONSTANT)`. This promises that the fixed
setter preserves the storage origin on every return and establishes the
initializer's property on zero with the specified native constant. The
selector formal, constant and status must be `i32`. The call invalidates the
old setting. Test the direct return against zero and supply the constant
directly, including through a renamed import. A saved or computed selector
cannot establish the property. Neither a setter nor a preserving mutation
can recover the origin after an unrelated exclusive access.

For example, `pthread_attr_init` establishes a joinable configuration for
`pthread_create`. Guard size changes preserve it. After setting the detach
state, check that `pthread_attr_setdetachstate` with
`PTHREAD_CREATE_JOINABLE` succeeded before creating a thread. This also
works after an explicit detached setting. A snapshot of a running thread
has a separate query permission and cannot qualify for creation.

A fixed native bridge can retain an aligned allocation across serial
acquisitions. All three lifecycle operations return `i32` and succeed on
zero. These parameter contracts use the native operands in order.

* Mark the first formal of an output initializer with
  `(c-ext-request aligned-allocation)` and declare
  `(c-ext-init slot (statuses 0))`. The two remaining operands are the
  native integer alignment and size. Test the result directly and keep the
  original immutable byte count. Ordinary allocations with computed counts
  still work but cannot establish a reusable extent.
* Mark the first formal of a setter with
  `(c-ext-request retain-allocation granule)` and
  `(c-ext-preserves-qualification)`. Supply the qualified mutable storage,
  the exclusive handle loan and the same immutable byte count.
  `granule` names a fixed native zero-argument `i32` function. Bind its
  positive result in an immutable local before the setter. The runtime
  checks the actual address and positive size against that alignment
  before entering C. No implicit query is made. On failure neither
  owner is pinned. On success only a qualified acquisition and explicit
  destruction can use the retaining storage.
* Mark the consuming destructor formal with
  `(c-ext-request end-retention)`. Directly test the status. A failed
  destroy leaves the allocation reserved. A successful destroy ends the
  reservation. Implicit cleanup cannot prove a successful release.

For `pthread_attr_setstack`, bind `(call getpagesize)`, allocate with
`posix_memalign` using the `Size` type from `<stddef.h>`, and pass
`(call pthread_attr_setstack (&mut attrs) (&mut backing) size)`.
Choose sufficient usable stack and arrange any necessary guard pages.
The native implementation determines its own minimum and limits.
A failed creation or successful join returns the configuration to the
caller for serial reuse. A failed join leaves the thread live. Destroy
the attributes successfully before freeing the allocation. Detach,
concurrent reuse and changing the configuration in place are unsupported.
A process exit can bound a failed cleanup path.

A formal marked `(c-ext-query-origin)` on a fixed `c-ext-init` function
certifies its exact original storage local on a directly proven zero return.
Only a qualifying initializer for that storage type grants this permission.
Shared reads preserve it. Exclusive access, replacement and reinitialization
invalidate it. Joins require evidence on every incoming path.

For a fixed function returning `i32`, a shared borrow of that storage can
lend a paired result. Write `(address (@pragma (c-ext-query-pair))
(mut Address) (from item) (writes maybe))` followed by a required mutable
native integer count. Pass distinct whole locals. A zero return promises
both outputs were written. A direct zero test grants the count and an opaque
pointer loan from the storage. A failed or unchecked query makes both
destinations unreadable, including values from a prior successful call.
This contract grants no access to the pointed-to memory.

For a fixed immediate pointer producer, a final output parameter may declare
`(state (@pragma (c-ext-resume)) (mut State) (from input) (writes always))`.
The earlier input is a nullable mutable string view or original array. Start
with a named mutable `(State:null)` slot and exclusive whole backing storage
that outlives the slot. The native operation may keep its position only in
that opaque slot. Neither its bits nor a copy of the slot may be used.

Test the direct result with `.is-null` or `.is-null.not?`. Only the non-null
edge permits another call with an explicit null input, the same function and
the same slot. Other arguments such as delimiters may change. The null edge
retires the slot and releases the exclusive loan even if the native position
still points into the input. Without a result proof the loan remains and
resume is unavailable. Leaving the slot's scope abandons the sequence.
For a declared C string result, the same test on an immutable
`(let token (native:copy-cstr (call ...)))` selects the same edges.
Only the latest result for the unchanged slot qualifies. Empty text is
present and copy failure traps. A field copy or mutable binding supplies
no proof. `wcstok` checks the original writable input for a whole zero
element before starting. The `strsep` cursor
checks termination at construction.

Defaults, uninitialized slots, independent native factories, aggregates, arrays,
ordinary reference wrappers, field/indexed/computed output destinations,
conditional initialization, ordinary descriptor may-write contracts, macros and variadic scoped
output/result contracts remain excluded. Native Owner borrowing continues to
use its existing separate contracts.

A pointer owner may declare one forward traversal relationship alongside
`c-ext-owned`. Use `(c-ext-linked-record Entry next)` for a chain ending in a
null link or `(c-ext-terminated-record Entry index)` for contiguous records
ending in a zero key. The bridge promises the native extent and termination.
The owner brings in the record and its private field types. After checking that
the owner is present, `(for (let item) &head (body ...))` lends each entry as
`&Entry` at its original address. The loop retains the head loan until exit.
The sentinel is never an item. A shared walk has no index or consuming form.
A `continue` advances once and a `break` stops before the next access.

For an allocated table of individually allocated records, declare
`(c-ext-owned allocated-records Entry)` on the native double-pointer
alias. Pass a fresh `native:alloc` slot to a mutable parameter marked
`(c-ext-allocate-records)`. The callee writes through the original triple
pointer and returns an `i32` count. A negative result leaves the slot empty
and retryable. Its output bits are never read. Zero is a successful result
even if the table pointer is null. A successful slot cannot be filled again.
A shared walk visits exactly the returned rows. Replacement and scope exit
free each row before the outer allocation. All allocations must support
`free`. The table may declare `(c-ext-cstr-field name extent)` for inline
text. An explicit `(native:copy-cstr item name)` uses the native field offset
and searches for a terminator only within the record's readable byte extent.

For records whose reported extent includes padding outside an allocation,
use `(c-ext-cstr-field name extent length)`. The bridge promises that both
integer fields are readable and that the text field provides exactly
`length` bytes followed by a readable terminator. The copy requires
`offset < extent` and `length < extent - offset`. An early or missing NUL
fails the copy without searching any padding. Darwin scan rows use
`d_name d_reclen d_namlen`. The glibc forms use `d_name d_reclen`.

A synchronous callback signature may take a scoped native alias by value
when the actual argument is a direct `fn-ref` to a fixed native function
with identical input and result types. This passes the original address.
The callback cannot be saved as a Wove function value. For example,
`alphasort` takes two opaque slots of type `const struct dirent **`.
A Wove comparator can borrow the records through a declared slot relationship.

```wove
(fn-type
    (@pragma (c-ext-callback-slot DirectorySlot DirectoryEntry))
    (params DirectorySlot DirectorySlot)
    (returns i32))
```

On an inline `c-ext-callback-sync` signature, the first name identifies a
scoped native alias used in the inputs. The second names a plain native
record. The bridge promises that each such slot points to a stable, readable
record pointer and that the record's declared fields remain readable for
the invocation. Both pointers are checked for null, outermost first, before
the Wove body receives a shared reference. It cannot change the slot or
record or let a view escape. An original native comparator still receives
the exact slot arguments.

For `scandir`, a Wove comparator takes two `&DirectoryEntry` inputs and
returns `i32`. The selection callback takes one `&DirectoryEntry`. Either
callback may be explicitly null. A synchronous `fn-type` can attach the same
`c-ext-cstr-field` contract as a table when all its inputs borrow the same
native record through shared references or projected slots. Every incoming
call must agree on all member names for `(native:copy-cstr entry d_name)`
to be valid. Only the owned copy may outlive the invocation.

Two optional owner declarations describe readable fields of a live walk item.

* `(c-ext-terminated-field Entry name)` promises a nullable pointer to a
  NUL-terminated string valid for the duration of the loan.
  `(native:copy-cstr item name)` copies it before advancing. Null stays absent,
  an empty string produces a present empty array, and allocation failure
  follows the checked copy operation's failure path.
* `(native:sizeof &record)` measures a named local native record or native integer
  alias through a shared borrow. It returns a `u64` byte count including native padding.
  The record must have independent storage. Its fields are never read.
  Use an explicit checked integer conversion for a narrower native count.
  The size excludes any separately allocated storage and variable tail.
* `(c-ext-bounded-field data length)` pairs a scoped pointer field with
  the native integer field giving its valid byte count. A synchronous
  reader declares `(c-ext-bounded-input address count)` on its two original
  formals. Pass the direct fields together, as in
  `(call bind descriptor item/ai_addr item/ai_addrlen)`. Both projections
  must identify the same live binding with their exact declared types.
  `(c-ext-nullable-bounded-input address count)` additionally permits
  explicit null with a zero native count. A nonzero count traps before C.
* Add `records` to either input directive to also admit a complete, shared
  local record. For example, `(c-ext-bounded-input address count records)`
  accepts `(call bind fd &addr (int:convert SockLen (native:sizeof &addr)))`
  when the record declares `(c-ext-bounded-as SocketAddress (sin_family AF_INET))`.
  The bridge promises the exact scoped pointer type may read this record
  synchronously without mutation, retention or returning an alias. Only
  the resolved target type qualifies, including through renamed imports.
  The size conversion must name the same local directly. A copied count,
  an equal-sized second object or an unchecked partial length does not qualify.
  After argument evaluation the captured tag must equal the named native
  constant. An optional `(length sin_len)` clause also checks that distinct
  integer member against the supplied byte count. The caller initializes
  both members. Invalid values stop at the checked field guard before C,
  without producing a native status or setting a substitute errno.
  A final `(nonempty-cstr sun_path)` clause requires an inline byte array
  with a nonzero first byte and a NUL inside its native capacity. For
  example, `(c-ext-bounded-as SocketAddress (sun_family AF_UNIX) (length sun_len) (nonempty-cstr sun_path))`
  checks all three fields on the same captured loan.
* A fixed unary native length producer may mark its sole shared record
  parameter with `(c-ext-record-length)`. The record must declare the
  nonempty inline text guard above. Wove validates that member before
  evaluating the operation, including standalone calls. The bridge
  promises a read-only, nonretaining measurement of the record prefix
  through this text. The result must be a native integer. Wove checks
  the original result is positive and fits the complete record before
  converting it. Pass the direct call immediately after the same
  shared local, as in
  `(call bind fd &addr (int:convert SockLen (call SUN_LEN &addr)))`.
  If present, set the length member beforehand. An earlier stored
  measurement cannot replace this direct argument.

These declarations grant no arbitrary dereference, retention, or transfer
of ownership. Copies of the fields and independent numeric expressions do
not establish the bounded input relationship.

For a fixed synchronous call, `(c-ext-record-bytes mask bytes)` ties
a shared or exclusive opaque native record loan to a native integer
passed by value. Before the call, the byte count must fit in `size_t`
and must not exceed the size of the original record. The check uses the
captured arguments once and makes no claim about initialized output.

For a fixed function or macro, `(c-ext-record-size mask bytes)` requires
the captured count to equal the size of the complete opaque native record.
Both arguments retain their declared positions and types. Use one extent
contract per call.

A native pointer declared with `(c-ext-owned (drop release) bit-storage)`
owns a positive logical bit count rounded up to whole `size_t` words.
Use `(count (@pragma (c-ext-bit-count)) i32)` on its unary allocator
and on the corresponding native byte-size expression. The count is
evaluated once. Negative counts and signed rounding overflow fail before
the native call. Only sizing accepts zero. A non-null allocation requires
one release, even before its first write.

Add `(c-ext-bit-sets mask DynamicSet)` alongside
`(c-ext-record-size mask bytes)` to allow a complete fixed record or
a loan of that allocated pointer. Each call uses one representation.
For allocations the explicit byte count must match every operand, and
all requested bit counts must match even when their rounded sizes agree.
`(cpu (@pragma (c-ext-bit-index)) i32)` checks the logical allocation
bound, excluding padding. For fixed records callers must still supply
valid indices and initialize records before reading them.

`(c-ext-bit-write)` promises that a void call initializes the entire
exclusive destination unconditionally. Linux `CPU_ZERO_S` and the
three binary writers provide this guarantee. Other allocated operands
must already be initialized, including the mask for `CPU_SET_S`.
Keep the output separate from shared inputs. The bridge author guarantees
the native word layout, nonretention and a matching consuming destructor.
Bit storage uses direct macro invocation for automatic release, so its
release name must be visible wherever the owner can be dropped. Mark the
explicit release declaration with `(c-ext-macro)` for function-like macros.

For a native `i32` operation with `(c-ext-record-bytes mask bytes)`,
`(c-ext-bit-sets mask DynamicSet)` permits the same allocated alternative
while retaining the original bounded prefix for fixed records. An allocated
input must be initialized. Its byte count must equal the rounded capacity.
An exclusive output also requires `(c-ext-bit-write-zero)`. This promises
a complete write on status zero. Only logical bit counts filling whole
native words can receive this write, since the operation can set every bit.

Test the call directly or bind its status to an immutable local and test
that exact value against zero. Only the success path permits reading the
allocation. Overwriting the mask or replacing its owner invalidates the
earlier proof. An unchecked or failed write still permits release or a new
full write. Moving a fully initialized owner preserves its contents.
The six Linux scheduler and pthread affinity operations use these contracts.


For a fixed synchronous writer, combine
`(c-ext-record-storage address (c-type "struct sockaddr *"))` with
`(c-ext-bounded-output address length)`. The first operand borrows a
native record exclusively. The second borrows a native integer
exclusively. Each call checks the incoming byte count against the size of
the original record before the cast. The native operation writes the actual
length directly, including a larger length on truncation. Reuse checks
that length again. No readable fields or initialized output are inferred.
`(c-ext-nullable-bounded-output address length)` additionally accepts
two explicit null operands together. Payload buffers have their own bounds.

For a required output pair, mark the native integer-field record with
`(c-ext-bounded-query)` and the storage formal with `(c-ext-zero-output)`.
The bridge promises that a zero `i32` return initializes the reported
prefix up to the original offer. Test the call or its immutable status before reading a
field of the same mutable local. Every incoming path must establish
success. A failed or unchecked retry loses that permission. The native
length stays unchanged by the checks. The saved readable count cannot
exceed the record size, incoming capacity or returned length. Each field
read checks the native offset plus its complete width against this count.
Changing the length variable later cannot change the saved count.
Copies and embedded records retain the native layout without inheriting
read permission. Field stores and field loans are unavailable.

For an optional bounded pair, mark the storage formal with
`(c-ext-nonnegative-output)` and the writer with
`(c-ext-nullable-bounded-output address length)`. The same prefix
guarantee applies on any nonnegative `i32` return, including zero.
Test the direct result or its original immutable binding. A successful
call with two null arguments grants no new read permission. The caller
keeps the native return value in either case.

A bounded query can also declare which complete results may be shared
with a `records` input. For example, on Darwin a bridge can declare

```wove
(c-ext-bounded-as SocketAddress
  (ss_family (AF_INET (c-type "struct sockaddr_in"))
             (AF_INET6 (c-type "struct sockaddr_in6")))
  (length ss_len))
```

The bridge promises that a successful, complete result matching one of
these layouts can be read through the named scoped pointer. Pass the same
local by shared reference and supply the native byte count explicitly.
A successful write must still be proven on every path. The count must be
positive, match the original report and fit both the offer and the object.
Each tag and optional length field must fit before it is read. The native
size for the matching tag and any embedded length must agree with the
report. The layout supplies only a size. No typed view or additional
pointer escapes the call. A truncated result may still allow a complete
field read but cannot be forwarded.

A pointer owner can lend its handle to another owner type in the same
bridge with `(c-ext-owned (drop pclose) (borrow-as File))`. The bridge
author guarantees compatible shared pointer use. Only an explicit shared
loan may use this role. The original owner and its destructor remain
unchanged. The target must be a distinct null-failing pointer owner with
no further borrowing role. For example, `(call fgetc &pipe)` can read a
pipe, and `(call pclose (move pipe))` consumes it. Neither `fclose` nor
`freopen` accepts a moved pipe.

A pointer owner can declare `(c-ext-owned (drop release) (failure -1))`
when acquisition returns the native pointer cast of −1 on failure. The slot
retains that exact value. Like null, it satisfies `.is-null`, incurs no drop,
and fails the presence check on a borrow or consuming call. An initializer
can retry with the original empty slot. Other pointer owners retain their
null-only behavior.

A native `(let FAILED (@pragma (c-ext-failure-value)) &Handle)` names a
pointer expression for an owned pointer or region. Use `(:eq? handle FAILED)`
or `(:ne? FAILED handle)` with a local of that exact owner type. Comparison
reads the original pointer, including a region's address zero, and provides
no proof of ownership or permission to access storage. The failure value
cannot be bound, passed as an argument or returned. Use `.is-null` to test
the owner’s lifecycle state.

For a fixed native call returning the same pointer owner type,
`(c-ext-replace-on-success base)` takes an explicit null or an exclusive
loan of a live, writable owning local. The native argument is the pointer
value. If the returned handle is present, the original slot becomes empty
without a destructor call, even when both pointer values are equal. A
failed replacement preserves the input and its cleanup obligation. A
borrowed parameter, indexed element or projected field cannot serve as the
base.

When zero changes the failure contract, declare
`(c-ext-replace-on-success base (nonzero count size))`. Name each required
integer once. A direct nonzero `u32` or `i32` literal, optionally passed
through one checked integer conversion, supplies proof. A local or computed
value does not.

Use `(c-ext-replace-on-success base (checked-nonzero count size))` to
accept dynamic factors. A direct zero literal, including one inside a
checked conversion, is rejected during checking. Each converted argument
is captured once and checked for zero before the native call. A zero
traps at that argument. The bridge passes each factor independently,
leaving product overflow to the native implementation. For example,
`(call realloc (&mut block) bytes)` leaves `block` unchanged on native
failure and transfers ownership on success, even at the same address.

A fixed consuming call with `(c-ext-release-null pointer)` accepts literal
null or an explicit move of a null-failure pointer owner. A missing owner
passes null. The move consumes the slot in either case. For example,
`(call free (move block))` transfers cleanup to the native call.

A fixed native release returning `i32` can declare
`(c-ext-release-errors handle GLOBAL_HANDLE)`. Callers can move a live
owner, supply null, or name the declared nonowning native symbol of that
same type. The latter two inputs go directly to the release function and
have no ownership effect. The native return and error state remain
available. Neither contract changes unmarked consuming calls.

Native owner parameters borrow the caller's resource for the call. Shared loans
permit reads; mutable loans require writable ownership and exclude overlapping
loans. The same rules apply to managed native storage: helpers borrow the active
object at its original address. Missing handles and inactive storage are checked
before entering the helper. A borrowed parameter cannot copy, consume, destroy,
initialize or replace ownership, or return an escaping reference. The caller
retains responsibility for the owner's lifetime and exactly one destruction.

A fixed native bridge function may explicitly declare
`(@pragma (c-ext-init-read object))` on an exact shared managed native storage
formal, such as `(params (object &Regex))`. This permits the native function to
read diagnostic state after a completed initialization attempt, including a
failed attempt. The bridge author promises that the native API accepts that
state. It is a read-only, call-scoped loan of the original object at its original
address, with the same canonical owner type and ordinary overlap rules.

Allocation alone does not grant this access. Wove records completion only after
the declared native initializer actually returns; its return value is preserved.
The ordinary activation contract remains separate: `c-ext-init` activates on
success, its finite `statuses` form uses the declared accepted values, and
`c-ext-init-always` activates on every completed return.
For caller-allocated storage, `(c-ext-init-nonzero table)` activates on any
nonzero native i32 status. The caller still receives the exact status. A failed initialization
remains inactive and eligible for retry. A diagnostic read does not activate the
object, initialize its native fields, reset any tail bounds, or create a
destructor obligation. Unattempted and failed owners are freed without calling
the native destructor. An active owner retains its existing single destruction.

Moves preserve the same object and completed-attempt evidence; the old binding
or a consumed owner remains unusable. Ordinary shared/mutable operations and
Wove helper loans still require an active owner. A mutable, consuming,
pointer-owner, ordinary scalar, macro or variadic formal cannot use
`c-ext-init-read`. This declaration adds no native field access or retained
reference.

A fixed native initializer for `cstr-vector` storage may also accept updates:

```wove
(@pragma (c-ext-init output)
         (c-ext-vector-update output flags WRDE_APPEND WRDE_DOOFFS
                              WRDE_REUSE 0 (statuses WRDE_NOSPACE)))
```

The first two names select the original exclusive storage and an ordinary
`i32` flag word. The four native integer masks select append, reserved
prefix, replacement and unsupported operations, in that order. A zero mask
disables a selection. The caller supplies the flags unchanged. A fresh call
needs inactive storage. Append and replacement require a complete result with the same prefix
mode so the native call can release previous rows at the original offset.
Replacement retires the previous result even on failure.
Wove checks these conditions after argument capture and rejects simultaneous
append and replacement or any unsupported bit before the native call.

Zero marks a complete result. The listed native statuses allow partial reads
and cleanup. Neither a partial nor a cleanup-only result permits another
update. Other failures keep an earlier append cleanup obligation but grant
no vector access. With `c-ext-init-always` the destructor also runs for other
failed calls. A zero count yields an empty view without fetching the pointer
table. Calls that borrow a vector exclude mutation and release while its
rows are live. For shell word expansion supply `WRDE_NOCMD` to prohibit
command substitution.

An explicit `c-ext-nullable object` composes in either metadata order. An absent
argument uses the declared native pointer type without inspecting storage or
creating a loan. A present argument must still have completed initialization.
For example, a project bridge can declare the actual `regerror` arguments with
`c-ext-init-read preg` and independently nullable `preg` and output buffer;
failed `regcomp` does not thereby authorize `regexec` or `regfree`.

An authored native `struct` may combine its public field declarations with the
existing managed-storage lifecycle metadata. For example, inside a project
`<regex.h>` bridge that imports canonical `<stddef.h>` `Size`:

```wove
(struct Regex (@pragma (c-ext-owned (drop regfree) storage))
  (c-type "regex_t") (fields (re_nsub Size)))
```

This is one canonical native storage owner. `native:alloc`, native initialization,
moves, helper loans and cleanup keep the original object and its native address;
it does not also acquire a copyable record representation or a field-only payload.
`regex/re_nsub` and `(struct:get regex re_nsub)` read the declared scalar through a
const pointer only while that owner is active. The result retains the exact
declared type, including native typedef identity. Imported owner and field-type
aliases and shared/mutable helper owner parameters use the same field lookup.
These immediate scalar reads obey whole-owner shared/exclusive access rules and
finish before subsequent ownership transfer or mutation.

Allocation and a failed-only initialization do not authorize ordinary field reads.
A moved or consumed binding remains unusable, and a declaration permitting a
native diagnostic consumer to inspect failed initialization does not grant field
access. Field reads do not activate the owner or change destructor obligations.
Pointer reads, inline-array fields, nested record values, member addresses and
ordinary member writes retain their separate unsupported contracts. Managed native storage remains unavailable as an implicitly copyable
native aggregate or ordinary owning array element. Clang owns native field
existence, type compatibility and representation; Wove trusts the authored bridge.

A managed native storage `struct` may explicitly name a direct borrowed pointer
member with `(@pragma (c-ext-prepare-field endpoint))`. Its declared field type
must be an exact `c-ext-scoped pointer` alias. For example:

```wove
(type Cursor (@pragma (c-ext-scoped pointer) (c-ext-byte-cursor))
  (c-type "const unsigned char *"))
(struct Item
  (@pragma (c-ext-owned (drop item_drop) storage)
           (c-ext-prepare-field endpoint))
  (c-type "item_t") (fields (endpoint Cursor)))

(let-mut item (native:alloc Item))
(set item/endpoint (Cursor:at &input input.len))
```

This assignment requires an exclusive, available local original allocation and
an inactive runtime object. It captures the target before evaluating the RHS,
then rechecks the same current resource before writing. It never loads an old,
potentially uninitialized member. Preparation does not activate storage, record
an initialization attempt, change tail bounds or create a destructor obligation.
The ordinary initializer and diagnostic guards retain those responsibilities.

Every source captured by a preparation write must survive the owner's cleanup.
Overwriting a pointer, storing null or calling an initializer preserves all
previous source restrictions. Local whole-owner moves and replacement retain
those obligations and the native object's original address. An allocation site
reached again cannot erase a still-live prior resource or its history.

A participating owner may be passed directly to its declared fixed native
initializer or a declared nonretaining scalar/void `c-ext-init-read` diagnostic.
The complete call must use supported argument modes; a callback, consuming or
ordinary owner loan cannot accompany an initializer as an implicit escape.
Initializer calls invalidate current member knowledge while retaining all source
obligations. Helper, formal, return, container and nested-owner transport remain
unavailable for participating owners, including null-only preparation. These
restrictions do not narrow ordinary unprepared owners. Preparation adds no
pointer-member reads, member addresses, pointee mutation or nested field writes.

A bridge author may additionally permit a particular raw native consumer to read
prepared storage before any initialization attempt:

```wove
(@pragma (c-ext-init-read object)
         (c-ext-prepared-read object endpoint (when selector NATIVE_CONST)))
```

The named formal retains its exact shared storage-owner type and every written
native argument. `endpoint` must be its explicitly selected preparation field,
with an exact scoped byte-cursor type. `selector` names an unadapted by-value
integer formal, and `NATIVE_CONST` names an authored native integer `const`
declaration. An imported alias preserves that defining declaration. Readonly or
mutable native variables, expression macros, local aliases, shadowed locals,
computed selectors and numerically equal constants do not supply its identity.
Duplicate or malformed clauses are invalid. Nullability and initialization-read
metadata compose independently of their order.

The extra permission requires the exact still-current original allocation and a
definite current member value made by `Cursor:at`, with all ordinary access and
source-lifetime obligations still satisfied after every argument effect.
Copies and joins of constructed cursors preserve construction; a reachable null
or opaque alternative does not. Missing evidence retains the existing
completed-initialization-attempt guard. Accepted prepared calls still check the
original storage and nonnull member at runtime before entering C. Explicit
nullable owner absence remains a separate contract.

A prepared consumer neither activates storage nor records initialization
completion, resets counts or creates destructor obligations. Completed successful
and failed initialization reads keep their original behavior. The clause grants
no ordinary Wove member read or address, pointee access, terminator, read extent
or source/window pairing. The bridge author remains responsible for the actual
native consumer's selector, flag and string preconditions. For example, an
authored Darwin `regerror` bridge can select `REG_ATOI` and `re_endp` through this
generic contract; that grants no `REG_PEND` source-pair permission.

Checked function signatures and exact formal queries expose shared and mutable
native storage parameters as `reference` descriptors with a canonical
`native_owner` element and `storage: true`. Imported aliases retain the defining
type's target. These are checked Wove bridge contracts; native representation
remains explicitly unavailable, and the descriptor does not report current
initialization, liveness or ownership transfer.

Managed native pointer owners, including `File`, can be elements of heap and
fixed arrays. Each occupied slot holds the original native pointer and its
exact declared Wove owner type. A slot's initialized state is separate from
an initialized null owner; cleanup skips vacant slots and applies the owner's
existing null and destructor rules to occupied slots. Initialize with a fresh
owner or an explicit move. Replacement, removal, growth and fixed-element
moves preserve ownership and release each remaining resource once.

A fixed native function with a shared pointer owner parameter can declare
`(c-ext-storage-alternative handle PrivateSemaphore)`. Pass `&named` to
lend the pointer or `(&mut local)` to lend the initialized native object's
address exclusively. Initialization, consumption and cleanup still require
the original nominal type. A native `(shared (@pragma (c-ext-zero)) i32)`
parameter requires a checked zero literal. The caller supplies the value.

For an empty native pointer owner, `(c-ext-init result (statuses 0))`
accepts the returned pointer only on zero status. A failed call clears
the slot without inspecting the output. Use the bare `c-ext-init` when
the pointer itself determines whether cleanup is required even on error.

A fixed `c-ext-owned` address-storage type with a destructor can declare
`(c-ext-transferable)` to allow a Wove record field to own its storage.
A move transfers the storage descriptor, keeping the native object at its
original address. The receiving record now owns cleanup. Moved fields are
inactive. The same initialization and held-state checks apply as for local
storage. This does not grant `Send`, `Sync` or shared mutation. The bundled
pthread mutex and condition types opt in.

A synchronized record owns a mutex and an independent payload record.
The two names in the pragma identify those fields in declaration order.
A native mutex declares `(c-ext-mutex)` and `(c-ext-transferable)`. The
bridge promises mutual exclusion on zero from its acquisition operation
and release on zero from its release operation. Use a fresh, initialized,
unheld mutex. The payload must itself satisfy the requested thread
capability before the enclosing record can cross a thread boundary.

```wove
(struct Counter (@pragma (synchronized lock data))
    (fields (lock Mutex) (data State)))

(fn visit (generic (fn Run (fn-type (params (mut State)) (returns i32))))
    (params (owner &Counter)) (returns i32)
    (body
        (if (call pthread_mutex_lock (&mut owner/lock)).nez? (then (call abort)))
        (let result (call Run (&mut owner/data)))
        (if (call pthread_mutex_unlock (&mut owner/lock)).nez? (then (call abort)))
        (return result)))
```

The acquisition, callback and release form the checked scope. Each lock operation
must test for a nonzero result and terminate the process on failure.
The callback binding calls one Wove operation with the protected payload
and receives a scalar. Both the callback and a wait predicate may take
additional scalar parameters from the visitor after the payload. Pass
them directly so evaluating arguments under the lock introduces no
additional calls or loans. The final callback may also reborrow a separate
mutable parameter directly, for example to move an item from the queue
into a waiting caller’s slot. The predicate cannot use this form because
it may run repeatedly before the transfer. An early return resumes at
the unlock. Direct field access outside this sequence is rejected.
This contract covers ordinary returns. Avoid reentrancy, nonlocal
transfers and thread termination while holding a lock.

A synchronized record can include condition variables after the payload.
Their stable native storage declares `(c-ext-condition)`. Between
acquisition and the callback, a visitor can wait in a predicate loop.

```wove
(while (call waiting (&mut owner/data))
    (body
        (if (call pthread_cond_wait (&mut owner/changed) (&mut owner/lock)).nez?
            (then (call abort)))))
```

The predicate's loan ends before the wait releases the mutex. Success
reacquires the same mutex before the predicate runs again, including
after a spurious wakeup. After the callback, the visitor may signal or
broadcast before releasing the mutex. Every synchronization failure
must terminate the process. The trusted bridge marks the two-argument
wait with `(c-ext-condition-wait)` and the one-argument notification with
`(c-ext-condition-notify)`. The lock, payload and every condition must
come directly from the same receiver.

For a single outstanding acquisition on local initialized storage, declare
`(c-ext-acquire lock (statuses 0 EOWNERDEAD))` on a fixed i32 operation
taking an exclusive storage loan. It requires idle storage and establishes
a hold only for a listed status. A failed try leaves it idle.
`(c-ext-release lock (statuses 0))` requires a hold and clears it only for a
listed result. `(c-ext-held lock)` requires a hold and preserves it.
A wait that reacquires except on one result can use a release contract
listing just that result. The bridge author must account for every outcome.
These contracts preserve native results and do not provide cross-thread
coordination. Reentry, release without acquisition, consuming held storage
and abandoning it at scope exit trap before any invalid native operation.
The caller must release the hold on every exit path.

Indexed shared and exclusive owner loans evaluate the index once and retain
the containing array's lifetime. Dependent descriptors keep that same origin;
overlapping mutation or ownership transfer remains excluded conservatively.
A native initializer can fill an occupied empty pointer slot using its existing
`c-ext-init` contract. Borrowing a vacant slot or using a missing handle still
traps. Managed native storage owners and the existing restrictions on owning
fixed-array views and default allocation retain their separate contracts.

Before `build` publishes a shared library, the selected Clang toolchain validates the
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
shared library, public header and retained C.

Historical full reference: [native bridge contracts](https://github.com/wove-lang/wove/blob/441100e53b916fe12accbfea89a0cfc66af8c41c/LANGUAGE.md#c-interop) and [shared-library ABI](https://github.com/wove-lang/wove/blob/441100e53b916fe12accbfea89a0cfc66af8c41c/LANGUAGE.md#shared-libraries) for exact signatures and lifetimes.

### Readonly native gather arrays

An explicit `(c-ext-readonly-gather vectors)` composes with the original
`(c-ext-array vectors count)` relation on a shared native record descriptor.
The native record uses its declared C layout and scoped pointer fields marked
`(c-ext-scoped-field)`. Nested native records retain those same exact component
identities. The gather contract promises readonly descriptor and pointee access
for the duration of this call, without retaining or modifying either afterward.

Every present actual must supply complete initialized descriptor components and
known current shared lenders. Heap-backed arrays use their actual current element
summary; fixed arrays lend their actual initialized inline payload and containing
place. Duplicate shared pointee backing is valid. An equal view type, unknown
native constructor result or missing initialized element supplies no proof.
These static obligations remain mandatory even when the original runtime count
will select the native no-access branch.

The independently authored `(c-ext-count-domain count minimum maximum)` may
suppress the original descriptor-count check outside its inclusive native
interval. It changes no argument, result or native error. An explicit
`(c-ext-nullable-when-no-access vectors)` separately permits absence on that
branch; original-zero and unconditional null policies retain their own meanings.
A gather without a count-domain clause keeps the ordinary unconditional extent
check.

Raw native pointee lengths and the native operation's other validity rules remain
caller obligations unless separately declared. A gather does not assert or infer
a relation between an arbitrary native length member and a pointer's readable
byte extent. It creates no sidecar or replacement native record. Mutable/scatter
gathers, owning descriptor elements and incomplete native factory payloads remain
unsupported by this readonly contract.

### Exclusive native scatter arrays

`(c-ext-exclusive-scatter vectors)` composes with the same original counted
shared native descriptor array, native count domain, and independent absence
policies. Descriptor metadata stays shared and uses its declared C layout.
Every actual pointed component must carry a genuine mutable byte cursor
acquisition from its original `u8` or native character buffer. Exact identity
helpers preserve the existing acquisition; certified fresh constructor helpers
acquire from the caller's still-current original mutable operand. Opaque native
results and `(from ...)` dependencies retain lifetime restrictions only.

Fixed constructors and ordinary appends retain the actual complete ordered
component occurrences. Equal complete proofs survive control-flow joins;
differing or unknown proofs, ranges, and unrepresented mutations lose scatter
eligibility while retaining conservative lender histories. Every actual writable
occurrence must coexist with all other arguments and all other scatter arrays
in the native call. Copies and repeated entries retain their multiplicity:
passing one writable pointer twice cannot become a single unique writer.
Current permission is rechecked after all original operands evaluate.

A canonical typed null pointer contributes no pointed backing or writable
capability. Raw native pointee and length validity remain caller obligations;
this contract infers no relation between an arbitrary native length member and
a cursor's source extent. Native counts, offsets, results and errors remain
unchanged, with no sidecar or replacement record.

### Nested native message buffers

A native record can declare `(c-ext-span pointer count)` for a scoped
pointer field and its integer length. A direct byte cursor checks the
count against the original byte view after the initial offset. A scoped
pointer declared with `(c-ext-vector-address Row)` takes the address of a
complete fixed array of initialized native descriptors. Its extent counts
rows. Both checks use the evaluated operands once and reject negative or
excessive lengths before entering C. An indirectly supplied byte cursor
retains its ordinary borrowing restrictions but supplies no extent proof.

Use `(c-ext-checked-gather header)` for a shared header or
`(c-ext-checked-scatter header)` for a mutable header. Both require
a complete local header with a checked vector and checked payloads.
On a batch, apply the same directive to a mutable array with an explicit
`c-ext-array` count. The native operation may write per-row results in either
case. The containing vector and payloads stay borrowed through the operation.
Every receive buffer must be writable and disjoint across the whole batch.
The bridge promises synchronous access and preservation of the original
descriptor pointers and input bounds.

A scoped pointer with `(c-ext-aligned-buffer Storage)` accepts
`(Pointer:at (&mut bytes) offset)` on initialized `u8` storage. The window
must contain at least `sizeof(Storage)` bytes at the native alignment of
`Storage`. It grants byte access only. On a checked header or one direct
embedded header, declare `(c-ext-buffer-field pointer count)`. Before each
call Wove checks the current byte count against that native size for every
submitted row. A null pointer requires zero. The bridge must preserve
the pointer and restrict writes to the offered count.

For socket messages use `(MessagePointer:at (&mut bytes) 0u32)` for
`msg_name` with storage sized for `SocketStorage`, or supply
`(MessagePointer:null)` and zero. Keep the submitted `msg_namelen`
separately. Only after a successful receive, and only for completed rows,
interpret the smaller of the submitted and reported lengths as fresh address
bytes. A later send requires initialized input through its own submitted
length. Use `(MessagePointer:null)` for `msg_control` and zero for
`msg_controllen`. Fields marked `(c-ext-zero)` take a literal
zero or a checked conversion such as `(int:convert SockLen 0u32)`.
Pass the original flags. Linux sends check the evaluated flags for
`MSG_ZEROCOPY` before making the call. For `recvmmsg`, supply null or a
mutable timeout that can receive the remaining time.

Check the signed result before interpreting any output. Zero bytes can be
a complete datagram. The batch result counts completed rows, and only those
rows have fresh lengths and flags. With `MSG_TRUNC`, a reported length can
exceed the total capacity. Consume each vector in order, taking at most the
smaller of its capacity and the remaining reported length. Reading previously
initialized storage outside that prefix gives no evidence of delivery.

### Asynchronous native requests

A fixed direct native call can declare one request parameter. Its role
describes the contract of the supplied native operation. Wove keeps the
original control block and its buffer loans live across calls.

```wove
(fn submit (params (r (@pragma (c-ext-request submit-exclusive)) (mut Request))) (returns i32))
(fn status (params (r (@pragma (c-ext-request poll EINPROGRESS)) &Request)) (returns i32))
(fn finish (params (r (@pragma (c-ext-request collect)) (mut Request))) (returns SSize))
```

Use a named mutable local of a native record type with scoped fields.
`submit-exclusive` requires writable, disjoint backing. `submit-shared`
permits readable backing. Callers remain responsible for valid native
arguments, including buffer lengths, flags, descriptors and notifications.
The bridge promises a zero result on acceptance and no retained access on
single-request submission failure.

A fixed poll, cancel or collect function can declare
`(c-ext-request-view request VectorRequest)` to accept a second scoped
record for that parameter. Both declarations must describe the same
native control block. Construct one view and use that same local throughout
the request. The alternative preserves the declared reference permission
and never converts storage or changes which submission calls accept it.
A checked gather on a shared submission borrows the control block
exclusively and its payloads for reading.

```wove
(if (call submit (&mut request)).nez? (then (return 1i32)))
(while (:eq? (call status &request) EINPROGRESS) (body (continue)))
(let result (call finish (&mut request)))
```

Test the original submission result directly against zero. Poll the same
request against the native pending constant declared or privately imported
by the bridge. Immutable aliases of that declaration work. A same-named
constant from a different provider cannot prove completion. The unequal edge
allows one collection, including when the operation completed with an
error. A `cancel` argument can also be nullable. Neither cancellation nor a
`wait` call releases a request. Pending requests, uncollected results and
uncertain submissions block scope exit. A control block cannot be copied,
overwritten or reused while active. Its captured buffer loans remain
unavailable through other aliases.

Use a scoped native pointer alias with `(c-ext-object-address Request)`
for array slots. Construct each slot directly from the named object with
`(Observer:at &request)` for a wait or `(Slot:at (&mut request))` for a
submission. A typed `(Slot:null)` is an ignored entry. Supply an immutable
fixed list and a checked `c-ext-array` count. End a wait list's borrow before
collecting its members.

`(c-ext-request submit-list opcode INPUT OUTPUT SKIP)` declares a selector
field and three native constants. The operation and optional ignored mode
must resolve to the declaring bridge to establish a proof. Import aliases
and immutable local bindings preserve that identity. The operations select
exclusive buffer access,
shared access and no operation respectively. The next argument must be a
nonnegative i32 count within the fixed list. Use a literal prefix or
`(int:convert i32 slots.len)` for that exact list. Immutable local aliases
preserve either count. The full length must fit i32 when converted.
Each selected member needs a fresh record
initializer with a known selector. Keep the list, requests and any final
auxiliary record in the same scope. A supplied auxiliary record must be
an independent native value and remains pinned to scope exit. A zero result
accepts all active entries. A failed list may have submitted any subset, so
each potentially submitted entry remains pinned. Returning from that path
is unsupported until individual acceptance can be proved. The compiler
never inserts a wait, cancellation, collection or failure handler.

A native record marked `(c-ext-request-selector field CONSTANT)` requires
a named native selector when used as a submission input, as a direct
record field of that input or as its final auxiliary record. Use a direct
constructor or an immutable binding to one. Declare each case constant
in the record's bridge or privately import it there. Import aliases and
immutable local aliases preserve the selected declaration. A constant
with the same spelling from another provider cannot select the case.
Request operations promise
to preserve these inputs across submission, cancellation and collection.
Other mutable loans or assignments invalidate the proof. When the same
field has a `c-ext-complete-case`, supplying all ordinary fields explicitly
requires that alternate selector. A complete `c-ext-callback-case` instead
requires its own named selector. A zero integer payload counts as supplied.
Only active
members in the submitted prefix are checked. An optional fifth name
after `submit-list` identifies the leading i32 mode that ignores the
auxiliary selector in a four-argument call. Only a direct reference
to that native constant authorizes the exception.

### Same-frame native transfers

Declare a noncopyable native environment as a fieldless bridge record with
`(@pragma (c-ext-frame))`. The bridge promises an array type such as
`jmp_buf`. Declare distinct nominal types for incompatible save and
transfer pairs, even when both use the same C type. A frame cannot be
an array element or a record field. A fixed direct `c-ext-macro` declaration marks its first mutable
parameter with `(c-ext-save-frame)` or `(c-ext-transfer-frame)`. The save
returns i32. The transfer takes an additional i32 and returns void. A save
can also take an explicit i32, as in `sigsetjmp`. Each integer operand must
be a literal or a scalar parameter.

```wove
(use c-header "<setjmp.h>" (only (type Environment) setjmp longjmp))

(fn resume (params (code i32)) (returns i32)
 (body
  (let-mut env (struct:alloc Environment))
  (if (call setjmp (&mut env)).nez?
   (then (return 42i32))
   (else (call longjmp (&mut env) code)))
  (return 1i32)))
```

The save must be the direct operand of an equality or inequality test
against zero controlling an `if`. The unary `.eqz?` and `.nez?` forms also work. Emission keeps the invocation in that condition at
the original caller. Only the initial-return arm may transfer. Its first
statement must perform the transfer to that same local, with no pending
owner cleanup. A transfer with code zero follows the native rule and
returns through the nonzero arm. The compiler rejects stored save results,
environment copies, forwarding, intervening local mutations and cross-frame
transfers. The environment is initialized directly in its automatic slot.

## Configured local libraries

Shared `wovec.jsonc` configuration may declare local alias roots alongside
`profiles`, for example `"paths": {"lib": "vendor/wove-lib"}`. Import a module
with `(use wove-lib "lib:hashing/blake2b" (only blake2b))`. Selectors,
renaming, metadata and conditional selection behave as for `wove-file`.

For both `wove-file` and `wove-lib`, a path to a directory selects the file
named after that directory with a `.wove` extension. For example,
`(use wove-lib "lib:hash/blake2b" (only blake2b))` loads
`hash/blake2b/blake2b.wove` under the configured root. Relative imports
inside that file start in `hash/blake2b/`. The usual `(only ...)` list is
required. An explicit path to the same file shares its module identity.

The resolved directory name determines the filename, including through
symlinks. Lookup takes one step. A missing entry reports a source read error
at the import, even if a sibling `blake2b.wove` or an `index.wove` exists.
Direct file paths keep their exact spelling, including extensionless files.
Embedded assets still require a file path.

Relative roots resolve from the defining configuration file's directory,
including when `wovec.jsonc` is a symlink. Absolute roots remain absolute.
Root strings are literal filesystem paths; they do not expand environment
variables or reference other aliases. The existing optional current-directory
`wovec.jsonc` discovery is unchanged, with no parent-directory search.

An alias is a nonempty decoded name without `:`, `/`, `\`, NUL or line breaks.
Unicode, spaces and other punctuation are allowed. A request requires its exact
configured alias, a colon and a nonempty relative module path. The ordinary
filesystem handles `.` and `..`; aliases do not create a package sandbox.
Unknown aliases and malformed requests fail at the authored import literal.
Invalid names, duplicate decoded aliases and invalid roots fail in configuration.

Expansion feeds the same canonicalization, input protection, dependency inventory
and graph identity rules as other local imports. Multiple aliases, symlinks,
hard links or relative spellings of a file reuse its existing loaded identity.
A library's internal `wove-file` imports resolve from that loaded file's directory.
`wove-file` itself remains a literal filesystem path, including any colon.
No network access, package fetching, dependency solver or version selection is
provided. `wove-pkg` is not an alias for this local feature.

Build, check, test, inspect and semantic formatting share the same invocation's
validated aliases. `inspect module` includes both local Wove providers in its
incoming/outgoing inventories. Aggregate `coverage.providers` is
`["wove-file", "wove-lib"]`; C headers and synthetic operations remain excluded.
Source spans and authored paths retain their original bytes after expansion.

## Native build paths

In a Wove file on disk, an explicit `./` header path in a `bridge c-header`
or `use c-header` resolves beside the file that declares it. For example,
`"./helper.h"` can travel with a library module without a caller-supplied
include directory. Separate modules can use the same local filename.
Bare names and angle-bracket headers retain the native include search rules.

`build` retains generated C, headers and objects together in a flat `modules`
directory. Toolchain queries, header and type probes, compilation and linking
run from the caller's working directory. Raw relative include paths, forced
includes, response files and foreign inputs resolve there without rewriting.
Generated probe sources, compilation-unit sources, objects and output paths
remain qualified private paths; each compilation receives an explicit `-o`.

The effective jobs count bounds concurrent module rendering and native
compilation units. Checking, shared planning and staging run serially. Jobs=0 selects
twice the detected logical CPU count, bounded by actual inputs. Positive
explicit counts are used unchanged. Each generated
`unit-N.c` includes its assigned module C files and produces one `unit-N.o`.
The original module C/header names and Wove declaration ownership stay stable;
`modules.json` records exact unit membership and object selection. Jobs=1 creates
one unit and runs one child at a time. Unknown CPU counts fall back to one,
and automatic budgets saturate at 2147483647.

## Timing

For `build`, `check`, `format` and `test`, set `"time": true` in a project profile to
report phase and total wall time on stderr. Named profiles inherit omitted
settings from the default profile. An explicit `--time` enables the same report
even when the selected profile sets false. Timing follows the effective human
diagnostic setting; otherwise it uses JSON. Help and version bypass project
configuration and accept explicit `--time`. The `emit` phase includes module
planning, rendering and staging for native builds.


### Formatter layout

Formatting first renders checked source IR with explicit operations and literal
types. For example, `items[0u32].eqz` expands to
`(u32:eqz? ([]:get items (u32 0)))`. Type and borrow prefixes, field access and
constructors also expand before selected formatting rules run. `--no-defaults`
disables the built-in layout and shorthand preferences; canonical IR expansion
still applies. Metadata payloads remain descriptive data, and literal contents
retain their values. Named integer bounds such as `i32:MIN`, `i32:MAX` and
`u32:MAX-I32` retain their names in every formatting mode, including
`--no-defaults`.

Caller metadata refresh is off by default. `wovec format --callers` or profile
`format.callers: true` opts into adding and refreshing `@callers` entries for a
complete discovered project. `--no-callers` overrides an enabled profile.
Without this option, existing entries retain their contents and missing entries
are left absent. Explicit file selections remain outside the complete-project
refresh boundary; an opted-in refresh reports a skipped notice for them.

Generated caller entries group occurrences by project-relative file path:
`(@callers ("abc.wove" (fn_foo 1) (fn_foo 2) (fn_bar 1)))`.
Each pair contains the authored caller function name and a one-based
call-occurrence ordinal. Ordinals restart for each caller function and callee.
Files are ordered by path; functions and occurrences retain source order within
each file.

Explicit files load their imports for checking without making those imports
formatting targets. In inactive platform, test or disabled bodies, enabled
receiver and nominal-constructor shorthand preferences may render the admitted
parsed IR roles without resolving their type. Their operands and metadata still
pass through IR serialization and the selected rules; source expression text is
not copied as a substitute. Disabling the corresponding preference, including
with `--no-defaults`, requires complete facts for explicit expansion. Generic
bodies can retain authored inferred heads, nominal constructors and
unary chains. Unresolved method dispatch and computed type extents still
require checked facts. An unavailable
required fact reports its original source span. Every selected replacement is staged before publication;
a canonical or semantic failure leaves all selected files unchanged. Filesystem
publication still verifies each target's identity and preserves existing modes.

`wovec format --line-width N` (profile `format.lineWidth`) wraps executable
expression groups that exceed the remaining display columns. The default is
100; zero disables width wrapping. An expanded group places its ordinary operands
on separate indented lines while retaining names, call targets and constructor
types beside their tag. Expanded calls keep `call` and the target together on
their own opening line, then fill indented argument rows up to the configured
width. Expanded array and struct `new` constructors fill rows the same way,
keeping each element or complete field together. Struct and enum definitions
retain their separate field/variant lines. Complete values retain adjacent
prefixes and postfixes; multiline values and metadata retain their boundaries.
Small nested expressions stay inline. Existing mandatory
layout rules still apply. Four-column tab stops and Unicode display cells count
toward the target; metadata text, indivisible tokens and declaration headers are
not split. `--no-defaults` suppresses the built-in width while explicit profile
or argv values still apply.

`wovec format --doc-spacing` (profile `format.docSpacing`) puts one blank line
between sibling forms when either directly owns `@doc` metadata. It is enabled
by default, disabled by `--no-doc-spacing` or `--no-defaults`, and independent
of function spacing and metadata-line selection. Nested documentation does not
document its containing statement, and metadata examples remain opaque. Container
closers and attached receiver suffixes stay tight.
It also separates a root module or C bridge header, including its metadata,
from its first declaration. Consecutive undocumented declarations stay grouped;
this boundary applies whether the first declaration is a `let`, `const`, `use`
or another member. Empty containers and metadata payloads remain unchanged.

`wovec format --metadata-lines` places each metadata entry on its own line,
including `@callers`, unknown entries and metadata inside functions. Ordinary
operands following metadata start on the next line; enclosing closing
parentheses may stay attached. Binding names stay beside `let` or `let-mut`.
An executable `set`, `:set` or `[]:set` keeps its complete target beside the tag,
before attached metadata; remaining operands keep their order. Record fields
and metadata examples keep their own roles. The profile field is `format.metadataLines`.

`wovec format --group-uses` puts consecutive `use` declarations on separate
lines, with one blank line before and after each group and no extra blank lines
between imports. The profile field is `format.groupUses`. Grouping preserves
import order and declaration containers; it also separates a final group from
its enclosing closer.

`format.mergeImports` is enabled by default. Within each consecutive sibling
`use` block, it combines metadata-free selective imports with identical provider
and quoted source spellings. The first occurrence retains its position; later
`only` entries are appended in their original order, including namespace and
alias forms. Imports with metadata remain separate so documentation and
selection conditions retain their owners. Different source spellings and
declaration scopes stay distinct; declarations split import blocks.
`--no-merge-imports` disables it, and `--no-defaults --merge-imports` selects it
independently. Import grouping remains a separate layout setting.

`format.sortImports` is enabled by default. It stably orders each consecutive
sibling import block with `c-header` first, `wove-lib` second, and `wove-file`
third. Within each provider kind, quoted source names use bytewise lexical order.
Metadata travels with its complete declaration; equal keys retain
their relative order. It does not sort `only` lists or cross declarations and
container scopes. `--no-sort-imports` disables it; `--no-defaults --sort-imports`
selects sorting without merging or other default rules. Both settings can be
selected independently through CLI flags or profile booleans.

`wovec format --function-lines` puts each direct function field on its own
line, keeping the opening `fn` and name together. This includes metadata,
`generic`, `params`, `returns` and `body`, in their authored order. Their nested
contents are not otherwise expanded. The profile field is `format.functionLines`.
The rule applies to Wove and native function declarations, including declarations
in disabled groups, but not callable types or metadata payloads.

`wovec format --body-lines` puts each ordinary direct item of the root module,
C bridge or declaration group (including disabled groups), and each direct
statement inside a function, `while`, `for`, `then` or `else`
body on its own line. A single ordinary child of a `then` or `else` arm
shares its header line when it fits; multiple children begin below the header.
Metadata retains its own line rule, and width wrapping can expand a single child. Module metadata retains its
independent metadata layout rule; nested initializers and module-shaped
metadata payloads are not module bodies. Empty bodies stay empty and nested
expressions retain their layout. It does not expand fields or parameters named
`body`, or body-shaped metadata payloads. The profile field is `format.bodyLines`.
Combine it with `--function-lines` to also separate the function signature fields
from the body. `--no-body-lines` overrides a profile that enables this rule.

`wovec format --struct-lines` puts direct struct and enum sections, each entry in
`fields`, and each variant in `variants` on their own lines. It surrounds these
declarations with blank lines between sibling sections. An enclosing closer stays
attached. The opening tag and name stay together, entry order and payload type
spelling are preserved, and empty `fields` or `variants` stay empty.
It applies to Wove and native declarations, including disabled groups, without
expanding type-shaped metadata payloads or fields named `fields` or `variants`.
The profile field is `format.structLines`; `--no-struct-lines` overrides a
profile that enables it.

With `--condition-headers` (profile `format.conditionHeaders`), a match arm's
selector stays beside `case`, including enum variants, integer patterns and `_`.
Case bindings and statements keep their normal layout and width wrapping.
This selection applies only to actual match arms, including matches in module
initializers; case-shaped fields and metadata examples remain unchanged.

`wovec format --compact-types` joins shared and slice type prefixes, for example
`(& ([] (& ([] u8))))` becomes `&[]&[]u8`. Fixed arrays use braces: `([] u8 8)` and `([]u8 8)` become
`[]u8{8}`. A compound element keeps grouping, so `([] ([] u8) 4)` becomes
`[]([]u8){4}`, while `([] ([] u8 4))` becomes `[][]u8{4}`. Type metadata retains its owner; mutable permissions, value borrows
and opaque metadata payloads keep their existing forms. The profile field is
`format.compactTypes`; `--no-compact-types` disables the rule.

These layout rules are enabled by default. `--no-defaults` disables the built-in
layout baseline; individual options can then select the rules to apply.
The profile field `format.defaults` selects the same baseline, and `--defaults`
can re-enable it. Explicit per-rule profile values and flags override the
baseline, independent of the order of the group and individual flags.
For example, `wovec format --no-defaults --body-lines file.wove` enables only
body layout unless the selected profile explicitly enables other rules.
`--no-metadata-lines`, `--no-group-uses` and `--no-function-lines` override
profiles that enable the corresponding rules.
Named profiles inherit missing fields from the default profile, and
argv overrides the selected profile. These layout rules apply to the canonical
source of explicit files and discovered sources after their required semantic
facts have been checked.

`format --branch-lines` (profile `format.branchLines`) puts each direct `then`
and `else` arm of an `if` expression on a separate line. Nested expressions keep
their layout, and metadata examples and record fields keep their spelling.
This rule is enabled by default and can be isolated with `--no-defaults`.

`format --expect-lines` (profile `format.expectLines`) puts each direct `tests`
and `issues` entry inside `@expect` on its own line, preserving entry order and
payloads. It is enabled by default and can be isolated with `--no-defaults`.

`format --doc-strings` (profile `format.docStrings`) uses double quotes for
single-line `@doc` text and backticks when its decoded value contains LF.
Backticks inside raw text are doubled. An escaped carriage return keeps quoted
spelling because raw strings normalize CR to LF; the decoded text is preserved.
Other string roles are unchanged. This rule is enabled by default and can be
isolated with `--no-defaults`.

Metadata data lists may use a double-quoted string as their head, such as
`(@callers ("abc.wove" (fn_foo 1) (fn_bar 1)))`. These lists remain opaque data;
ordinary executable forms still require an unquoted tag.

Metadata can appear anywhere among the direct children of any form. It belongs
to that enclosing form, independently of names, header slots and ordinary
operands. Metadata entries retain their authored order; ordinary children also
retain their order. Nested metadata remains attached to its own form.

For example, `(if (size.lt? 32u32) (@doc "Small input") (then ...))` and
`(if (@doc "Small input") (size.lt? 32u32) (then ...))` describe the same control.
Likewise, `(struct S (fields ...) (@doc "Record"))` and
`(struct (@doc "Record") S (fields ...))` describe the same named struct.
A name or other required ordinary operand is still required. Metadata content,
shape and applicability checks are unchanged; placement itself is unrestricted.
The formatter chooses a consistent presentation without narrowing this grammar.

`format --condition-headers` (profile `format.conditionHeaders`) puts an `if` or
`while` condition or `match` value beside its tag, or a `for` binding and iterable
beside `for`, followed by metadata and control arms on their own lines. Metadata may precede,
separate or follow the ordinary header operands in the input. Ordinary whitespace within the condition is compacted; literal text
and nested metadata retain their values and layout rules. The rule is enabled
by default and can be isolated with `--no-defaults`.

`format --function-headers` (profile `format.functionHeaders`) places the function
name, any required leading `generic` section, first `params` section and first
`returns` section on one line, before
metadata and the remaining fields. It compacts ordinary signature whitespace
and takes precedence over `--function-lines` for those header sections. Other
fields retain their order. This applies to actual Wove and C bridge functions,
not callable types or opaque examples. It is on by default and can be disabled
with `--no-function-headers` or `format.functionHeaders: false`.
`--no-defaults` disables it unless explicitly selected. Other function and
metadata line rules keep documentation and body sections on their separate lines.

`format --compact-booleans` (profile `format.compactBooleans`) emits `true` and
`false` for canonical `(bool true)` and `(bool false)` values. It is enabled by
default; `--no-defaults` disables it unless explicitly selected. Metadata-bearing
forms and fields named `bool`, `true` or `false` retain their owning structure.

`format --compact-integers` (profile `format.compactIntegers`) emits integer
suffixes such as `42u32` for explicit primitive integer literals. All signed and
unsigned widths from 8 through 256 bits are supported. Magnitude, radix and
separators are preserved. Floats, characters and metadata-bearing literal forms
retain their explicit form. This rule is enabled by default and follows the same
`--no-defaults` and explicit-option precedence as boolean compaction.

`format --field-paths` (profile `format.fieldPaths`) joins projections from named
receivers: `(struct:get value field)` becomes `value/field`. Nested named
projections compose into one path, including after an enabled array index:
`(struct:get items[index] field)` becomes `items[index]/field`.
Metadata-bearing and parenthesized computed-receiver
projections retain their explicit form. The rule is enabled by default and can
be selected independently after `--no-defaults`.

`format --array-indexes` (profile `format.arrayIndexes`) emits named array reads
as `items[index]`, including compound indices such as `items[(u32:inc index)]`.
Index expressions containing metadata, control forms or compound type forms stay
explicit so their other formatter rules can still operate. This preference is
enabled by default and can be disabled or independently selected.

`format --array-ranges` (profile `format.arrayRanges`) emits half-open named
array ranges as `items[start..end]`. Bounds may be compound scalar expressions;
metadata and control/type forms keep the range explicit, as with array indexes.
It is enabled by default and follows the same independent selection rules.

`format --struct-constructors` (profile `format.structConstructors`) emits
`(Foo:new ...)` for `(struct:new Foo ...)`. Constructor metadata stays attached
regardless of its original operand position. This initial rule joins simple
nominal names outside generic and disabled forms; other constructors stay
explicit. The rule is enabled by default and independently selectable.

`format --array-constructors` (profile `format.arrayConstructors`) emits complete
array constructor heads: `([]:new ([] u8 8) ...)` becomes
`(([] u8 8):new ...)`. The independent type compaction rule then produces
`(([]u8 8):new ...)`. The same rule emits `(([]u8 128):repeat value)` for
`([]:repeat ([]u8 128) value)`, and `([]u8:alloc count)` or
`([]u8:try-alloc count)` for allocations with an explicit element type.
Extents and metadata are retained. Nested type spelling remains independently
controlled by `compactTypes`. The preference is enabled
by default and can be selected independently after `--no-defaults`.

`format --shared-borrows` (profile `format.sharedBorrows`) emits `&value` for a
shared borrow of a named place. It composes with selected field and bracket
shorthand. Mutable borrows, metadata-bearing borrows and computed places retain
their forms. Type spelling remains controlled by `compactTypes`. Shared borrow
compaction is enabled by default and can be selected independently.

`format.unaryReceivers` is enabled by default. It uses receiver suffixes for
single-argument operations on atomic values: `(:inc i)` becomes `i.inc`,
`(:to-u32 byte)` becomes `byte.to-u32`, and `(:to-u64 (:len data))` becomes
`data.len.to-u64`. Names, paths, indices, integer literals and existing bare
chains qualify. When the operand is a complete colon operation instead, an
unannotated unary wrapper may fold into that head:
`(:to-u32 (:or a b))` becomes `(:or.to-u32 a b)`. Atomic shorthand still takes
precedence, and this does not enable binary receiver syntax. Calls and control
forms retain their existing spelling. Metadata stays attached to its operation;
an annotated outer unary form remains separate. Disable this preference with
`--no-unary-receivers` or `--no-defaults`;
select it independently with `--unary-receivers` or the profile field.
Destination-sensitive predicates such as `u32:fits` remain qualified.

The formatter always writes comparison and Boolean connective names with their
canonical `?` marker from the resolved opcode, including with `--no-defaults`.
Inferred and receiver preferences select the surrounding syntax independently.
Integer bitwise operations and unrelated predicates such as `fits` retain their
names. Opaque metadata retains its original role; an unresolved integer `:and`
does not acquire a Boolean meaning without checked facts.

`format --inferred-operations` (profile `format.inferredOperations`) omits a
value operation's namespace when the existing first-operand catalog selects
the same operation. For example, a compound `(u32:add left right)` can become
`(:add left right)`, and `(u64:to-u32 value)` can become `(:to-u32 value)`.
Selected receiver, field, index and range spellings keep priority. This rule
is enabled by default and disabled by `--no-inferred-operations`,
`--no-defaults`, or the explicit numeric receiver policy.

Checked integer conversions with a builtin destination also use this rule:
`(int:convert i64 value)` becomes `(:to-i64 value)`, including native integer
sources. The default unary preference selects `.to-i64` for atomic operands;
explicitly enabling compound receivers also permits a parenthesized operand. Metadata remains
attached to the conversion and the destination type is unchanged.

Constructors, conversions to native or other non-builtin targets, byte
decoders, range predicates such as `u32:fits`, and checked arithmetic with a
writeback place retain their explicit type information. Nonscalar operations
whose first receiver is a projection or indexed place also keep the namespace
needed by existing place admission. Opaque metadata
payloads remain unchanged. In inactive bodies, enabling this rule may retain
an existing parsed receiver operation as an inferred prefix without inventing
a checked namespace. Generic functions use the same operation catalogs for
arrays, optionals and scalar expressions. Integer widths stay explicit
unless fixed independently of specialization, for example by an ordinary
function result or a matching typed literal in a comparison. Copying a
generic argument to a local does not remove its width constraint. Strict expansion still requires checked facts.

`format --git-changed` (profile `format.gitChanged: true`) narrows the normal
formatter selection to Git's staged, unstaged and untracked files. Profile and
CLI exclusions still apply, including to untracked files; ignored untracked
files and deleted paths are omitted. Renames select the destination. Explicit
source operands narrow this selection further. `--no-git-changed` overrides a
profile opt-in, independently of `--no-defaults`.

The command formats working-tree contents and never stages them. Git must be
available on PATH and the current directory must belong to a worktree; failed
queries or malformed responses preserve all selected inputs. An empty change
selection succeeds without semantic formatting work. Imported dependencies may
still need checking for changed roots. The Git subset cannot refresh complete
project caller metadata or supply the complete-project numeric rewrite proof.

### Flat scalar operations

Colon forms for integer `add`, `sub`, `mul`, `div`, `and`, `or`, `xor`, checked
`add-checked`, `sub-checked`, `mul-checked`, and Boolean `and?`/`or?` (including
legacy aliases) accept two or more operands. Each flat form is a binary left
fold: `(:sub a b c)` means `(:sub (:sub a b) c)`. Typed forms follow the same
rule. Unary result-head suffixes apply to the complete fold.

Each operand is evaluated once in authored order. Each binary step completes
before the next operand is evaluated, including overflow/division checks.
Boolean folds keep the existing short-circuit behavior while checking every
operand statically. Exact types and widths are unchanged; there are no empty
identities, unary folds, implicit widening, or Boolean xor. Metadata belongs
once to the authored outer operation. Right-nested subtraction, division and
checked arithmetic retain their distinct grouping and failure behavior.

`format.flatOperations` is enabled by default. It removes redundant matching
operation groups before other shorthand runs. Wrapping integer add/mul and
bitwise and/or/xor, and Boolean and/or, may absorb either side. Subtraction,
division and checked arithmetic absorb only an existing left spine; their
right-hand groups remain intact. Distinct types/operations, annotated child
groups, and uninstantiated constraints retain their grouping. Operand order
and intermediate traps are preserved. Disable it with `--no-flat-operations`,
`--no-defaults`, or the profile field; enable it alone with
`--no-defaults --flat-operations`. Canonical expansion still emits binary IR.
