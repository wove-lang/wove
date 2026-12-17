<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Dedicated threads

Import `worker/thread` by directory from a Wove source file. Each successful
`try_spawn` starts one POSIX thread. The operation must be an ordinary Wove
function with one `i32` input and an `i32` result.

```lisp
(use wove-file "./worker/thread" (only try_spawn join))

(fn double (params (number i32)) (returns i32)
    (body (return (:mul number 2i32))))

(fn example (params) (returns i32)
    (body
        (let pending (call (specialize try_spawn double) 21i32))
        (if pending.none? (then (return -1i32)))
        (return (call join (move pending.unwrap)))))
```

From the repository root, build a consumer with
`build/wovec build main.wove --cflag=-Iworker/thread --cflag=-pthread`.
Run the integration tests with `make test-native/thread/cases.tsv`.

The callback receives a copy of the input and can finish before or after
`try_spawn` returns. Allocation or launch failure produces `none`. A successful
launch returns one move-only `Thread`. Joining consumes it and returns the
callback result. Scope exit joins any remaining thread and discards its
result. An unjoinable thread or a callback that exits without returning a
result aborts the process.

The compiler checks the entry function and every direct Wove helper it
calls through the `c-ext-callback-thread` contract. Use local scalar
operations and direct calls. Native calls, shared globals, indirect calls,
worker launches and implicit owner cleanup produce `thread.entry_effect`
at the operation that prevents safe execution.

The adjacent `wove_thread.h` owns the native frame, adapts the retained
function address to the POSIX entry signature and waits before freeing the
frame. The module uses no built-in worker operations. Pools, borrowed contexts
and arbitrary owned payloads remain outside this API.
