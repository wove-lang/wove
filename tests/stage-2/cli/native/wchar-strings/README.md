# Wide comparison and calendar formatting

Both bundled and equivalent user declarations preserve the original operands.
The stock four-shard runner covers C11/C17/C23 and all shared feature profiles.
`wcsftime` runs in every context; `wcscasecmp` uses the existing native declaration
availability probe and runs only when Clang exposes that POSIX member. Sanitizer
controls use optimized native builds. No header parser or runner changes.

The process starts in the native C locale. Comparison checks all empty/prefix/full
pairs, case-fold equality and non-ASCII differences against an independent native
call, including the raw signed result and errno. Formatting uses the canonical
Calendar with a leap-day date and a native independent output buffer. Capacities
0 through 14 cover no room, truncation, exact text without terminator space,
complete fit and extra space. Empty and non-ASCII literal formats are included.
Native successful outputs and guards are compared completely. A zero result
never asserts unspecified output inside its writable prefix; only external
guards and the raw native result/errno are checked. Storage is reused after
scalar calls to protect call-scoped input/output loans. No global locale or
timezone mutation occurs.

Distinct controls reject read-only output, the wrong canonical calendar type,
embedded zero in the checked format, and capacity larger than the original
writable view. The latter two have physically safe native calls that would
return normally if preflight were bypassed. Runtime anchors use concrete
provider-specific fixture bytes; static anchors resolve the stock staged source.

Native references: [wcscasecmp](https://man7.org/linux/man-pages/man3/wcscasecmp.3.html)
and [wcsftime](https://pubs.opengroup.org/onlinepubs/9799919799/functions/wcsftime.html).

Fatal controls keep their one-element format in an initialized fixed native
array, so an unrelated heap source is not abandoned when preflight exits.
The genuine source, argument contract, sanitizer flags and exact errors remain
the same; no leak suppression is used.
