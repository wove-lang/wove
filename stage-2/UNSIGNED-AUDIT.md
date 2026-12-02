<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Unsigned conversion audit

This cleanup follows the unsigned array length/index/span migration. Against
`7c87c0e9`, it removes 611 postfix `u32` to `u32` conversions in 126 Wove
files. It changes no declared domains, checks, algorithms, native contracts or
ownership rules. Every removed operation has a builtin `u32` operand and result;
its original operand is still evaluated once.

The audit reads all 479 Stage 2 Wove modules through the existing Wove parser,
excluding opaque metadata and quoted data from executable-conversion edits.
Type evidence comes from declared parameters, struct fields and function
results; local initializers; declared array element/length types; and lexical
iteration domains. Native aliases and unresolved nominal/generic types are not
treated as builtin-width aliases. Source token matching preserves all bytes
except the proved `.to-u32` suffixes.

| Area (including subdirectories) | Removed sites |
| --- | ---: |
| driver | 319 |
| source | 80 |
| diagnostics | 44 |
| cli | 31 |
| clang | 30 |
| emit | 20 |
| config | 18 |
| text | 18 |
| scalar | 18 |
| io | 10 |
| cache | 9 |
| json | 5 |
| c | 5 |
| test | 3 |
| values | 1 |

For example, `ProbeRun.length` and `ProbeSource.required` are declared `u32`;
the probe renderers' `at` and `written` counters are initialized with `0u32`
and updated in the same domain. `SourceNode.start/end`, `SuppliedFile` byte
ranges and decoded JSON string lengths likewise already carry unsigned spans.
The same reasoning applies to a known record element read from a declared
array, rather than relying on a variable's name.

The following nonidentity conversions remain deliberately intact:

- `clang/source.wove::probe_size` measures in `u64`, checks `UINT32_MAX`, then
  narrows to `u32`. Its arithmetic and overflow/capacity behavior are unchanged.
- At the cleanup checkpoint, `c/probe.wove::prepend_probe_context` retained
  `width.to-i32.to-u32` behind its signed width guard. That was not an identity
  conversion. The separate semantic correction in
  [#1526](https://github.com/wove-lang/wove/issues/1526) replaces that guard with
  a checked full-u32 measurement and direct allocation width.
- Source/semantic row IDs, parameter indexes and missing-row sentinels remain
  signed. For example, `ScalarParameter.c_size` is a parameter index that uses
  a negative sentinel, and `copy_callers` counts `CallSite` rows. Their index
  conversions are real boundaries, not byte-span identity operations.
- Native signed counts/statuses, native typedefs and integer bit widths keep
  their actual domains. A declared native scalar is not assumed to be `u32`
  because it has the same representation on one host.
- `io/write.wove::write_all` still has a signed byte-progress boundary and
  narrows a native write result. Its full-domain behavior is tracked separately
  in [#1515](https://github.com/wove-lang/wove/issues/1515); removing its casts
  cosmetically would change checks and error behavior.
- `cache_filename` uses a signed formatting cursor bounded to at most 86 bytes.
  That is not an identity cast or evidence of an unbounded-byte correctness bug.

This is a source cleanup, separate from the checker warning in
[#1513](https://github.com/wove-lang/wove/issues/1513). Remaining conversions
must continue to be judged from their resolved types and boundary behavior;
neither a `.to-u32` spelling nor an unsigned eventual result proves redundancy.
