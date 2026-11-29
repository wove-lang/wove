<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Wove language reference

## First program

```lisp
(module example
    (:doc `Show how a program calls a helper and returns an exit status.`)
    (fn twice (params (value i32)) (returns i32)
        (:doc "Double the input with wrapping i32 addition.")
        (body (return (i32:add value value))))

    (fn main (params (argv (shared-array (shared-array u8)))) (returns i32)
        (:doc "Return 42 when invoked without user arguments. Otherwise return 2.")
        (body
            (if (i32:gt (array:len argv) 1i32)
                (then (return 2i32)))
            (return (call twice 21i32)))))
```

Save this as `example.wove`, then build and run it.

```sh
wovec bin example.wove -o ./example
./example
```

The program exits with status 42. Run `./example extra` to exercise the
branch that exits with status 2. From a compiler checkout, use `build/wovec`
if `wovec` is outside your PATH.

Run `wovec help` to discover commands, or `wovec help bin`, `wovec help cc`,
and `wovec help fmt` for their operands and options.

### Print text

```wove
(module hello
    (:doc "Print a line using the bundled C stdio bridge.")
    (use c-header "<stdio.h>" (only puts))
    (let text "Hello, Wove")

    (fn main (params (argv (shared-array (shared-array u8)))) (returns i32)
        (:doc "Return success unless puts reports a write failure.")
        (body
            (let status (call puts (borrow-shared text)))
            (return (if (i32:ltz status) (then 1i32) (else 0i32))))))
```

Save this as `hello.wove`. Use `cc --check` to validate it without writing
output. Add `--human` for readable diagnostics. The default is JSON Lines.

```sh
wovec cc --check --human hello.wove
wovec bin hello.wove -o ./hello
./hello
```

It prints `Hello, Wove` and exits with status 0.

### Program entry

The entry module's `main` takes one `(shared-array (shared-array u8))`
and returns `i32`. `array:len` counts the arguments, including the
host's `argv[0]` when present. `array:get` selects one shared byte view
by its checked `i32` index. Row zero is the executable spelling supplied by
the host. User arguments follow in order. Each row contains the original
bytes without the C terminator, and an empty argument has its own empty row.
The views borrow the host strings for the duration of `main`.

## Source and scope

Use UTF-8 source. Spaces, tabs, and line breaks separate tokens and can
be used freely between forms. Use `(:doc "text")` or a raw-string `:doc`
to explain a form. Wove has no line or block comment delimiters. An
unquoted semicolon is a lexical error. A `(disabled ...)` group keeps
the enclosed source forms while skipping their semantic checks.

Wove source uses tagged forms. A file contains one named `module`. Each
Wove function definition has a name and exactly one `params`, `returns`, and `body` form.
Spell `(params)` for a zero-argument helper. Tags and names are case-sensitive.
An identifier begins with an ASCII letter or underscore. Its remaining
characters may also be ASCII digits. This grammar applies to module,
declaration, binding, parameter, field, variant, generic parameter, and
import names. Fixed words and operators retain their own spellings, such
as `let-mut` and `u32:add-checked`. Qualified built-in operations use
`family:operation`, as in `array:len` and `bool:and`. Metadata tags use
a leading colon, as in `(:doc "text")`.

A bare identifier reads its binding. Lookup starts in the current block,
then checks enclosing blocks, parameters, module bindings, and selected
value imports. A local comes into scope after its initializer. A nested
block can shadow an outer binding. Two declarations of the same name in
one block are an error. Loop and match payload bindings are visible in
their body and arm, respectively.

### Receiver shorthand

Write `(receiver.operation args...)` to call an operation on a bare
binding. The compiler looks up the binding in lexical scope, selects the
operation namespace from its type, and inserts the binding as the first
operand. Numeric and Boolean bindings use their exact type names, such as
`u32:` or `bool:`. Other value families use their canonical namespaces, such
as `array:`, `struct:`, `optional:`, and `worker:`.

| Shorthand | Canonical form |
| --- | --- |
| `data.len` | `(array:len data)` |
| `(data.get index)` | `(array:get data index)` |
| `(data.set index value)` | `(array:set data index value)` |
| `(data.try-reserve count)` | `(array:try-reserve data count)` |
| `(record.get field)` | `(struct:get record field)` |
| `(width.gt 1u32)` | `(u32:gt width 1u32)` for `width` of type `u32` |
| `index.to-u32` | `(i32:to-u32 index)` for `index` of type `i32` |
| `index.dec` | `(u32:dec index)` for `index` of type `u32` |
| `distance.neg` | `(f32:neg distance)` for `distance` of type `f32` |
| `(ready.and predicate)` | `(bool:and ready predicate)` |
| `pending.len` | `(worker:len pending)` for a worker queue |

Array `.get` takes an index expression. Record `.get` takes a bare
field name. When the receiver is the only operand, write `index.dec` or
`data.len` directly. Both the bare and parenthesized spellings use the
binding as a value or place. Calls with additional operands use parentheses.
Receiver forms apply the same type and ownership checks and preserve operand
order and Boolean short-circuiting.

Chain dot operations to use each checked result as the next receiver.
Every intermediate operation takes only its receiver. The terminal
operation can take written operands when the chain is parenthesized.
For example, `data.len.not-eqz` is `(i32:not-eqz (array:len data))` and
`(data.len.gt 1i32)` is `(i32:gt (array:len data) 1i32)`. The compiler
evaluates the receiver of each operation once, before any written
operands.

### Struct constructors

`(Point.new (x 3i32) (y 4i32))` has the same meaning as
`(struct:new Point (x 3i32) (y 4i32))`. The qualifier names the struct
in the type namespace. An imported type alias works the same way, even
with a local value of the same name. The compiler checks the same field
types and ownership rules and evaluates the initializers in written
order.

A constructor with no written operands accepts either spelling,
`Empty.new` or `(Empty.new)`, when `(struct:new Empty)` is valid.

Use `(struct:alloc Point)`, `Point.alloc`, or `(Point.alloc)` to allocate
one struct using the same layout rules as `array:alloc`. A copyable
struct starts with zeroed fields. A supported owning struct starts as an
unfilled local. For example, declare `(let-mut point Point.alloc)` and
assign a fresh or moved `Point` before reading, borrowing, or moving the
local. Replacement releases the previous owner. Scope exit releases
the owner still held by the local.

### Field paths

Write `record/header/size` to project successive fields from the bare
binding `record`. Each segment uses the identifier grammar. The example
means `(struct:get (struct:get record header) size)`.

A field path can read a value or denote a place. The same type,
mutability, borrow, and ownership checks apply as for nested `struct:get`.
Use `(set record/header/size 42i32)` for a writable field. For a
fixed-array field, `(array:len record/header/samples)` reads its length.

A field path can supply the first receiver of a dot operation or a chain.
The compiler resolves the path before selecting the first operation's
namespace.

| Shorthand | Canonical form |
| --- | --- |
| `record/header/samples.len` or `(record/header/samples.len)` | `(array:len (struct:get (struct:get record header) samples))` |
| `(record/header/samples.get index)` | `(array:get (struct:get (struct:get record header) samples) index)` |
| `record/header/samples.len.not-eqz` | `(i32:not-eqz (array:len record/header/samples))` |
| `record/header/size.inc` | `(i32:inc (struct:get (struct:get record header) size))` for an `i32` field |

A receiver path may use slash separators before a dot. Quoted import and
embed paths continue to use string syntax.

### Bracket indexing

Use `array[index]` to read or borrow the place selected by
`(array:get array index)`. Attach each opening bracket to its receiver.
The brackets contain one ordinary expression of type `i32`. For example,
`data[(call next_index)]` evaluates the index once. The same element-type,
bounds, live-slot, and borrow checks apply as for `array:get`.

Apply bracket, slash, and dot suffixes in their written order. Each
operation takes its receiver from the checked result of the preceding
step. For example, with a `u32` field `a`:

| Shorthand | Canonical form |
| --- | --- |
| `rows[i].len` | `(array:len (array:get rows i))` |
| `rows[i][j].gtz` | `(i32:gtz (array:get (array:get rows i) j))` for an `i32` element |
| `rows[i]/path/a` | `(struct:get (struct:get (array:get rows i) path) a)` |
| `rows[i]/path/a.gtz` | `(u32:gtz (struct:get (struct:get (array:get rows i) path) a))` |

A selected owned row can supply a shared view for an immediate length or
element read. Receiver evaluation precedes the index of its next access.
Use `(array.set index value)` or `(array:set array index value)` to
replace an element. Use the existing borrow and move forms when working
with its place.

## Where forms go

| Position | Rules and examples |
| --- | --- |
| Statement | Use declarations, assignments, control flow, or a call returning `void`. A value-returning call needs a value context. Use `(let ignored (call f ...))` to run a call and leave its result unused. |
| Value | Bind it, pass it as an exact-typed argument, use it as an operand, or return it. A value `if` needs two arms of the same type. |
| Place | A place denotes existing storage, such as `data`, a field of a place, or an eligible indexed slot. Assignment and borrowing require suitable places. Exclusive borrowing and replacement require writable storage. Move an existing owner through its live place. |
| Binding initializer | Bind a scoped borrow or a result that carries a loan so its lifetime has a name. `array:try-slice` uses a direct `let`. Bind a nullable native record call and its unwrap with immutable `let`. Bind a `worker:spawn` receipt directly to a local. A function can return a compatible view or borrowing result with a `(from parameter)` contract. |
| String value | Define `(let text "hello")` at module scope and use `(borrow-shared text)` for a shared byte-view argument. Literals also appear in string operands such as metadata, paths, and C names. `c_static_cstr` specifically requires a direct literal. Ordinary call arguments, local initializers, and borrow operands do not accept a bare string literal. |

### Array layouts

| Layout | Initial slots | Access and transfer |
| --- | --- | --- |
| Heap array of numeric values, native integer aliases, copyable Wove records, or supported copyable fixed arrays | Zero-initialized by `array:alloc`. | Load by value, borrow where a matching view is supported, and replace through writable storage. Read loops copy elements. Mutable loops give writable places. |
| Heap array of owned rows | Unfilled until storing a row returned by a call or explicitly moved into the slot. | Borrow or replace a populated row. Use `array:remove` to transfer it. Shared iteration lends rows. Consuming iteration takes ownership of each row. |
| Heap array of owning Wove records or owning fixed-array layouts | Unfilled until storing a fresh or moved element. | Borrow or replace through its slot. Remove to transfer an element. Owning fixed-array slots support indexed moves. Owning record slots cannot be copied or used as iteration items. |
| Inline fixed array `(array T extent)` | `array:new` initializes every slot. `array:repeat` fills copyable layouts. | Copy only copyable layouts. For owners, borrow or move from a live slot and replace through a writable place. Moving from a slot empties it without changing the extent. |

The compiler rejects incompatible element types, copying an owner, and
overlapping live loans. A checked index or range outside the array and a
read or transfer requiring an unfilled owner trap at runtime. Operations
such as `array:try-alloc`, `array:try-reserve`, and `array:try-slice` report
failure as an optional value or `bool`. See [Arrays, slices, and borrows](#arrays-slices-and-borrows).

### Optional values

| Optional kind | Construction and use |
| --- | --- |
| `(optional (owned-array T))` | Use `optional:none`, `optional:some`, a fallible allocation, or a call returning that exact type. `owner:is-null` tests absence. Move `optional:unwrap` to take the owner. |
| Shared array view | Bind the result of `array:try-slice`. Use `optional:is-none`, then borrow the exact view through `optional:unwrap`. |
| Shared native record view | Bind a nullable bridge result with its declared source loan. Use `optional:is-none`, then bind `optional:unwrap` with `let`. |

Unwrapping absence traps. A present empty array or view is distinct from
absence. See [Records and ownership](#records-and-ownership),
[Arrays, slices, and borrows](#arrays-slices-and-borrows), and [C interop](#c-interop).

## Modules, imports, and metadata

Select names from another Wove file explicitly. A relative path resolves
from the importing file.

```lisp
(use wove-file "./scanner.wove"
    (only scan (as scan_next next) (type Token) (value alphabet)))
```

A bare name selects a function or immutable value, preferring the
function if both use the same name. `(type (as Token ScanToken))` and
`(value (as alphabet digits))` rename explicit type and value selections.
An empty `(only)` visits the provider without binding a name. Aliases
retain the original declaration's identity and storage.

A missing Wove-file export is reported at the requested name with its
provider. `wovec cc --check` also reports each unused Wove-file selector
at its local name. A reference counts for the binding it resolves to in an
active declaration. A name that might be used by an uninstantiated generic
defers the diagnostic until the compiler can resolve the reference.
Ordinary builds accept unused selectors.

A metadata entry uses a colon-prefixed tag such as `(:doc "text")`.
Write each declared name immediately after its tag. This includes modules,
functions, named types, local and module bindings, C bridge members, and
generic parameters. An indexed `for` binder puts both names before its
metadata. Named declarations can attach metadata anywhere after the names,
including between payload operands or after the last one. Metadata does
not change the order of ordinary operands.

Fields, parameters, and enum variants use the name as the form head.
On forms without a fixed name slot, put the metadata prefix directly
after the head. A C bridge's prefix follows its provider and quoted header.

```lisp
(struct Block
    (generic (type T (:doc "Element type.")) (const N i32 (:doc "Width.")))
    (:doc "Store exactly N elements.")
    (fields (items (array T N))))
(let-mut cursor (:doc "Current position.") 0i32)
(for (let index item (:doc "Relative position and value."))
    (borrow-shared data) (body ...))
```

```lisp
(:expect (tests "examples/scan.wove") (issues "gh:owner/repo:42"))
```

The `:expect` groups are optional. Test paths are relative to `tests/`,
and issues can also use full URLs.

### Conditional selection

Use `(:pragma (cfg predicate))` on a module, declaration, or `(decls ...)`
group. Each `cfg` takes one predicate and all applied predicates must pass.

| Predicate | When it selects |
| --- | --- |
| `(os "linux")`, `(os "macos")` | The selected Clang target has that OS. |
| `(arch "aarch64")`, `(arch "x86_64")` | The target has that architecture. |
| `(os_min 260400)`, `(os_max 260400)` | The target deployment version satisfies the inclusive lower or upper bound. |
| `(flag name)` | The exact name is present in the effective definitions for this invocation. |
| `(not predicate)` | The predicate is false. |
| `(all predicate ...)`, `(any predicate ...)` | All or any of the enclosed predicates pass. Empty `all` is true and empty `any` is false. |
| `test` | The graph is selected in test mode. |

OS and architecture operands are strings. An unknown identifier spelling
matches no target. Deployment limits are unquoted nonnegative decimal
integers up to 2147483647. A target version is encoded as
`major * 10000 + minor * 100 + patch`, so 26.4 is `260400`.
A target without a deployment version matches neither bound.

The CLI option `--define NAME[=VALUE]` supplies a C preprocessor definition
to Clang.

```wove
(:pragma (cfg (all (os "macos") (arch "aarch64") (os_min 260400))))
```

Flag names use the same spelling as `--define` and are case-sensitive.
The selected profile and CLI overrides determine the effective list.
`--clear-defines` clears the list, and a definition such as `xyz=0` still
selects `(flag xyz)`. The entry and its imports share the same list in
`cc --check`, `cc`, and `bin`.

Save this as `cfg-example.wove`.

```wove
(module cfg_example
    (fn choose
        (:pragma (cfg (flag xyz)))
        (params) (returns i32) (body (return 42i32)))
    (fn choose
        (:pragma (cfg (not (flag xyz))))
        (params) (returns i32) (body (return 7i32)))
    (fn main (params (argv (shared-array (shared-array u8)))) (returns i32)
        (body (return (call choose)))))
```

Run `wovec bin cfg-example.wove --define xyz -o cfg-example`.
The compiled program exits with status 42. Omit `--define xyz` to build
the branch that exits with status 7.

### Inline tests

A test function uses `(:pragma (test))`, `(params)`, and `(returns void)`.
Ordinary builds exclude these functions and declarations marked `(cfg test)`.
In a compiler checkout, save this as `checks.wove`.

```wove
(module checks
    (fn allocation_smoke
        (:pragma (test))
        (params) (returns void)
        (body
            (let data (array:alloc u8 1i32))
            (let first (array:get data 0i32)))))
```

Build the graph probe and test runtime, then discover, emit, and run the tests.

```sh
make build/stage-2/source_scan build/stage-2/test/libwove_test.a
build/stage-2/source_scan --mode test --graph-tests 0 8192 65536 0 /checks.wove checks.wove
build/stage-2/source_scan --mode test --emit-graph 0 8192 65536 0 /checks.wove checks.wove > tests-output.txt
sed '1d' tests-output.txt > tests-output.c
clang -std=c11 -I runtime -I stage-2/test tests-output.c build/stage-2/test/libwove_test.a -o ./wove-tests
./wove-tests --list
./wove-tests
```

The probe takes an entry ID, scratch and output capacities, then one
`ID virtual-path disk-path` triple per module. The first emission line is
the probe's success record. Continue to the link step only after successful
emission. The executable runs each test in a separate process. Pass a
zero-based index, such as `./wove-tests 0`, to run one test. This workflow
uses the checkout's graph probe. Installed `wovec` exposes `cc` and `bin`.

## Literals

Booleans are `(bool true)` and `(bool false)`. Give integer values an exact
type with a suffix (`-3i32`, `1_000u32`, `0xabcd_ef00u64`, `0b1100_0011u8`)
or a type head (`(i32 -3)`). Place a separator between digits of the
selected radix. Signed hexadecimal and binary values put the minus before
the radix prefix and must fit the named type.

A single-quoted character such as `','` or `'\n'` is an `i32` byte value.
Use printable ASCII or an escape. The escapes are `\0`, `\a`, `\b`,
`\t`, `\n`, `\v`, `\f`, `\r`, `\'`, `\\`, and `\xNN` with two
hexadecimal digits. Use `(u8 '\n')` or `(int:convert u8 '\n')` to obtain
a `u8`.

Double-quoted strings accept JSON escapes and `\0` for one NUL byte.
Digits after that escape are literal. A single backtick delimits a raw,
possibly multiline string. Inside a raw string, double a backtick to
include it. Other characters are literal, and CRLF and CR become LF in
the decoded value.

## Integers and booleans

| Width | Signed | Unsigned |
| --- | --- | --- |
| 8 bits | `i8` | `u8` |
| 16 bits | `i16` | `u16` |
| 32 bits | `i32` | `u32` |
| 64 bits | `i64` | `u64` |
| 128 bits | `i128` | `u128` |

The 128-bit types use the native `__int128` and `unsigned __int128` ABI.
Wove checks `__SIZEOF_INT128__` for the selected Clang target and reports
an unavailable width at the Wove source location.

Stage 2 also supports the optional `i256` and `u256` value types with
C23 `_BitInt(256)`. These types support exact decimal, hexadecimal, and
binary literals, including full-width extrema, and use the corresponding
signed or unsigned C representation. When a checked graph uses either
type, Wove requires the selected Clang toolchain to compile and link the
wide-integer capability probe. For `bin`, the probe link includes the
selected `ldflags` and named `ldlibs`. The 256-bit types use exactly
32 bytes for both endian conversions.

Typed numeric operators use `type:operation`. In `(i32:add left right)`,
`i32` specifies the exact operands and result. The operators below are
available at every supported integer width.

| Operation | Words |
| --- | --- |
| Wrapping arithmetic | `add`, `sub`, `mul`, `inc`, `dec` |
| Checked arithmetic | `add-checked`, `sub-checked`, `mul-checked` |
| Division and remainder | `div`, `rem` |
| Recoverable arithmetic | `try_add`, `try_sub`, `try_mul`, `try_div`, `try_rem` |
| Comparisons | `eq`, `lt`, `le`, `gt`, `ge` |
| Compare with zero | `eqz`, `ltz`, `lez`, `gtz`, `gez` |
| Negated comparisons | Prefix any predicate with `not-`, as in `u32:not-eq` or `i32:not-ltz` |
| Bitwise operations | `and`, `or`, `xor`, `not` |
| Shifts and rotations | `shl`, `shr`, `rotl`, `rotr` |
| Bit counts | `clz`, `ctz`, `popcnt` |
| Range and checked conversion | `T:fits`, `T:from-S`, `S:to-T`, `int:convert` |
| Endian byte conversions | `to-le-bytes`, `to-be-bytes`, `from-le-bytes`, `from-be-bytes` |
| Boolean logic | `bool:and`, `bool:or`, `bool:not` |

- Integer arithmetic evaluates each written operand once, from left to right.
  Their types and the result type must match the type named in the tag.
  `(T:inc value)` and `(T:dec value)` add or subtract one with wrapping.
  They return the new value and leave the operand unchanged.
  Checked arithmetic traps if the mathematical result is outside that type's
  range, including unsigned subtraction below zero. The diagnostic points
  to the operation head.
- Comparisons return `bool` and evaluate each written operand once, from
  left to right. A zero predicate compares with zero of the selected type,
  including when the result is fixed by unsigned ordering. `int:eq` and
  `int:not-eq` also accept a selected native integer alias as their exact
  type. `bool:and` and `bool:or` short-circuit.
- Bitwise `and`, `or`, `xor`, and `not` take and produce the exact integer
  type named in the tag. `not` takes one operand. The other three take two.
  Operands are evaluated once, from left to right.
- A shift preserves the word type and takes an exact `i32` count. It evaluates
  the word and then the count, once each. Counts outside `[0, width)` trap
  at the full shift span. Left shifts keep the low bits of the declared width.
  Right shifts extend the sign for signed integers and fill with zeros for
  unsigned integers.
- `(T:rotl word count)` and `(T:rotr word count)` rotate an exact `T` word's
  bits left or right and return the same type. The word and an exact `i32`
  count are evaluated once in that order. Zero leaves the word unchanged.
  Counts outside `[0, width)` trap at the count operand's source span.
- `(T:clz word)`, `(T:ctz word)`, and `(T:popcnt word)` count leading
  zeros, trailing zeros, and set bits, respectively. Each evaluates one
  exact `T` operand and returns `i32`. Counts use the declared-width bit
  pattern, including the two's-complement bits of signed operands. For
  zero, `clz` and `ctz` return the width in bits and `popcnt` returns zero.
- Division truncates toward zero, and a nonzero remainder has the sign of
  the dividend. Both operations trap on zero divisors. Dividing a signed
  minimum by `-1` traps, and its remainder by `-1` is zero. Traps point to
  the full operation span.
- `(int:convert Type value)` converts a fitting integer, including native
  integer aliases, and traps on an out-of-range value. Both
  `(u8:from-u32 value)` and `(u32:to-u8 value)` require an exact `u32`
  operand. A `u32` binding can also use `value.to-u8` or `(value.to-u8)`.
  A chain such as `value.dec.to-u8` checks the conversion of the preceding
  operation's result.
- `(T:fits value)` evaluates the input once and returns whether the integer
  fits the built-in integer type `T`.
- `(T:try_add left right (borrow-mut place))` and the corresponding
  `try_sub`, `try_mul`, `try_div`, and `try_rem` forms evaluate exact
  `T` values left to right, then borrow the writable `T` place. They
  return `true` and store a representable result. Overflow or a zero
  divisor returns `false` and preserves the destination. Dividing a signed
  minimum by `-1` fails. Its remainder by `-1` succeeds with zero.
- Integer byte conversions use `T:to-le-bytes`, `T:to-be-bytes`,
  `T:from-le-bytes`, and `T:from-be-bytes`. They use fixed-width
  two's-complement encodings for signed types. Encoding produces a fixed byte
  array, and decoding requires a shared byte view of exactly that width.
  The 128-bit types use 16 bytes, and the 256-bit types use 32 bytes.

The [128-bit](stage-2/text/decimal_128.wove) and
[256-bit decimal writers](stage-2/text/decimal_256.wove) append exact signed
and unsigned values to a caller-supplied mutable byte view at an `i32`
offset. They return the next offset on success. A short view keeps the
prefix that fit and returns `-1`. An invalid initial offset returns `-1`
with the view intact. The writers append only decimal digits and the minus
sign for negative values. The longest 256-bit outputs use 78 bytes.

## Floating point

Wove uses native C `_Float16`, `float`, `double`, and `long double` for
`f16`, `f32`, `f64`, and `f80` in locals, function signatures, struct fields,
and C bridges. `f128` uses the Clang target's native binary128 type. Write a
typed decimal as `(f16 -2.5)` or `-2.5f16`. A decimal needs digits before the
point and in each written fraction or exponent. Clang rounds the original
digits at the written width and preserves a negative sign on zero.

Native `cc` and `bin` check the format using the selected Clang and its target
options when the checked program uses `f16`, `f80`, or `f128`. The `f80`
format requires a 64-bit `long double` significand and uses the target's
native C size and alignment. For `f128`, the compiler uses `long double`
with a 113-bit significand if available and otherwise uses Clang's
`__float128` extension. Decimal literals use the matching C suffix. On
unsupported targets the compiler reports a source diagnostic before emitting C.

A C bridge may declare `(type LongDouble (c-type "long double"))` to keep
the target's exact C type in macro values and function signatures. A Wove
alias keeps its defining identity through imports and copies. Its native
layout and calling convention follow Clang, including when `long double`
and `double` share a representation.

Use `(type Alias (:pragma (c_long_double)) (c-type "native_alias_t"))`
when the header gives the type a typedef name. Wove emits that name and
keeps the same nominal floating behavior as the intrinsic spelling.
When compiling the emitted C, Clang checks that the name denotes unqualified
`long double`, even on a target where `double` has the same size and precision. A bridge-local
import retains the defining header and its prerequisites.

A C23 bridge can declare `(type NativeNull (:pragma (c_nullptr_t))
(c-type "native_null_t"))` to use a header's exact null type in native
signatures. The alias retains its Wove identity and its C typedef spelling.
Values can pass by value or through the ordinary shared and mutable place
loans. Native record fields can use the same alias. Compiling the emitted C
checks the unqualified typedef against the type of C23's `nullptr` and checks
the selected function's native prototype. Use `c_optional` if the selected
header exposes the typedef only in C23 mode.

Use width-qualified `add`, `sub`, `mul`, `div`, and unary `neg` for native
floating arithmetic. The `eq`, `not-eq`, `lt`, `le`, `gt`, and `ge` operators
take two values of the named width and return `bool`. Eager operands evaluate
once from left to right.

Use `(f32:from-bits word)` and `(f32:to-bits value)` to copy the representation
between `f32` and `u32`. The matching `f16` and `f64` forms use `u16` and `u64`,
respectively. These operations retain signed zero and NaN payloads. For example, an STL coordinate read from
little-endian bytes can widen with `(f64:from-f32 (f32:from-bits word))`.

The same `<destination>:from-<source>` syntax handles checked numeric conversions
involving floats, with integer operands and results through 256 bits where
those types are available. Integer-to-float casts check finite limits at the
original integer width before rounding to the destination.
Floating-to-integer conversions truncate toward zero and
trap at the conversion span if the result cannot fit, including for NaN and
infinity. `f32:from-f64` keeps native rounding, subnormals, and nonfinite
values, and traps on finite values outside the binary32 range. Conversions
to `f16` round at binary16 precision, preserve signed zero and nonfinite
values, and trap on finite values outside `[-65504, 65504]`. Conversions
from `f80` and `f128` check the original value before rounding directly
to the destination format or truncating to an integer. Both formats
represent all signed and unsigned integers of up to 64 bits exactly.

## Values and storage

| Form | Meaning |
| --- | --- |
| `name` | Read a local, parameter, or visible immutable module binding. |
| `(call name args...)` | Call a visible function. Arguments evaluate left to right. |
| `(set name value)` | Replace a mutable local with a value of its exact type. |
| `(set (struct:get place field) value)` | Replace an exact field through a mutable Wove record local or reference, including along a nested field path. |
| `(struct:new Type (field value) ...)` | Construct a record from typed field values in written order. |
| `(struct:get value field)` | Read a field with its declared type. |
| `record/header/size` | Read or name a nested field using a [field path](#field-paths). |
| `(array:alloc T count)` | Allocate an owned buffer with an `i32` element count. The layout determines its initial slot state. |
| `(move buffer)` | Transfer ownership of a local buffer or hand a present native owner to a consuming C call. |
| `(owner:is-null file)` | Test whether a native owner holds a missing handle. |

A module-level `let` can hold an immutable scalar, a string, an embedded
file, or an inline table. A quoted string gives a `(shared-array u8)` view
whose length counts the decoded bytes. Declare an inline table with
`array:new` or `array:repeat`.
Its elements are exact scalar constants or constant constructors of a
named Wove record. `array:get` can read the table directly.

Stage 2 evaluates exact `i32` arithmetic in immutable module initializers,
inline table elements, and fixed-array extents. Expressions can use
`i32` literals, `name` references to immutable `i32` module bindings
(including selected imports), and `i32:add`, `i32:sub`, `i32:mul`,
`i32:add-checked`, `i32:sub-checked`, `i32:mul-checked`, `i32:inc`,
`i32:dec`, `i32:div`, and `i32:rem`. Bindings can refer forward to other
constants. The compiler rejects cycles, overflow in checked arithmetic, zero divisors, and
division of the signed minimum by −1. Plain arithmetic wraps and signed
division truncates toward zero. A folded value retains type `i32`.

```lisp
(let BLOCK_SIZE 32768i32)
(let PAYLOAD_SIZE
    (i32:add BLOCK_SIZE (i32:div (i32:add BLOCK_SIZE 127i32) 128i32)))
```

### Function values

Use an inline `(fn-type (params T...) (returns R))` on a Wove parameter.
The signature compares exact types in order. Parameter names on the
defining function have no effect.

```lisp
(fn increment (params (value i32)) (returns i32)
    (body (return (i32:inc value))))

(fn apply (params (f (fn-type (params i32) (returns i32))) (value i32))
    (returns i32)
    (body (return (call f value))))

(fn example (params) (returns i32)
    (body (return (call apply (fn-ref increment) 41i32))))
```

`(fn-ref name)` takes a concrete Wove function visible in the current
module, including a selected import. Function values are copyable. Bind
one with `let` or `let-mut`, or pass it to another Wove function with the
same signature.

In `(call f args...)`, Wove checks the innermost binding first, then outer
bindings and parameters, then module bindings and selected value imports.
A callable binding supplies its exact signature. A non-callable binding
is an error at `f`, even when a function has that name. If there is no
visible binding, Wove looks for a named function. A local comes into
scope after its initializer, and `(fn-ref name)` selects the named
function explicitly. The explicit `(call (specialize name ...) args...)`
form selects a checked generic function instance.

A call can also take an expression of a supported callable type. Use
`(call (fn-ref increment) 41i32)` to call a function reference directly,
or use a conditional to select the callable.

```lisp
(call (if condition
    (then (fn-ref increment))
    (else (fn-ref decrement))) 41i32)
```

The call evaluates and captures the target once before evaluating each
argument from left to right. A conditional target evaluates only its
selected arm. The checked signature supplies the argument and result
types. A call with a `void` result uses the standalone call statement.

Stage 2 supports built-in scalar parameters and scalar or `void`
results in these signatures.

Use a module type name to reuse the same signature in multiple declarations.

```lisp
(type UnaryI32 (fn-type (params i32) (returns i32)))

(fn forward (params (operation UnaryI32) (value i32)) (returns i32)
    (body (return (call apply operation value))))
```

`UnaryI32` belongs to the module's type namespace. Select it from another
module with `(type UnaryI32)` in an import's `only` list. An alias is
transparent, so values can pass between alias-typed and inline parameters
with the same signature.

### Generics

Records and functions can declare explicit type parameters and constant
parameters of type `i32`, `bool`, or a fieldless enum.

```lisp
(struct Block
    (generic (type T) (const N i32))
    (fields (items (array T N))))

(struct:new (specialize Block u8 4i32)
    (items (array:new (array u8 4) 1u8 2u8 3u8 4u8)))
```

In a record template, a type parameter can name a field or fixed array
element. Record type arguments include built-in types, named Wove types,
and explicit `(owned-array ...)` types. Owner descriptors can be nested
over a supported built-in or named Wove element.
A field or fixed array element that resolves to an owning type gives the
instance the usual explicit move, borrow, and recursive cleanup rules. An
`i32` constant parameter can set an extent at any fixed array layer.
Apply the template explicitly in type positions and as the first operand of
`struct:new`. Each argument must match its declared kind. A specialization
is identified by its defining record and normalized arguments. Different
arguments define distinct types even when their layouts match.

Functions can also have explicit generic parameters. Place the
`generic` list before the ordinary signature fields and specialize the
function at its call site.

```lisp
(fn last (generic (const Width i32))
    (params (bytes (array u8 Width)))
    (returns u8)
    (body (return (array:get bytes (i32:sub Width 1i32)))))

(call (specialize last 4i32) (array:new (array u8 4) 1u8 2u8 3u8 4u8))
```

A type parameter supplies the exact types in the concrete signature and
body. An `i32` constant parameter can size an array, supply a nested
specialization argument, or be read by name. A `(const Enabled bool)`
parameter accepts `(bool true)` or `(bool false)`. A function can read it
with `Enabled` or forward it as an argument to another
specialization.

```lisp
(enum Mode (variants (Fast) (Safe)))

(struct State (generic (const M Mode)) (fields (cursor i32)))

(fn choose (generic (const M Mode)) (params) (returns Mode)
    (body (return M)))

(call (specialize choose (enum:new Mode Fast)))
```

An enum constant parameter resolves its declared type in the template's
defining module. Its argument must name a variant of that exact enum, and
every variant in the enum must be fieldless. A function can read the value
with `M` or pass `M` directly to another specialization.
Equal arguments to the same defining declaration share one specialization,
including when different import aliases name the same enum. Different
variants distinguish nominal record types even when their fields match.

A function template can also declare a compile-time operation with
`(fn Before)`. Supply the bare name of a concrete Wove function in the
specialization. The instantiated body checks a direct call against that
function's exact parameter and result types.

```lisp
(fn choose (generic (type T) (fn Before))
    (params (left T) (right T)) (returns T)
    (body
        (return (if (call Before right left)
            (then right)
            (else left)))))

(call (specialize choose Row before) first second)
```

An enclosing template can forward `Before` as a bare specialization
argument, for example `(specialize choose T Before)`. Aliases of the
same defining function share an instance. Different functions select
distinct instances even when their signatures match. An operation can
be called or forwarded and has no runtime parameter or callable value.

### Records and ownership

A struct defines a nominal type. Copyable fields can hold scalars,
fixed arrays, and other records. `struct:new` supplies each field once.
Fields evaluate in the written order and must match their declared types.

Use `record/header/size` to read the `size` field. If the record is
writable, `(set record/header/size 42i32)` replaces the field.
See [Field paths](#field-paths) for the equivalent `struct:get` forms.

Use `:invariant` on record fields to declare predicates for `wovec cc --check`.

```wove
(struct Sample
    (fields
        (score (:invariant (min-val -2i32) (max-val (i32 42))) i32)
        (bytes (:invariant (max-len 64i32) (format utf8)) (shared-array u8))))
```

`cc --check` validates supported bounds on concrete record fields, including
fields with no observed writes. `min-val` and `max-val` require one
representable integer literal of the field's exact type (up to 128 bits).
`min-len` and `max-len` require one nonnegative `i32` literal on an
array field. A malformed bound points to its operand or, for missing or
extra operands, to the complete predicate.

For field initializers and assignments, the checker uses exact integer
literals and immutable module bindings backed by integer literals,
including selected imports. It also reuses evaluated `i32` module
constants and exact lengths from the checked program. Field writes can
use the same `i32` arithmetic operations as module constants when their
checked operands have exact values. Plain arithmetic wraps. Runtime
operands and expressions whose arithmetic would trap are unchecked.
Check mode reports independent proved violations at the original value
spans in the checked graph.

`(format utf8)` checks complete, known byte sequences. The checker can
read fixed `u8` array literals and repeats, decoded module strings, and
embedded bytes from immutable module bindings.

Allocating a copyable struct also checks its zero-initialized fields,
including fields of nested structs and elements of inline arrays. The
same check applies to copyable struct elements of `array:alloc` and
`array:try-alloc` with a known positive count. A proved violation points
to the allocation expression. An unknown count leaves the affected
predicates unchecked. Empty arrays and unfilled owning slots have no
initialized element fields to check.

A successful check with record or field predicates writes one JSON line
to stdout. The `invariants` object contains the `verified` and
`unchecked` totals and a `constraints` array with one entry per
predicate in graph file order and source order within each file.
Each entry has a `status` and a `constraint` source location. When
there is a value site, `value` gives a representative field value or
allocation location for that status. An unchecked entry uses the first
unproved site the checker encounters. A verified entry uses the first
proved site. Locations use the diagnostic format with a file path and
half-open, file-relative byte offsets.

A predicate counts as verified if the checker proves it at every field
initialization or assignment it examines and finds at least one. Unproved
values, unknown predicates and format names, bounds on unsupported field
types, and type-level predicates count as unchecked. Diagnostics use
stderr, and ordinary builds treat the metadata as informational.

`(shared-ref Type)` and `(mut-ref Type)` form record parameter types.
Use `borrow-shared` or `borrow-mut` on a named record place to lend it for a call.
A `(mut-ref T)` parameter can also borrow a writable place of an exact
built-in scalar type. In the callee, `name` reads the scalar and
`(set name value)` updates the caller's storage.

A function with `(returns void)` can use `(return)` or finish its body.
A value-returning function must return its declared type on every path.
`let` creates a binding and `let-mut` makes it writable.

A struct field can hold any supported `owned-array` type, including a
numeric array, an array of Wove records, or nested owned arrays.
Borrow a field through its original place with `borrow-shared` or
`borrow-mut`. The view keeps the field's exact element type at each level,
and an exclusive borrow requires a writable record place.

A struct can own another struct as a field in a finite by-value layout.
Ownership propagates through every enclosing struct. A borrow such as
`(borrow-shared grid/header/cells)` lends the original nested field.

Move a whole local record with `(move grid)` or an owning field
with `(move grid/cells)`. A move can take a nested
struct or a leaf array. Sibling fields stay available. Moving or borrowing
an entire struct requires all its owning fields to be present.

A mutable local owner or a writable owning field can be replaced with
`set`, for example `(set output (move scratch))`.
The replacement must be a fresh or explicitly moved owner of the exact
type. Its expression evaluates once before the previous value is dropped
and the replacement is installed. A live overlapping borrow prevents
replacement. Assigning to a moved slot fills it without dropping a value.
Every path that reaches a subsequent use must have a live value there.

An ordinary Wove function can return `(optional (owned-array T))`.
Use `(optional:none (owned-array u8))` for absence and
`(optional:some value)` for a fresh or explicitly moved array owner.
A present empty array is distinct from absence. Forward an optional
by returning a call or explicitly moving a local optional. Use
`(owner:is-null result)` to check presence and
`(move (optional:unwrap result))` to extract the original owner.
Unwrapping an absent value traps. Scope cleanup drops any payload
that remains owned by the optional.

An optional array of a native integer alias keeps the alias's defining
type through allocation, absent construction, and forwarding. Local
renames of the same imported type share that identity.

On scope exit, remaining owners drop in reverse declaration order.
A struct drops its remaining owning fields in reverse field order,
including owners inside nested structs and arrays. A return evaluates
its result before cleanup.

An `(embed "./payload.bin")` initializer can bind an immutable local or
module value. Like a string, it has type `(shared-array u8)` and borrows
static read-only storage. The compiler reads the path relative to the
defining module and keeps every byte, including zero bytes and trailing
newlines. Evaluating the binding does not allocate or copy the payload.
To obtain writable or owned bytes, allocate a buffer and copy the view
into it with `array:try-copy-from`.

## Control flow

Statement `(if condition (then ...) (else ...))` takes a `bool` and runs
only the chosen block. Omit `else` to fall through on false.
`(while condition (body ...))` checks a `bool` before each iteration and
starts a fresh body scope each time.

A value `(if condition (then value) (else value))` requires one
expression of the same exact type in each arm. It evaluates only the
chosen expression. An arm can produce a fresh owner or move an existing one.

| Iteration | Form |
| --- | --- |
| Half-open range | `(for (let i) (range start end) (body ...))` |
| Read array elements | `(for (let item) (borrow-shared data) (body ...))` |
| Write array elements | `(for (let item) (borrow-mut data) (body ...))` |
| Consume an owned array | `(for (let item) (move data) (body ...))` |

Range bounds have the same type, `i32` or `u64`. They evaluate once, from
left to right. An array loop can use `(let index item)` for a zero-based
`i32` index relative to its view. Shared iteration copies copyable elements.
When iterating an array of owned rows with `borrow-shared`, the item is a
shared view of the current populated row with its exact element type.
It lasts through the iteration body, and the loop holds its parent loan
until exit. An unfilled row traps when visited. Mutable iteration gives a
writable place for copyable elements. Consuming iteration takes ownership of
the array. For a scalar array such as `(owned-array i32)`, the item binding
receives the element value. For an array of owned rows, the binding takes
ownership of the current row.

`(break)` and `(continue)` act on the innermost loop. They release owners
in the scopes they leave. Exiting consuming iteration also releases any
unvisited rows.

## Enums

Use `(enum Status (variants (Ok) (IoError) (Invalid)))` to
declare a nominal, copyable type. Use `Status:Ok`, `(Status:Ok)`, or
`(Status.new Ok)` to construct the `Ok` variant. The canonical spelling is
`(enum:new Status Ok)`. Both qualified spellings resolve `Status` in the
type namespace, including imported type aliases.
`(match value (case Ok statements...) ...)`
evaluates its subject once and runs only the selected case in its own
scope. Cover all enum variants or use a final `(case _ ...)` for
uncovered variants. In an enum that declares a variant named `_`, that
spelling continues to select the declared variant.

A variant can carry one value. Declare it as `(Push i64)`, build it
with `(Instruction:Push value)`, `(Instruction.new Push value)`, or
`(enum:new Instruction Push value)`, and match it with
`(case Push (let word) statements...)`. The payload must have the
variant's exact declared type. The immutable binding is scoped to that arm.
A copyable payload is copied into its binding. Use `(let _)` to discard it.
An arm-leading `(let name value)` is a declaration in the arm body.

Use `(enum:alloc Status)`, `Status.alloc`, or `(Status.alloc)` for a
copyable enum's default value. It starts at the first declared variant,
with a zeroed payload if that variant has one. `array:alloc` uses the
same default for each element.

An enum with an owning variant is an owner. A statement match can consume
a fresh enum or an explicit `(move name)`. The selected arm owns
the payload and drops it on exit unless it moves again. A discard or
wildcard also releases any active owner at arm exit.

A built-in integer match uses literal patterns and requires a final
`(case _ ...)`. Bare decimal, hexadecimal, and binary patterns take the subject's
type. An explicit type, as in `1u32` or `(u32 1)`, must agree exactly
with the subject. Duplicate integer values are errors across spellings.

In a value match, each case provides one expression of the same exact
copyable type after its pattern and any payload binding. The selected
expression supplies the result.

## Arrays, slices, and borrows

| Form | Meaning |
| --- | --- |
| `(owned-array T)` | Own the backing allocation. |
| `(shared-array T)` | Borrow read access to an array view. |
| `(mut-array T)` | Borrow exclusive write access to an array view. |
| `(array:len data)` | Count the elements in a live owner, fixed array, or received view as `i32`. |
| `(array:get data index)` | Read an element or name its place in a borrow, move, or nested update. |
| `(array:set data index value)` | Write an exact element value through a mutable view or into writable array storage. |
| `(borrow-shared data)` | Lend read access to the whole array for a call. |
| `(borrow-mut data)` | Lend exclusive write access to the whole array for a call. |
| `(borrow-shared (array:range data start end))` | Lend a half-open range of a named owner or view. |
| `(borrow-mut (array:range data start end))` | Lend a half-open range from a mutable owner or exclusive view. |

Indexes and range endpoints are exact `i32` values. The compiler checks
`0 <= start <= end <= length` for a range. The view counts and indexes
elements relative to its own bounds. Equal endpoints give an empty view.
A call loan lasts through later arguments and the call.

An ordinary Stage 2 function can receive `(shared-array (shared-array u8))`
as a read-only view of byte rows. Use `array:len` to count the rows, and
`array:get` with a checked `i32` index to select a shared byte view.
Bind the selected row with `let` or lend it to a byte-view parameter with
`(borrow-shared (array:get rows index))`. A returned row needs a
`(from rows)` contract naming the outer view it came from. An in-bounds
row may have zero bytes.

Growable arrays can use a named owner, a field of a named place, or an
indexed owning row as their receiver. Mutation requires writable storage
with no overlapping live loan.

| Form | Meaning |
| --- | --- |
| `(array:capacity data)` | Read the reserved element count as `i32`. |
| `(array:push data value)` | Append one value of the exact element type, growing as needed. |
| `(array:remove data index)` | Return the element at an `i32` index and shift later elements left. |
| `(array:truncate data length)` | Keep the first `length` live elements, with no capacity change. |
| `(array:reserve data capacity)` | Ensure room for the requested `i32` capacity, trapping on failure. |
| `(array:try-reserve data capacity)` | Return `false` for an invalid capacity or allocation failure, preserving the array. |
| `(array:try-alloc T length)` | Allocate a zeroed heap array with a supported element layout. Return an optional owner. |
| `(array:try-extend data (borrow-shared source))` | Append an exact shared view of copyable elements. Return `bool`. |
| `(array:try-push data Outcome value)` | Append an exact element or return it in the rejection variant of `Outcome`. |

Push captures its value before changing storage, so it can append a
copy of a live element from the same array. Reserving capacity leaves
the logical length unchanged. Removal and truncation use the logical
length for bounds and retain the reserved storage.

`array:try-alloc` takes an exact `i32` length. It accepts `bool`, supported
built-in integer and floating types, native integer aliases, and supported
copyable struct, enum, native-record, and fixed-array layouts. An unsupported
element type, such as `(owned-array u8)`, is a compile error. A negative length,
size overflow, or allocation failure returns absence. Zero length returns a
present empty array when allocation succeeds.

`array:try-extend` takes a nonoverlapping shared view. An empty view
succeeds without allocating. Both recoverable append operations
preserve the receiver's length, capacity, and live elements on failure.
`array:try-push` takes a closed two-variant enum with one unit variant
for success and one variant whose payload is the exact element type.
Either declaration order works. An explicitly moved input belongs
to the array on success and to the rejection variant on failure.

An array of owned rows accepts
`(array:push rows (move row))`. A successful push
transfers the original owner to the vector. Removing a populated
row transfers it to the result, and removing an unfilled slot traps.
Truncation drops the owners in the removed suffix immediately.

`(array:push (array:get batches index) (move row))`
appends to a populated batch. An indexed receiver is checked before later
operands run, and each index evaluates once. The outer slot keeps the row
owner as its storage grows. Selecting an unfilled slot traps.

`array:alloc` supports built-in scalar elements, Wove records, and nested
owners. Both `array:alloc` and `array:try-alloc` initialize `bool` elements
to `false`. Boolean arrays and their shared or mutable views preserve the
exact `bool` element type when indexing, storing, or iterating.

`(array:alloc (owned-array Digest) count)` creates an
`(owned-array (owned-array Digest))` with unfilled row slots. Fill a slot
with `array:set` and a row returned by a call or transferred with `move`.
Bind an allocation before moving it into the slot. Replacing a slot drops
its previous row. Use
`(borrow-shared (array:get rows index))` to read a populated row
through its exact shared view.

An owned array can store owning Wove structs with no borrowed fields.
`(array:alloc Entry count)` starts with unfilled slots. Use `array:set`
or `array:push` with a fresh `Entry` or an explicit `(move entry)`.
Replacing a populated slot drops its old record. Removing a populated
slot transfers its record out and shifts later slots. Truncation and
array cleanup release the owning fields of each remaining populated slot.

Use `(borrow-shared (array:get entries index))` for a
`(shared-ref Entry)` call parameter or `borrow-mut` for a `(mut-ref Entry)`
parameter when the original array view is writable. Borrowing or removing
an unfilled slot traps. Indexed loans keep the source array live for the
call. An owning slot cannot be loaded by value or bound as an array
iteration item.

An owned array can also hold an owning fixed-array layout directly, as in
`(array:alloc (array (owned-array i32) 2) 3i32)`. Each heap slot starts
unfilled. Store or push an exact fresh value or an explicitly moved owner
to fill it. A nested subscript selects the original fixed slots for
borrowing or replacement. A mutable heap owner can move out an element
without changing its length, leaving that slot unfilled. Removing a live
element transfers its ownership and shifts the following slots.

The fixed element's exact leaf type and every extent are checked. An
indexed loan keeps the underlying heap storage stable. Growth preserves
the occupied slots and all nested live flags. Replacing, truncating, or
dropping a slot releases its remaining owners, including after a partial
move.

Fixed arrays keep their elements inline. Use
`(array T extent)` for a builtin scalar, a native integer alias, a Wove
record, an owned array, or another fixed array. Each extent is a nonnegative
decimal, an immutable module integer, or a constant `i32` expression.
`(array (array i32 3) 2)` holds two rows of three `i32` values. The type
includes the leaf type and every extent.
A fixed array of copyable elements copies by value.

- `(array:new (array u8 2) (u8 17) (u8 25))` lists the elements.
- `(array:repeat (array u8 128) (u8 0))` evaluates one value and fills the array.
- `(array:get value index)` reads an element.
- `(array:set data index value)` writes into a mutable local array.
- `(array:set (struct:get state block) index value)` writes into
  an inline array field of a writable record.
- `(array:set (array:get grid row) column value)` updates the
  selected row in the original writable grid. In a value expression,
  `(array:get grid row)` returns a copy when the row is copyable.

A fixed array that contains owners is itself an owner, including through
nested fixed arrays and record fields. Initialize each slot with a fresh
owner or an explicit `move` in `array:new`. Copying an owning element or
using `array:repeat` with an owning layout is a compile-time error.

Use `(borrow-shared (array:get rows index))` to lend an owned array
element as a view. Use `borrow-mut` for a mutable view. An owning record
element lends its exact `shared-ref` or `mut-ref` type. Dynamic indices into
the same fixed array are treated as potentially overlapping for loan checks.

Use `(move (array:get rows index))` to transfer an element from a
mutable local owner. The slot becomes empty and the array keeps its extent.
An attempt to borrow or transfer an empty slot traps at the indexed expression.
`array:set` fills an empty slot or drops a live owner before installing its
replacement. Cleanup releases the remaining live slots in reverse index order.

A fixed integer array, including one stored in a record field, can lend a
matching `shared-array` or `mut-array` view. Sibling field paths can lend
independently. A whole-record loan overlaps all of its fields. To borrow a
range from a fixed array, first bind a view of the whole array.

`(let view (borrow-shared data))` binds a view for the enclosing
block. A shared loan permits source reads. An exclusive loan also excludes
reads through the source. Mutable views can write their underlying elements.
Reborrows follow the same rules for their immediate parent view.

A Wove function can return an array view or a non-owning scoped record
with shared byte fields. Write `(returns (shared-array u8) (from bytes))` for a shared view or
`(returns Cursor (from bytes))` for a record. Each returned borrow must trace
back to the named array parameter. A mutable result requires a mutable
parameter. For example:

```wove
(struct Cursor (fields (bytes (shared-array u8)) (at i32)))
(fn start_cursor
  (params (bytes (shared-array u8)))
  (returns Cursor (from bytes))
  (body
    (return (struct:new Cursor
      (bytes (borrow-shared bytes)) (at 0i32)))))
```

Bind a borrowing call with `let`, or use `let-mut` to update a scoped record's
ordinary fields. The selected argument's loan, including its access mode,
lasts until the binding's block ends. Other arguments keep their usual
call-scoped loans. A direct return can forward a borrowing call when its
exact result type and originating argument satisfy the enclosing function's
contract. The compiler rejects views of storage owned by the callee and
views derived from a different parameter.

A parameter can require an exact count, as in `(shared-array u8 4)`. An
argument whose length is unknown at compile time is checked before later
arguments run. The usual range bounds still apply.

Use `(array:try-copy-from (borrow-mut destination) (borrow-shared source))`
to copy a byte or numeric view into the prefix of an existing writable
view. The element types must match exactly. Fixed arrays, owned arrays,
and subranges use the ordinary borrowing and bounds rules.

The operation evaluates both borrows once in written order. The views
must be disjoint, and the destination loan remains live while the source
and its endpoints are evaluated. The operation returns `true` for an empty
source or after copying all source elements. It returns `false` if the
source is longer than the destination and leaves every destination element
intact. A successful shorter copy preserves the destination's length and
tail.

Use `(array:try-slice (borrow-shared source) offset extent)` to bind a
fallible exact-length shared view with `let`. The offset is an `i32`
evaluated once after capturing the source. The extent uses the same
nonnegative compile-time spelling as an exact array parameter. A negative
offset, an offset past the end, or insufficient remaining elements yields
absence. A zero extent at the end yields a present empty view.

```wove
(let word (array:try-slice (borrow-shared data) offset 4))
(if (optional:is-none word) (then (return 0u32)))
(return (u32:from-le-bytes (borrow-shared (optional:unwrap word))))
```

`optional:unwrap` checks presence at its source span and preserves the exact
extent. Its shared borrow can initialize a regular view or satisfy an exact
shared parameter. The optional binding holds the source's shared loan until
the end of its block, including when it is absent. A function with an explicit
source contract can return the unwrapped view when it borrows that parameter.

Return a fresh owner from a call or transfer an existing owner with
`(return (move buffer))`. A move ends the original binding's
ownership. Completed call borrows allow a move.

A Wove parameter such as `(params (job (owned-array u8)))` takes ownership
of an array of the exact element type. Pass a fresh owner or move a named
owner explicitly with `(move input)`. The callee owns the incoming
array for its function body and releases it at exit unless it transfers
ownership again.

An ordinary Wove function can also take a struct with owning fields and no
borrowed fields, or a fixed array of owning elements. A struct parameter
can name an explicit record specialization. A fixed parameter such as
`(params (rows (array (owned-array i32) 2)))` keeps its exact element type
and extent at every level.

Pass a fresh value or transfer a complete owner with `(move rows)`.
A live overlapping loan prevents the move. For an argument with inline
owning array slots, Wove checks occupancy before evaluating later
arguments. This applies to fixed arrays and to fixed arrays nested in
structs. A vacant slot traps at the argument's source span. After a
successful move the caller's original value is unavailable. The callee
drops every field or slot it still owns at exit and can forward owners to
another ordinary Wove call by explicit move.

## Joined workers

`(worker:spawn-join widen (move input))` calls the named Wove
function `widen` on a fresh thread and waits for its result. The handler
takes and returns one owned array or named Wove struct. The job and
result can have different types. A copyable struct is copied into the
job, so the caller can keep using its original value. Pass an existing
owning struct or array with `move`, just as for an ordinary Wove call.
Borrowed or native values, including fields nested in a job or result,
cannot cross the worker boundary.

After a successful join, the caller receives the exact declared result.
A launch failure releases the transferred job, including all its nested
owners. Thread creation and join failures report the source span of the
worker expression. When linking emitted C directly on a POSIX host,
pass `-pthread`.

## Submitted workers

`worker:spawn` starts the same kind of named handler on a fresh thread and
returns a receipt without waiting. Bind it directly to a local. The caller
can start other jobs or do work before it joins.

```lisp
(let first (worker:spawn widen (move first_job)))
(let second (worker:spawn widen (move second_job)))
(let second_result (worker:join second))
(let first_result (worker:join first))
```

`worker:join` consumes the receipt and returns the exact array or struct
type declared by the handler. Use `move` to give a receipt to another local.
Exiting its scope, including by early return, joins a live receipt and drops
the unclaimed result, including all its nested owners. Launch failures and
failures during implicit cleanup report the submission span. An explicit join failure reports its join span.
C code reached by multiple workers is responsible for synchronizing its shared
state.

## Worker receipt queues

`(worker:receipt-queue digest_batch)` creates an empty local queue for
receipts with the exact declared result type of `digest_batch`. It starts
no worker. A queue can mix receipts from different handlers or job types
when their results have the same type. Use a mutable binding to enqueue and
move each receipt explicitly.

```lisp
(let-mut pending (worker:receipt-queue digest_batch))
(let receipt (worker:spawn digest_batch (move batch)))
(worker:push pending (move receipt))
(let results (worker:join-all pending))
```

`(worker:len pending)` returns the number of queued receipts as an
`i32`, including receipts whose workers have finished. An immutable queue
binding can be read for its length.

`(worker:pop-front pending)` removes the oldest receipt from a
mutable queue and directly initializes a new local. The receipt keeps the
queue's exact result type and can be joined or moved like any other receipt.
The queue retains its remaining receipts in enqueue order. Removing from an
empty queue traps at the removal span.

```lisp
(let oldest (worker:pop-front pending))
(let result (worker:join oldest))
```

`worker:join-all` consumes the queue and returns one owned result per
receipt in enqueue order, even when workers finish in a different order.
For a handler returning `(owned-array Digest)`, collection returns
`(owned-array (owned-array Digest))`. For a handler returning the named
struct `Encoded`, it returns `(owned-array Encoded)`. Ownership of any
fields in those records passes to the result array. An empty queue returns
an empty array of the same type. Moving a queue to a new local transfers
its pending receipts.

Exiting a queue's scope, including by early return, joins all uncollected
receipts and drops their results. If collection fails, the runtime
releases the collected results and retires the remaining receipts before
reporting the join span. An implicit cleanup failure reports the failing
worker's original submission span.

## Fallible worker launch

`(worker:try-spawn handler pending Launch job)` evaluates the job
once while holding the mutable receipt queue exclusively. The queue must
accept the handler's exact declared result type. As with `array:try-push`,
the outcome is a caller-declared enum with one unit variant and one variant
carrying the exact job type. Either declaration order is valid. The job
type must be supported as an enum payload.

```lisp
(enum Launch (variants (Started) (Rejected Job)))
(let-mut pending (worker:receipt-queue render))
(match (worker:try-spawn render pending Launch (move job))
  (case Started (return (worker:join-all pending)))
  (case Rejected (let original) (return (call finish_locally (move original)))))
```

Success appends a receipt and transfers the job to the new worker. If
queue growth, launch allocation, or thread creation fails, the rejection
variant receives the original job and pending receipts stay in order.
This form covers startup failures. Collection still reports failures
from a worker that started.

## Bounded worker pools

`(worker:open-pool threads capacity)` takes two positive `i32` values.
The pool starts a fixed number of reusable threads. Its capacity counts jobs
waiting to start and reserved slots together. Running jobs free their waiting
slots. A failed open produces an empty owner.

`(worker:try-reserve pool)` attempts to claim one slot without waiting.
`(worker:reserve-wait pool)` can wait for a queued job to start. It
returns an empty permit when admission is closed or all capacity is held by
unused permits. Test a pool or permit for an empty owner with `owner:is-null`.

```lisp
(let pool (worker:open-pool 4i32 8i32))
(let permit (worker:reserve-wait pool))
(if (owner:is-null permit)
    (then (return 1i32)))
(let receipt (worker:spawn-on digest_batch (move permit) (move batch)))
(let results (worker:join receipt))
```

Open, reserve, and submit directly into local bindings. Reserving leaves the
job with its caller. Submission moves and validates the permit before evaluating
the job. It accepts the same exact owned-array and named Wove struct inputs and
results as `worker:spawn`. Copyable jobs are passed by value. An existing owning
job requires an explicit move. If transport or receipt allocation fails before
admission, submission drops the transferred job, releases the permit, and reports
a runtime error at the submission span.

Join a pooled receipt directly or move it into a matching receipt queue. Pooled
and dedicated receipts can share a queue when their exact result types match.
Leaving the scope of an unused permit releases its slot.

`(worker:try-close pool)` drains accepted jobs and joins the threads.
It returns false while any permit is outstanding and leaves admission open.
Leaving the scope of the pool closes admission. Existing permits can still
submit or release their slots, and resolving the last permit then drains
the pool. Receipts can be collected after either kind of closure.

## C interop

Use a C header's bundled declarations in `stage-2/llvm-libc/` or provide
Wove signatures in `(bridge c-header "<header.h>" ...)`. A project header
can use a quoted path such as `"./project.h"`. Select functions, types, or
values explicitly, just as with a Wove module.

```lisp
(bridge c-header "<stdlib.h>"
    (fn absolute (params (value i32)) (returns i32) (c-name "abs")))
(use c-header "<stdlib.h>" (only absolute))
```

A bridge function has `params` and `returns` with no body. `c-name`
overrides the native symbol. Arguments are checked against the Wove
signature and evaluated once from left to right. The C header verifies
the native signature. A project bridge adds to a bundled header and can
override an individual name. `(:pragma (bridge_replace))` selects only
the project declarations. `(:pragma (c_optional))` checks that a selected
function, object-like macro, or native record is available with the target
header and build settings. Use `(const FEATURE_FLAG (:pragma (c_optional)) i32)` for an
integer constant, or `(let LIMIT (:pragma (c_optional) (c_macro)) f32)`
for a read-only scalar expression. The selected value keeps its declared
Wove type and reads the expression from the live C header. Optional macro
probes use the selected header, its declared native header prerequisites,
and the effective build flags. An optional native record uses the same
marker on the bridge `struct` form, for example
`(struct Ftw (:pragma (c_optional)) (c-type "struct FTW") (fields (base i32) (level i32)))`.
The probe requires a complete definition in the selected header or its
include subtree. It recognizes file-scope `struct` and `union` tags,
including tags defined inside a record, and follows record typedefs across
redeclarations. An unavailable definition is reported at the type selector.

Numbered native builds reuse checked C declarations when the selected Clang
sees matching preprocessing and declaration identities in each unit.
Ordinary fixed-parameter and object-like scalar macros may replay when
Clang sees matching definitions and header expansions. Their replacement
tokens can use numeric literals, scalar punctuation, formal parameters, and names
with single numeric replacements. The final macro table after implicit
includes must still establish the replacement and its numeric operands at
generated use sites. Definitions from compiler options and implicit headers
need the same proof. Macro resets also require matching ordered changes.
Unproved pragma effects and compiler builtin resets use serial C. The ordinary replacement
proof also falls back for stringification and replacements that can depend
on the generated file or line. A header may paste a literal namespace with
one identifier argument, as in `FEATURE(name) FEATURE_ ## name`. Clang
must observe direct header calls, numeric definitions for each synthesized
name, and matching expanded headers in every unit. Deferred uses and other
token-pasting forms keep the serial path. A wrapper that forwards one
identifier argument to a Clang feature test such as `__has_attribute`,
`__has_builtin`, or `__has_extension` can also replay. The selected Clang
must report the same numeric result for each observed header operand in
the serial and numbered contexts. Changes in macro history, header
identity, or the resulting declarations still prevent replay.
Header declaration macros can wrap `nothrow`, `cold`, `leaf`, and `overloadable` attributes
through `__attribute__`. The replay also accepts one unchanged declaration
operand and an optional object-like leaf fragment. Clang compares the
expanded declarations and their resolved signatures, symbols, and
attributes in every unit. Deferred uses and rebound macros keep the
serial path.
For an overloaded function, Clang identifies the exact declaration selected
by a checked call or typed address. Replay compares its resolved signature,
effective attributes, and linked symbol. Ambiguous addresses, unproved
parameter ABI attributes, and targets outside the checked declaration and
inline expression forms use serial C.
Two-identifier pastes and single-identifier stringification can also
replay, including through a macro that forwards its formal arguments
directly to the operator. Clang must observe the complete result in the
expanded header text and agree on the native declaration and linked
symbol. Unresolved operands, reserved paste products, deferred uses, and
macro rescans keep the serial path.
Header type macros can replay when they contain literal C type words
and pointer declarators or resolve through unchanged aliases to those
words. Clang compares the expanded declarations and their written and
resolved types, including qualifiers at each pointer level. The replay
keeps existing prototype and layout checks. Rebound macros, unresolved
type names, and later generated uses keep the serial path.
Header object-size macros can forward one pointer to Clang's static or
dynamic object-size builtin with a literal mode or a numeric comparison.
The compiler checks the complete serial and numbered C units for builtin uses.
For a folded file-scope enum initializer, replay compares the resolved pointer,
the mode, and Clang's exact folded result. Unproved uses or changed results
use serial C with the original fortification settings.
The prototype check includes pure and const functions, allocation size and
alignment operands, unused-result diagnostics, and deprecation metadata.
It preserves Clang's inferred attributes and inheritance from earlier
declarations. A checked native release keeps its linked symbol, one-parameter
prototype, and effective attributes in each unit.
GNU `extern inline` definitions can replay a
single direct call with named operand reads, integer or character literals,
or typed nulls derived from zero. The return can wrap the call in an explicit
integral cast. The proof also supports bounded conditional expressions
with checked casts, comparisons, bitwise AND, member access, dereference,
increment, simple assignment through a dereferenced pointer, and direct
calls. A return can compare a literal-masked integer expression with a
literal using `==` or `!=`. The compiler checks
the resolved calls and operands, and Clang keeps control of inlining and
external linkage. Some unproved external prototypes and GNU extern-inline
definitions can be replayed when Clang finds no reference in the emitted
serial or numbered units. The check includes calls, addresses, and references
from header helpers and the runtime. Other unproved declarations or contexts
use the ordinary serial C build and its C diagnostics.

A C `static inline` helper with one integer parameter can also replay a
single return built from that parameter, integer literals, integral casts,
bit masks, and shifts. Wove checks the resolved expression in each build
context and verifies that emitted C uses the helper only as a direct
callee. Observable function addresses and static state use serial C.

A read-only bridge declaration such as
`(let LIMIT (:pragma (c_macro_lossless)) i64)` reads an object-like C
integer macro whose native type may vary with the build flags. Clang
checks that the entire native type range fits the declared built-in Wove
integer, even when the expansion is a constant with a smaller value.
Supported sources include C's standard integer types, compatible
typedefs and enums, native `__int128`, and C23 `_BitInt(256)` when
available. Each Wove read evaluates the expansion once and converts it
to the declared type. The type check itself never evaluates the macro.
Use `c_optional` with this marker to treat an unavailable definition as
an optional expression macro.

An object-like C string macro can supply an immutable byte view. Declare
`(const _PATH_GROUP (:pragma (c_optional)) (shared-array u8))` in the
`<grp.h>` bridge and select it with `(value _PATH_GROUP)` or a renamed
selector. Clang initializes static backing bytes from the narrow string
literal. The view ends at the first zero byte, so an empty C string gives
an empty view. Aliases share the same backing storage, and reading or
borrowing the view requires no runtime copy or allocation. If the target
header or feature profile hides an optional macro, the diagnostic points
to the original name in the selector.

A bridge can use a type from a different C header in its private signatures.
Write `(use c-header "<locale.h>" (only (type Locale)))` inside the
bridge, then use `(shared-ref Locale)` for a borrow. The name keeps the
original type's Wove identity and C spelling. Select it from the defining
header to use it outside the bridge. A bridge-local C use with an empty
`(only)` list adds an include without importing a name. The compiler emits
the required headers in the stated order before the bridge's own header.
A type provider's own prerequisites precede its header as well.
When a bridge-local use selects only intrinsic `long double` aliases, it
shares their Wove type identities and uses the built-in C spelling. Explicit
source imports, include-only uses, and selections with header-defined types
retain the C include and its prerequisites.

Use `(type Size (c-type "size_t"))` for a native integer alias and
`(struct Stat (c-type "struct stat") (fields (st_size Offset)))` for a
native record view. `(struct:new Stat)` gives zero-initialized native
storage. Use a named initializer such as
`(struct:new Stat (st_size (int:convert Offset 42i32)))` for a declared
scalar field. A by-value native record field also accepts an existing value
or an inline constructor of its exact defining type, including a type from
a bridge-local C header import. Values are evaluated once in source order.
C zero-initializes the omitted native members. Pass `shared-ref` or
`mut-ref` arguments with an explicit borrow.
A fixed C function can return a plain native record by value. Write
`(returns RecordName)` for its declared native record and bind the call to
a local value. Use `struct:get` to read the fields of that value. Clang
checks that the native record is complete and that the header’s function
prototype and declared record fields have the exact types. The result uses
the native aggregate ABI without introducing a borrow or a destructor.

Bridge `const` exposes an integer constant, `let` reads a C value, and
`let-mut` also accepts a `set` on the imported C lvalue.

A writable native `char *` lvalue can opt in to retaining writable literals.

```wove
(let-mut program_invocation_name
    (:pragma (c_snapshot cstr) (c_static_mut_cstr))
    (optional (owned-array u8)))
```

Read the selected name or one of its aliases into a local to copy the
current NUL-terminated string. A null pointer produces an absent owner.
Write with `(set program_invocation_name "tool")`. The replacement must be
a direct literal without embedded NULs. A native build checks that the
addressable C variable has type `char *`.

Each assignment site has one writable static buffer in the executable.
The literal initializes it once. Repeating the assignment installs the
same address with its current contents, including edits made by C. Native
code may retain that address for the life of the executable. Native code
that edits the bytes must stay within the buffer and keep a NUL terminator.
Concurrent native access to the lvalue or the bytes requires synchronization.

A native record field written `(name (array char 255))` describes the
header's exact inline plain C `char[255]` member. A field written
`(bytes (array u8 16))` describes an exact native `uint8_t[16]` member.
Use `array:len`,
`array:get`, and `array:set` directly on `(struct:get record name)`.
A store needs a mutable record. Loads and stores check the index and read or
write `u8` byte representations in the original record. A native build checks
the field's C element type and extent against the header and includes the
Wove declaration span in a mismatch diagnostic.

A native field can use `(:pragma (c_optional))` when the effective C
header exposes its name in only some feature profiles. For example,
`(label (:pragma (c_optional)) (array char 8))` describes the exact
native field when selected. Reading, writing, initializing, or supplying
that name as a C macro member token checks the declared type and any array
extent. A bridge adapter that uses the field also triggers its check.
Clang reports its original missing-member diagnostic if the selected
header hides the name. A program using common fields still allocates and
borrows the complete C record. Required fields keep their ordinary
declaration checks.

Attach native contracts to the relevant declaration with `:pragma`.

Put `(:pragma (c_macro_integer_literal))` on a `c_macro` formal of a
built-in integer type when the C macro needs to paste or otherwise use
one preprocessing token. Supply a nonnegative literal of the formal's exact
Wove type. Wove checks the range and emits one unsuffixed decimal or
hexadecimal C token. Binary literals become hexadecimal, and Wove type
suffixes and digit separators are removed. Variables, character literals,
and evaluated expressions cannot supply this operand. Other formals keep
their usual capture-once semantics and source order. For a direct value
result, Clang checks the type of the actual expansion before any
assignment conversion.

A `c_macro` formal of type `c-type-token` takes `(c-type Name)` at the
call site, where `Name` resolves to a native record view. A following
`c-member-token` formal takes `(c-member field)` and uses one direct field
declared by that view.

```wove
(fn FIELD_OFFSET (:pragma (c_macro))
    (params (record c-type-token) (member c-member-token))
    (returns Size))

(call FIELD_OFFSET (c-type NativeRecord) (c-member payload))
```

The macro receives the declared native type spelling and the field's C
identifier without evaluating either operand. Clang validates the C
designator and the exact type of a value returned by the expansion.

| Directive | Contract |
| --- | --- |
| `(c_macro)` | Bind a C macro with an exact signature or value type. Use a void macro call as a statement. Wove evaluates its ordinary arguments once in source order before invoking the macro. Put `(:pragma (c_macro_discard))` on a `shared-ref` formal when the header uses that operand only as a discarded expression. Wove checks and captures the borrow, then emits a C cast to `void` for that operand. |
| `(c_prototype)` | Require an explicit fixed prototype for a native bridge function. Clang checks the declared native result and ordered parameter types against the selected C function. A declaration without parameter types in C11 or C17 is rejected. Use an explicit `(void)` prototype in C for a function with no parameters. |
| `(c_cstr parameter ...)` | Copy byte views into NUL-terminated C strings and reject embedded NUL. Mutable views copy back their original length. |
| `(c_cstr_offset output input)` | Adapt a native `char **` output into an exclusive `(mut-ref i32)` byte offset into a checked shared `c_cstr` input. The native function borrows the slot and input for the call and must write a pointer between the input start and the terminating NUL, inclusive. Wove checks the address before releasing the converted input and preserves the native return value and `errno`. This requires an exact, nonvariadic C function prototype. |
| `(c_cstr_raw parameter ...)` | Copy all bytes, including embedded NUL, before adding a terminator. |
| `(c_terminated_array parameter ...)` | Copy each shared view of a built-in or native integer into call-scoped storage. Reject embedded zero elements and append one typed zero element, including for an empty view. The native formal is `const Element *`. |
| `(c_terminated_array_offset output input)` | Pair a `(mut-ref i32)` or explicit `null` with a named `c_terminated_array` input. C receives an exact `Element **` slot or null. When present, the slot must point to an element of the prepared copy, including its terminator. Wove checks the address and alignment, stores the element index, and releases the copy while preserving the native result and `errno`. Both directives require an exact, nonvariadic C function prototype. |
| `(c_static_cstr parameter ...)` | Pass a direct Wove string literal as an immutable, NUL-terminated `const char *` with executable lifetime. The native function may retain it. Embedded NUL bytes, view arguments, and calls in shared-library graphs are rejected. `bin` verifies the linked image. When linking emitted C separately, link the unit into the main executable. |
| `(c_cstrs parameter ...)` | Copy shared byte rows into a null-terminated array of C-string pointers. Reject embedded NUL. |
| `(c_void_ptr parameter ...)` | Pass the original address of a borrowed scalar place, complete native record, byte view, or shared opaque owner slot. Scalar and native record loans keep their exact pointee type and alignment. A shared opaque owner lends the original slot holding its native handle and must be present. A fixed-length byte view uses `(shared-array u8 N)` or `(mut-array u8 N)` and requires exactly `N` bytes before the call. A variable-length byte view must also name a bound with `c_bytes`. The two directives may appear in either order. All ordinary loan rules apply. The native prototype must use `const void *` for a shared loan and `void *` for a mutable loan. The callee may use the address for the duration of the call. |
| `(c_record_storage parameter (c-type "native_type *"))` | Lend a complete native record through an exclusive `(mut-ref Record)` for the duration of a fixed C call. The native type spells the carrier object pointer explicitly. Clang requires an explicit fixed prototype and verifies the exact native signature. Wove casts the original record address and keeps its alignment, extent, and exclusive loan. The declaration promises that the native function stays within that storage with compatible alignment and retains no pointer beyond the call. |
| `(c_owner_out output removed sentinel)` | Lend an empty `(mut-ref Owner)` slot through an exact native `void *` formal. The native `i32` status is returned unchanged. Set the Wove-only `(mut-ref bool)` flag when the C header's nonnull pointer sentinel is written, then clear the owner slot. A different nonnull pointer belongs to the owner even on failure. |
| `(c_bytes data count)` or `(c_bytes data size count)` | Borrow bytes after checking the requested count or product fits the view. Combine with `(c_void_ptr data)` to require the exact qualified void pointer in the C prototype. |
| `(c_array data count)` | Borrow an integer slice after checking its element count. Use a literal or a named integer parameter. A writable slice can also use a non-null mutable reference to an integer. Wove checks the incoming count and passes the original typed pointer, so the caller can observe the updated count alongside the native result. |
| `(c_variadic)` | Call a C variadic function with just its declared fixed arguments. |
| `(c_variadic first_tail_parameter)` | Declare one typed call shape. Clang applies native promotions to the variadic arguments. |
| `(c_variadic ...)` | Keep all declared parameters fixed and accept zero or more scalar arguments after them. |
| `(c_callback parameter ...)` | Pass a direct `(fn-ref name)` with a matching scalar function signature. C may retain the function address after the call. Clang checks the complete native prototype, including an explicit prototype on the callback itself. Shared-library graphs cannot supply the lifetime guarantee. `bin` verifies the linked image. When linking emitted C separately, link the unit into the main executable. |
| `(c_callback_sync parameter)` | Lend a Wove callable to a C function for the duration of the call. The C header must match the declared function pointer. |
| `(c_null parameter)` | Require a literal `null` for the named byte-view slot. |
| `(c_nullable parameter ...)` | Accept literal `null` for mutable scalar references, shared native scalar aliases, shared or mutable references to complete native records, shared byte views with `c_cstr`, and function pointers with `c_callback_sync`. A present string receives a checked, call-scoped NUL-terminated copy. An empty view supplies an empty C string. |

A bare `null` in an argument slot that accepts C NULL selects the native
null value. In other expression and place positions, `null` is an ordinary
binding name. To supply a nullable byte view from a binding named `null`,
pass `(borrow-shared null)`.

A bridge can declare an object-like C null pointer constant as
`(const NAME (:pragma (c_null_value)))`. Select or rename it with a value
import and pass the imported name directly to a fixed `c_nullable`
parameter. The generated C uses the original macro spelling.
Clang checks the direct null pointer conversion at each emitted call
under the selected target, C standard, and build profile. The binding has no Wove value
type, so it cannot be stored, returned, or passed in a variadic tail.
A `c_null` slot still requires the Wove literal `null`.

For a nullable shared native scalar alias or a nullable native record
reference, a present argument uses the original address and the normal
shared or exclusive loan checks. An absent argument uses the exact C
pointer type. Clang checks that the pointee is complete and that the fixed,
nonvariadic C function prototype matches the bridge, including `const`
on a shared pointee.

A synchronous error callback can declare
`(fn-type (params c-cstr i32) (returns i32))` for a native
`int (*)(const char *, int)`. Pass a direct `(fn-ref receiver)` where the
receiver takes a dynamic `(shared-array u8)` and an `i32`. The byte view
lends the original path through the invocation, excluding the terminator.
The error number and the receiver's `i32` result pass through unchanged.
Add `(c_nullable receiver)` to the bridge pragma to allow a native null
pointer in place of the receiver. The C prototype is checked in both cases.

A synchronous file-walk callback declares its native signature in the bridge.

```wove
(fn nftw
    (:pragma (c_cstr path) (c_callback_sync visitor))
    (params (path (shared-array u8))
        (visitor (fn-type (params c-cstr (c-optional-record stat FTW_NS) i32
            (c-mut-record FTW)) (returns i32)))
        (descriptors i32) (flags i32))
    (returns i32))
```

Pass a direct `(fn-ref visitor)` whose Wove parameters are a
`(shared-array u8)`, an `(optional (shared-ref Stat))`, an `i32`,
and a `(shared-ref Ftw)` for the extended form. The native structs must
have the declared C tags. The plain form omits the fourth parameter.
For a large-file bridge, declare the `stat64` tag and receive its
corresponding native struct.

The path view lends the original bytes up to the C terminator. The
status option is absent for a null native pointer or the declared
unavailable visit code. The extended callback receives a mutable
`struct FTW *` in C and reads it through a shared Wove reference.
Each loan lasts for one invocation. The receiver's `i32` result is
returned to C unchanged.

A native function can lend a nullable, read-only record from an exclusive
native handle parameter. For example, a bridge for `readdir` can declare
`(returns (optional (shared-ref Entry)) (from directory))` when
`directory` is a `(mut-ref Directory)`. Bind the call directly with an
immutable `let`. The option holds the stream's exclusive loan for the
binding's lexical scope, including when the native call returns NULL.

Use `(optional:is-none entry)` to check presence. Bind
`(optional:unwrap entry)` with an immutable `let` to read the
original native record. A missing entry traps at the unwrap span. The
reference uses the native layout and never releases the record. Once the
option leaves scope, the stream can be read, rewound, or closed again.

A reentrant C function can fill a native record and its caller-owned
scratch bytes. Mark the byte view and status place with
`(c_record_out buffer status)` and name the record parameter in the
existing `from` clause.

```wove
(struct Group (c-type "struct group")
    (fields (gr_gid Gid) (gr_name cstr) (gr_passwd cstr) (gr_mem cstrs)))

(fn getgrgid_r
    (:pragma (c_bytes buffer length) (c_record_out buffer status))
    (params (gid Gid) (entry (mut-ref Group)) (buffer (mut-array u8))
        (length Size) (status (mut-ref i32)))
    (returns (optional (shared-ref Group)) (from entry)))
```

The C function returns an `i32` status and takes the exact native pointer
to pointer in place of the final Wove status parameter. Wove writes the
status unchanged and returns an absent option if C leaves the out
pointer null. A present result must point to the original record and
have zero status. The fixed call's buffer count is passed by value.
Both the record and the byte view remain exclusively lent for the
lexical scope of the immutable result binding, including when the
option is absent. Two calls can keep their results live with separate
records and buffers.

After `optional:unwrap`, `struct:get` can read scalar fields and
project declared `cstr` and `cstrs` fields. A `cstr` field yields the
original bytes before its NUL. A `cstrs` field yields a table with
`native:cstrs-len` and `native:cstrs-load`. Every string, pointer slot,
and terminator must fit inside the exact range passed to C. Wove reads
unaligned slots by copying their pointer representation. A read-only
call such as `putgrent` can borrow the same record after Wove checks all
declared pointer fields and the table's native alignment.

A C function can receive an original caller-owned record with a bounded
pointer and count staged in two native fields. Use
`(c_record_in record data pointer_field count_field)` with a named
count from `c_bytes` or `c_array`.

```wove
(fn check_library
    (:pragma (c_variadic request) (c_bytes message count)
        (c_record_in request message lv_error_message lv_error_message_size))
    (c-name "fcntl")
    (params (fd i32) (const command i32 F_CHECK_LV) (request (mut-ref Check))
        (message (mut-array u8)) (count Size))
    (returns i32))
```

The data and count are Wove-only arguments. The function receives the
original record pointer, with its two mapped fields set from the
checked view and count. The count must fit the exact borrowed range.
The C pointer and count field types must match the view and count
types, including the element's qualifiers. A mutable byte view maps to
`void *`, a shared byte view to `const void *`, and `c_array` preserves
the complete element type. Complete native records can be allocated in
an array and borrowed directly or by range for this purpose.

The bridge is for operations that use both addresses only until
returning. Wove checks the record and data loans together with all
other call arguments. After C returns, Wove restores the two mapped
fields and preserves other writes to the record, writes through the
buffer, and the original native status. The declaration returns an
integer or `void`.

A fixed C argument in `params` supplies a native operand at that position.
Use `(const command i32 F_SETFL)` for a header constant,
`(const property (c-type "filesec_property_t") FILESEC_MODE)` for a header
constant at its exact native integer or enum type,
`(const length i32 -1)` for a checked signed literal,
`(const tail (c-type "const char **") null)` for a null pointer, or
`(const marker (c-type "const void *") NATIVE_MARKER)` for a header
pointer expression compatible with the explicit C type. A fixed
`i32` literal may also carry its `i32` suffix or
use the `(i32 ...)` form. Clang verifies the signature against the
included header. Pass only the ordinary parameters at Wove call sites.

An open C tail accepts built-in scalars and native integer aliases. The
fixed arguments still follow their declared types and contracts, including
C-string conversion for the bundled `printf` and `fprintf` formats.
Wove evaluates every supplied argument once, from left to right, and
passes each captured tail value with its exact C type. Clang applies the
target's default promotions, including promoting `f32` to C `double`
and applying integer promotions to narrow values. For formatted calls,
the format must agree with the promoted types. The bundled `snprintf`
checks that its capacity fits the mutable output view before entering C.

A pointer-backed resource uses a destructor contract.

```lisp
(type File (:pragma (c_owned (drop fclose))) (c-type "FILE *"))
```

A `File` result owns the native handle. Cleanup calls the destructor once
for each present handle. Test presence with `(owner:is-null file)`.
If the native destructor accepts exactly `void *`, declare
`(c_owned (drop destructor void-pointer))`. The owner keeps its defining
native pointer type. The C header determines the ignored destructor result.
An ordinary Wove function can declare `(returns File)` after importing
the native type. Return a fresh handle call or explicitly transfer a
local with `(return (move file))`. The caller owns the result,
including the possibility of a null handle. Renamed type imports keep
the same defining owner type.

An ordinary Wove struct can own a pointer-backed native handle in a field.
Initialize it with a new handle, an explicit move, or `(native:empty File)`.
Borrow the original field with `(borrow-shared (struct:get row file))`,
or borrow it mutably from a writable place. A native pointer-out initializer
can populate an empty mutable field. A nonnull result belongs to the struct
even when the initializer reports failure. Use
`(move (struct:get row file))` to transfer the field into a local
or directly into a consuming C argument. Test a live field with
`(owner:is-null (struct:get row file))`. Its sibling fields remain live. Scope cleanup releases each remaining present handle,
including handles in structs stored in an owned array.

An exact `(shared-ref File)` parameter borrows a present handle. A consuming
parameter of type `File` takes `(move file)` and makes the C callee
responsible for cleanup, including when the call reports an error.
`(let stderr (shared-ref File))` can expose a read-only library-owned handle.

Use `(c_init output)` on a mutable owner-reference parameter for C
initializers. For pointer handles, declare a mutable local with
`(native:empty Database)`, then lend its empty slot to C. Any nonnull output
belongs to the local even when the call fails. For contracts declared
with `(c_owned (drop destroy) storage)`, use `(native:alloc Actions)`.
A successful initializer activates the object. Cleanup destroys active
objects and releases their storage. Use `(c_init_always output)` for
a caller-allocated object whose native destructor is valid after every
return from the initializing call. The native status remains available
unchanged, including when the object contains a result from a failed call.

A storage owner can name its counted C string table with
`(c_owned (drop globfree) storage (cstr-vector gl_pathv gl_pathc gl_offs))`.
The native fields have types `char **`, `size_t`, and `size_t` in that order.
An optional `i64` argument to `native:alloc` sets the reserved offset before
initialization. The C library controls the fields during the call.

Bind `(native:cstrs-view (borrow-shared result))` with an immutable `let`.
The vector lends the active owner for the binding's scope.
`(native:cstrs-len paths)` counts the actual strings after the reserved slots.
`(native:cstrs-load paths index)` checks an `i32` index and lends the original
bytes through an immutable `(shared-array u8)` binding, excluding the NUL.
The owner cannot be mutably borrowed, moved, or consumed while the vector
binding is in scope.

Declare a caller-owned record with a native unsigned 32-bit count and
a trailing byte array using `(:pragma (c_owned (tail count bytes)))`.
For example, a type representing glibc's `struct file_handle` names
`handle_bytes` and `f_handle`. C checks the actual field types and supplies
the record's size, alignment and field offsets. Use
`(native:alloc FileHandle capacity)` with an `i64` byte capacity. Zero
allocates the fixed header. Negative capacities, capacities beyond the
count field and overflowing storage sizes trap.

A mutable `c_init` loan writes the original capacity into the native
count field before C runs. Use `(native:tail-report (borrow-shared handle))`
to copy the returned `u32` count, including a larger size requested by
a failed initializer. Create a new owner with that capacity before retrying.
After successful initialization, `(native:tail-load (borrow-shared handle) index)`
returns a byte at an `i64` index. Both byte reads and ordinary C borrows
require the reported count to fit the allocated capacity. The byte index
must also be within the reported length. A C call borrows the original
allocation, and scope exit or owner replacement releases it.

`(c_snapshot cstr)` copies a returned C string into
`(optional (owned-array u8))`. Add `(drop free)` to release the original,
or `(field name)` to copy a bounded inline character array. Add
`(extent bytes)` after the field to use an unsigned native record
member as the readable byte extent from the record's start. The native
record must supply that storage through the copy. Clang checks the
character array and extent member. The copy starts at the actual C
field offset and requires a terminator inside the reported extent.

An extended-field snapshot can add `(from entry)` to copy from its
sole named `(shared-ref Record)` parameter. The bridge declaration
names a local projection and has no native callee. The returned-pointer
form keeps a native null absent. After testing presence, use
`(move (optional:unwrap result))` to extract the byte owner. The owner
keeps the copied bytes after the native loan or storage ends.

`(c_snapshot array)` copies a fixed number of native integer elements from
a C function result. In a result type `(array Word N)`, `Word` names a
native integer alias in the bridge, and the Wove array extent `N` is the
number of elements to copy. Clang checks the full native prototype with
the exact result `Word *`.

```wove
(bridge c-header "./state.h"
    (type Word (c-type "unsigned short"))
    (fn replace_state
        (:pragma (c_array state 3) (c_snapshot array))
        (params (state (mut-array Word)))
        (returns (array Word 3))))
```

The declaration guarantees that the pointer covers `N` initialized,
properly aligned elements that stay readable and unchanged through the
copy immediately after the call. A null result traps when `N` is positive.
For a zero extent the native call still runs and its result is unused.
Wove owns the independent array by value as soon as the call returns.
Coordinate access to any shared native storage until the copy finishes.

`(c_snapshot cstrs)` on a read-only native table copies it into an
`(owned-array (owned-array u8))`.

A bridge can copy a nullable native record into an owned Wove result. Define
the field mapping once in the bridge and declare `(lifetime thread_local)`
on each lookup's record snapshot. A result enum has one unit variant for a
native null and one variant carrying the exact mapped record. Use `cfg` to
select native declarations that depend on the target, such as Darwin's group
lookups.

```wove
(struct Text (fields (present bool) (bytes (owned-array u8))))
(struct Group (fields (gid u32) (name (owned-array u8)) (password Text)
    (members (owned-array (owned-array u8)))))
(enum GroupResult (variants (Missing) (Found Group)))

(bridge c-header "<grp.h>"
    (type Gid (c-type "gid_t"))
    (snapshot Group (c-type "struct group")
        (fields (gid gr_gid u32) (name gr_name cstr)
            (password gr_passwd (optional cstr)) (members gr_mem cstrs)))
    (fn getgrgid (:pragma (c_snapshot record Group (lifetime thread_local)))
        (params (gid Gid)) (returns GroupResult)))
```

A mapping lists destination fields in declaration order. Each entry names
the native field and its type or conversion. Integer types check the exact
native representation. `cstr` copies a required terminated string into an
owned byte array. `(optional cstr)` uses a two-field Wove struct with a
presence `bool` followed by owned bytes. A null string has false presence
and empty backing. `cstrs` copies every string from a null-terminated
pointer table into an owned array of byte owners. A null table is empty.

The native function runs once, and the compiler finishes the copy on the
calling thread before returning the enum. The lifetime clause requires the
record and all nested strings and pointer tables being read to remain valid
and unchanged through the copy, including while other threads call the native
library. Later lookups and enumeration resets leave the owned result intact.

## Shared libraries

Add the source to the selected project's `entry.lib` list and pass it
explicitly to `wovec bin`. The library entry can omit `main`. A named profile
inherits the default profile's list unless it supplies its own list, which
can be empty.

```jsonc
{"profiles": [{"name": "default", "entry": {"lib": ["counter.wove"]}}]}
```

```lisp
(module counter
    (fn Twice (:pragma (c_export)) (params (value i32)) (returns i32)
        (body (return (i32:mul value 2i32)))))
```

```sh
wovec bin counter.wove
```

A concrete function marked `(:pragma (c_export))` is callable from C under
its original, case-sensitive name. This includes exports in reached Wove
modules. A Wove import alias has no effect on the public symbol. Public
names must be unique in the graph. C and C++ keywords and reserved C
library names are unavailable for export.
Scalar parameters and results use `bool`, exact-width integers up to 64 bits,
`f32` as C `float`, and `f64` as C `double`, all by value. Results may
also be `void`. A Wove runtime trap can terminate the calling process.

Select one Linux or macOS target per build. The default destination is beside
the supplied source, as `lib<stem>.dylib`
for macOS or `lib<stem>.so` for Linux. The adjacent `lib<stem>.h` declares
the public functions. An explicit `-o` replaces the destination and derives
the header by replacing the platform suffix with `.h` or appending `.h`.
Add the library's directory to the consumer's link and runtime search paths
as needed. The library publishes only its declared C exports. A failed
native compile or link preserves the previous library, header, and retained
C.

#### Borrowed array exports

A `shared-array` of an ABI scalar expands to a `const T *` and a
`size_t` element count. A `mut-array` expands to `T *` and a count. If the
Wove parameter declares an exact extent, the count must equal that
extent. For example, an export taking `(shared-array u8)` and
`(mut-array u8 1024)` and returning `void` has this generated prototype.

```c
WvrtCStatus byte_histogram(const uint8_t *, size_t, uint8_t *, size_t);
```

An export that takes a view returns `WvrtCStatus`. If the Wove function
returns a scalar, the prototype ends in a required pointer to writable
storage of that scalar type. The wrapper writes it on
`WVRT_C_EXPORT_OK`, after the Wove call has released its views. That
pointer may alias view storage if the storage is writable and has the
correct C type.

`WVRT_C_EXPORT_INVALID_ARGUMENT` covers a count outside the Wove
`i32` range, an incorrect exact extent, an overflowing byte range, or
a missing or misaligned required address. A zero-length view may use
`NULL`. `WVRT_C_EXPORT_OVERLAP` reports overlapping byte ranges if
either view is mutable. Both failures leave all caller storage untouched.

The caller keeps each nonempty range valid and aligned for its declared
count during the synchronous call. Shared ranges permit other reads.
Mutable ranges permit access only through the callee's borrow, including
when callbacks and other threads can reach the same storage.
