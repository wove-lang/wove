# Original counted wide comparisons

`wcsncmp` and optional `wcsncasecmp` take two canonical const-wide cursors and
the original native count. Each original source must be readable through NUL or
the count. No source-view minimum, scan or staged replacement is introduced.
Count zero uses real non-null original backing, including zero-length views of
nonempty storage. Both fixed and owned inputs enter ordinary shared-view test
helpers without copying; those helpers construct the public raw cursors and
call the actual native API. This uses existing capabilities, not a provider
wrapper or compiler extension.

The original probe/casefold loops retain complete native result checks, input
preservation, overlap and evaluation order. Memory comparison keeps its original
array arguments and zero/full-prefix bounds. The new counted cases add
nonterminated count-limited sources, both directions of early-NUL comparison
with a larger count, native maximum count after NUL, original pointer identity,
complete original inputs, exact native signed results and errno. Native
comparison uses the caller's locale; tests do not mutate global locale state.

The old counted comparison bounds cases contained early NUL and were legal
native inputs. Their artificial extent-failure expectations become positive
full-contract cases. The original memory/length/display profile rows remain
byte-exact. Counted loan/type/empty-byte rows now exercise the intended cursor
construction and actual later-operand guard; retained cursor copies also keep
source write/retirement refusals. Native optional profiles and both equivalent
provider origins remain registered in the same stock four-shard group.

Focused issue: #3173. Native prototype-compatibility assertions for the touched
comparisons are replaced by actual native behavior; no C inspection or new
checker/runner is introduced.
