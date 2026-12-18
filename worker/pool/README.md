<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Reusable worker pools

Import `worker/pool` by directory and add `--cflag=-Iworker/pool --cflag=-pthread`
when building from the repository root. Run `make test-native/pool/cases.tsv`.

```lisp
(use wove-file "./worker" (only (type Worker) (type PoolFactory)))
(use wove-file "./worker/pool" (only (type Pool) open_pool open_lazy_pool try_map_on))

(impl PoolFactory Worker
    (type Pool Pool)
    (fn open-pool open_pool)
    (fn open-lazy-pool open_lazy_pool))

(impl Pool (fn map (specialize try_map_on double)))

(fn double (params (value i32)) (returns i32)
    (body (return (:mul value 2i32))))

(fn example (params (inputs &[]i32)) (returns (optional []i32))
    (body
        (let owner (Worker:open-lazy-pool 4u32 2u32))
        (if owner.none? (then (return (optional:none []i32))))
        (let pool (move owner.unwrap))
        (return (pool.map &inputs 6u32))))
```

The example allows four running jobs and two waiting slots. The map keeps
up to six outstanding receipts, refilling as jobs finish. Each operation
gets a copy of one input. Results retain input order. Zero width or failed
admission returns `none` after draining accepted work. Empty input with
positive width starts no service.

## Keyed completions

Bind `Worker:receipt-queue` to `completions` using `ReceiptFactory`.
A queue belongs to one pool. Its `push` operation binds a specialization of
`try_submit_on` and accepts a moved permit, a caller-supplied key and an
input. A rejected submission leaves the queue unchanged.

Bind `join-all` to `join_all` to drain a keyed queue in completion order.
Each `Completion` holds the original `key` and its result in `value`.
Draining an empty queue returns an empty array. Use the ordered map or
the [dedicated thread queue](../queue/queue.wove) for submission order.

## Lending records

Use `(call (specialize try_map_shared_on Config add_bias) &pool &config &inputs 4u32)`
for a batch whose handler takes `&Config` and an `i32` and returns an `i32`.
The configuration must satisfy `Sync`. All readers finish before the caller
can change the configuration, including when admission fails partway through.

For one writable `Send` record, use
`(call (specialize try_run_on Frame step) &pool (&mut frame))`.
The operation takes `(mut Frame)` and returns `void`. A successful call waits
for the service to finish. A refused call returns false and leaves the
frame untouched. This uses a single stack slot in the same dispatcher.

Use `(call (specialize for_each_on Item step) &pool (&mut items) 4u32)`
to update disjoint inline records. The library measures the first record
with a shared loan and lends each writable element to one invocation.
The record must satisfy `Send` and `Sync` and contain no owning fields.
An empty slice or a zero window returns zero. The return value counts
the completed prefix, so a caller can resume at the first unprocessed
index after an admission failure. Each accepted operation finishes
before control returns.

Use `(call (specialize for_each_shared_on Config Item shift) &pool &config (&mut items) 4u32)`
when every update also needs a shared `Sync` record. The operation takes
`&Config` and `(mut Item)`. The same prefix and completion guarantees apply.

## Admission and shutdown

- `open_pool` starts every service up front. `open_lazy_pool` starts services
  on demand and retains them across batches. Both require positive limits.
- `try_reserve` returns immediately. `reserve_wait` can wait for a queued job
  to start. Both return `none` when unused permits occupy every waiting slot.
- `try_spawn_on` consumes a permit and returns an optional receipt. `join`
  consumes the receipt. Dropping a receipt waits and discards its result.
- `try_close` needs exclusive access. An unused permit prevents closing.
  Dropping the owner stops admission while outstanding permits remain usable.

## Completion order

Create a collection with `completions &pool`. Specialize `try_submit_on` with
a checked scalar operation and pass the mutable collection, a moved permit,
a caller-selected u32 key and the i32 input. Failure consumes the permit and
leaves earlier submissions intact. The permit must belong to this pool.

`pending_count` includes completed jobs until collection. `has_ready` only
observes. `pop_ready` waits for any member and returns an optional receipt,
empty only when the collection is empty. Read `receipt_key` before joining.
Dropping the collection waits for its remaining jobs.

The POSIX scheduler and callback adapter live beside the module. Neither
uses the built-in worker runtime. Only scalar entry functions accepted by
`c-ext-callback-thread` can be submitted.

## Owned frames

Pass a reserved permit and a mutable `Send` record containing only owned
dynamic arrays to `(call (specialize start_on Frame work) (move permit) (&mut frame))`.
The operation takes a mutable frame and returns void. Success returns a
single `Task` and replaces the caller's arrays with independent empty ones.
Use `(call (specialize collect Frame work) (move task) (&mut frame))`
to collect into a matching frame, even after pool closure. Dropping a task
waits and releases its result.

For completion order, create a collection with
`(call (specialize task_group Frame) &pool)`. Use `submit_frame` with that
group, a permit and a mutable frame. Refusal consumes the permit and keeps
the original arrays, including when a permit belongs to a different pool.
`task_count` includes every uncollected submission. `task_ready` observes
without removing. `take_task` returns none for an empty group and otherwise
waits for the next completion. Dropping the group drains all remaining tasks.
