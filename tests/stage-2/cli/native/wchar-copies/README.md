# Original counted wide-string copies

Both bridge origins expose every native operand of `wcsncpy` and optional
`wcpncpy`. The source is canonical `ConstWCharCursor` over original native
`WChar` backing. The destination has the checked native `Size` count prefix;
there is no source-length comparison, termination scan, staged copy or hidden
argument. Native pointer readability through NUL or count, nonoverlap and pointer
validity at zero count remain the caller's obligations.

The shared-source helper intentionally constructs its cursor while an unrelated
mutable destination formal comes first. It copies that cursor and returns only
the original destination result. Each API exercises 30 calls: nonterminated
source widths 1..3 with counts 0..width, and terminated widths 1..3 with counts
0..6. This includes exact truncation, genuine readable pointers at count zero,
NUL at the first element, and count greater than the complete source length.
The independent native reference checks exact original result pointers, all
eight destination elements/guards, complete source preservation and errno.
`wcpncpy` must return the first written NUL or one-past-count position rather
than the destination start. Source mutation and retirement are permitted while
the destination result/copy remains live; destination mutation and retirement
work after its lexical block ends.

Eight static controls keep actual overlap, source-cursor write/retirement,
destination-result write/retirement and exclusive-borrow-form refusals with exact
authored primaries and meaningful keeper names. Four concrete short-output
fixtures keep native source backing in a returned-by-value record, so fatal
exit needs no heap-source cleanup; they preserve the exact output extent failure.
All native executions keep O3/ASan/UBSan, original native results, full output
and original backing. The stock header target owns four shards, with one native
compiler child per staged build. Profile-only base rows deliberately retain
all selected outcomes, and optional rows preserve native header availability.

The typed-zero capability controls use an authored fixture bridge in the existing
project context, before activating any new libc API. They check exact and larger
original destination windows, first zero with trailing source storage, whole wide
integer zero (including nonzero values with zero bytes), empty-string capacity,
short/zero destinations, absent or out-of-view termination, source-before-destination
and repeated relations, original addresses, errno, once-only argument effects,
source call lifetime and destination result lifetime. Fatal runs check exact
source/destination spans and prove the native entry marker was not reached.
The existing counted copies and both original provider origins remain unchanged.

Original unbounded `wcscpy` and independently optional `wcpcpy` use one shared
selector replay fixture across both provider origins. The oracle calls the
selected native API on independent output with original source, then compares
actual result pointer offset, complete output/guards, source and errno. It
retains the destination result while the independent source mutates and retires.
Two original argument effects are observed once in order, including fatal
source/destination bounds; exact authored spans identify the rejected operand.
The generic typed-zero capability controls above continue to own malformed
relations and original source-address transport, avoiding duplicate compiler
capability fixtures in this provider activation. Counted-copy cases are retained.
Runtime coordinates anchor the shared authored fixture and account for the
runner's header/member substitutions; static diagnostic anchors use its staged
main source. Both retain exact primary operand spans.
