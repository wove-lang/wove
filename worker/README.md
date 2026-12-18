<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Workers

Use a [reusable pool](pool/README.md) for bounded admission and keyed completions.
The compiler shares one lazy pool across compilation and linking.

## Dedicated threads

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
`build/wovec build main.wove --cflag=-pthread`.
Run the integration tests with `make test-native/thread/cases.tsv`.

The callback receives a copy of the input and can finish before or after
`try_spawn` returns. Allocation or launch failure produces `none`. A successful
launch returns one move-only `Thread`. Joining consumes it and returns the
callback result. Scope exit joins any remaining thread and discards its
result. An unjoinable thread or a callback that exits without returning a
result aborts the process.

The compiler checks the entry function and every direct Wove helper it
calls through the `c-ext-callback-thread` contract. Use independent local values and direct calls. Native functions
need explicit thread-safe contracts. Unsafe shared state, indirect calls,
and unproven native cleanup produce `thread.entry_effect`
at the operation that prevents safe execution.

The asynchronous scalar handle retains a native join right with its heap
array. Moving the array out joins the thread before reading the result.
Dropping the handle performs the same join before freeing storage.
For a caller-defined
`Send` record, `try_run` calls the pthread bindings directly in Wove. It lends
the record exclusively until join. The caller and entry each disable deferred
cancellation and restore their own previous state. A failed launch leaves
the record unchanged.

### Owned calls

Use `invoke_owned` for operations that consume an owned job and return an
owned result. Both types must support explicit moves and satisfy `Send`.
For example, given `widen` taking `[]u8` and returning `[]i32`,

```lisp
(let outcome (call (specialize invoke_owned []u8 []i32 widen) (move job)))
(if (call (specialize completed []u8 []i32) &outcome)
    (then (let result (call (specialize take_result []u8 []i32) (move outcome))))
    (else (let original (call (specialize take_job []u8 []i32) (move outcome)))))
```

A launch refusal preserves the original job. A successful call waits for
the handler and owns its result, including an empty array. Choose the
matching accessor after checking completion. Either accessor consumes the
outcome. Dropping it releases whichever value it holds.

## Blocking calls and batches

For a single result, import `try_spawn_join` from `worker/thread`.
`(call (specialize try_spawn_join double) 21i32)` waits for the thread and
returns `some(42)`. A failed launch returns `none`. The caller lends a stack
slot to the thread through `try_run` until the join completes. This path
requires no heap allocation for a thread handle.

Import `worker/queue` for several outstanding jobs. Each submission can
choose a different operation with the same scalar signature.

```lisp
(use wove-file "./worker/queue" (only thread_queue try_submit join_all try_map))

(fn pair (params) (returns (optional []i32))
    (body
        (let-mut queue (call thread_queue))
        (if (:not? (call (specialize try_submit double) (&mut queue) 3i32))
            (then (return (optional:none []i32))))
        (if (:not? (call (specialize try_submit double) (&mut queue) 5i32))
            (then (return (optional:none []i32))))
        (return (optional:some (call join_all (&mut queue))))))
```

`try_submit` returns false if storage or launch fails. Earlier jobs stay in
the queue. `join_all` returns results in submission order and leaves the queue
empty for reuse. Dropping the queue joins outstanding threads, including on
early return.

For a shared input view, `(call (specialize try_map double) &inputs 4u32)`
launches up to four dedicated threads per batch and waits for each batch
before starting the next. The result is an optional owned array in input
order. A positive width with empty input yields an empty array. Zero width,
allocation failure or launch failure yields `none`. Already started jobs
finish before the call returns and their partial results are discarded.

## Asynchronous owned frames

Import `worker/transfer` and compile with `--cflag=-Iworker/transfer`,
`--cflag=-Iworker/thread` and `--cflag=-pthread`.
Define a `Send` record with only owned dynamic array fields and a handler
taking that record by mutable reference and returning void.

`(call (specialize start Frame work) (&mut frame))` returns an optional
`Pending<Frame>`. On refusal every field stays with the caller. On success
the worker owns the old arrays and the caller can immediately reuse the
empty replacements. Pass the same specialization to
`(call (specialize join Frame work) (move pending) (&mut frame))` to replace
the destination and release any arrays it held. Only the original handler
runs. Dropping the right waits for completion and releases the result.

Use `spawn` for a consuming operation that takes one owned job.
Use `spawn_copy` for a copyable job, for example
`(call (specialize spawn_copy Tile []u8 draw) tile)`. The worker gets a
snapshot and the caller can immediately modify the original. Either form
can return a plain or owned result. For example, a handler that turns
a byte array into an integer array can be launched with
`(call (specialize spawn []u8 []i32 widen) (move input))`. Inspect the
submission with `(call (specialize accepted []u8 []i32) &submission)`.
On refusal, `recover` consumes the submission and returns the original job.
On success, `finish` consumes it and returns the handler result.

An owned array of accepted submissions can be consumed with
`(call (specialize join_all []u8 []i32 widen) (move pending))`.
Joins and results follow submission order even when threads finish out
of order. Each submission retains its original handler. The supplied
specialization checks the frame type during collection.

For repeated fallible admission, create a queue with
`(call (specialize queue []u8 []u8))`. The queue owns reusable frame storage.
Use `(call (specialize try_enqueue []u8 []u8 echo) (&mut pending) (move bytes))`.
An absent result means the launch succeeded. On refusal, unwrap the returned
record and move its `job` field out to retry or process the input locally.
Earlier submissions stay in the queue.

Check `(call (specialize queued []u8 []u8) &pending)` before calling
`(call (specialize take_first []u8 []u8 echo) (&mut pending))`.
Collection waits for the oldest remaining submission. Dropping the queue
joins any uncollected jobs and releases their results.
