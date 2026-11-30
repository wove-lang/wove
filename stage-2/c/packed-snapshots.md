<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Counted packed native strings

```wove
(fn read
	(:doc "Copy the native rows while their backing remains stable.")
	(:pragma (c_snapshot packed-cstrs (count count) (bound bytes) (lifetime stable)))
	(params (count i32) (bytes i32))
	(returns (optional (owned-array (owned-array u8)))))
```

The native result is `char *` or `const char *` pointing to adjacent
NUL-terminated strings. Copy exactly `count` rows, excluding each row's
terminator. Preserve empty rows, raw non-UTF-8 bytes and order. Adjacent
NULs are entries, not an end-of-list marker. This representation differs
from the pointer table used by `c_snapshot cstrs`.

`count` is required. `bound` is optional and limits total readable bytes,
including all row terminators. Stop at the Nth terminator without reading
the next byte, even when the bound is larger. If termination cannot be
found inside the bound, trap before reading at that bound. Without a
bound, the provider/caller explicitly promises readability through all N
terminators. No private padding, inferred length or implicit extra row is
part of the contract.

Each dimension is either decimal digits representing a value from 0 through
2147483647, or the name of an ordinary by-value integer formal. Supported
integer formals include the compiler's built-in integer widths and native
integer aliases. Retain their original width and signedness through
validation; reject negative or oversized values before narrowing or
entering the native producer. Reuse the ordinary captured operands, with
single evaluation and normal argument order. Adapted/token arguments,
writable out-counts, globals and arbitrary dimension expressions are not
supported by this slice.

The current descriptor domain limits each dimension and the complete
consumed native byte prefix to 2147483647. Check table addressing and
allocation sizing separately. Validate all promised terminators before
allocating the owned result. Allocate an independent owner for each row
and release every initialized row/table prefix if any allocation fails.
Allocation failure is a trap, never a native-absence result.

After dimension validation, a native null pointer produces `none`. A
nonnull pointer with count zero produces a present empty row array without
reading backing, including with bound zero. A nonnull pointer with positive
count and bound zero traps before its first read. Successful construction
preserves the native producer's `errno`.

`(lifetime stable)` is required. Backing must remain live, readable and
unchanged through the full validation scan, allocation and copy. Captured
arguments, their owner loans and any converted scratch remain live through
that complete operation. The returned rows remain valid after native
storage changes or its owner is released. Callers/providers arrange any
necessary synchronization; the adapter takes no automatic lock.

Native pointer validation shares the existing selected-declaration batch.
Macro results use their real captured operands and one actual expansion,
joining the same private syntax-only C unit check. Bundled and project
bridges follow identical rules. The contract applies only where the actual
native API supplies the count/readability/lifetime guarantees. In
particular, private GNU locale writer storage does not justify adding a
full ERA or ALT_DIGITS getter. Darwin's ordinary string getters use the
existing `cstr` contract instead.
