<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Command source loading

The command owns one lazy worker pool and one `SourceCache`. Load helpers borrow
the pool's submission capability. Every resolved job budget, including one,
submits the same detached `SourceJob` to `read_source_job`.

A job owns its requested path and measured native identity. Its result owns the
first read outcome, bytes and file-local parser result. The coordinator stores
every admitted outcome after joining the batch. An observed read or parser
failure stops admission of the next wave. The resolver reports errors when DFS
actually requests the corresponding input.

The cache retains the first outcome for each device/inode pair through capacity
growth, sequential entry roots and target-selection retries. The active root
temporarily owns the cached syntax. Root completion returns that syntax after
resolver loans end. Each root constructs fresh selections, graph rows and
semantic state. Supplied in-memory graph APIs retain their existing lifetimes.

Cache rows retain stable indices through syntax take/return and cache growth.
An owned array-slot exchange detaches each row temporarily, then restores its
bytes and metadata to the same slot while transferring the syntax owner. The
graph records that cache index when adopting syntax, so handback returns it
directly without an identity scan or shifting neighboring rows. Graph growth
copies only scalar slot numbers; bundled rows have no cache association.

A coordinator-owned hash set remembers exact joined spellings before speculative
canonicalization. A repeated spelling suppresses prefetch only. Workers retain
their canonical open paths separately from the original-spelling hints. Actual
DFS still resolves, protects and journals each requested spelling, including a
spelling whose target changed since discovery.

The membership set stores scalar hash/span/presence records directly in its
open-addressed slots and owns key bytes in one arena. This removes a dense-entry
vector and its index indirection. Empty hash slots carry wider metadata than a
scalar index, so the simpler representation trades additional spare-slot space
for fewer containers and direct probes. Growth rehashes scalar metadata; it
preserves the key arena and every source/AST owner.

Frontier discovery reserves read identities. Actual DFS admission establishes
the defining path, relative-import base, file ID and arena offsets. Each actual
spelling still passes destination protection and input journaling before graph
identity reuse or publication. Every published native row has a command-cache
outcome; bundled rows have invalid native stamps.

Batch width is bounded by the resolved unsigned job budget and available work.
Each batch drains before DFS resumes, buffers grow, syntax returns to the cache,
or semantic/native work begins. The pool retains its idle workers for subsequent
batches and roots until the command owner leaves scope.

Source loading retains its first bytes without freshness rescans. Formatting
preserves its existing publication witnesses, which read current disk bytes
before applying edits or replacing files. Those witnesses serve the replacement
operation independently of the command's retained source facts.

The standalone fixtures cover cache handback, aliases, first read failures,
unadmitted jobs, later batches, a one-worker pool and a maximum unsigned budget.
Run them with `make test-stage-2-loading`; they use the final public compiler.
