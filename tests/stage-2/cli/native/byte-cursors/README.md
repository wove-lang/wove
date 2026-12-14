<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original byte cursor construction

The native observer compares original addresses without manufacturing a cursor
or dereferencing one-past boundaries. The successful case covers imported nominal
aliases, readonly bytes and native characters, start/interior/end boundaries,
once-only index evaluation, cursor copies and declared-from helpers, both empty
backing states, position round trips, and a certified-null join.

The bounds case uses ordinary and maximum-u32 out-of-range indices. Each must
trap at its authored constructor with empty stdout before the observable native
consumer. Both builds keep strict C17 warnings and ASan/UBSan enabled.

Explicit mutable construction acquires a genuine derived grant before the raw
source operand retires. A copied cursor retains that acquisition's identity;
source writes and rebinding remain rejected until its scope ends. The mutable
runtime factory preserves writable storage and shares the original byte-bound
validation, including a trap before the native consumer for an oversized index.
Opaque native results and ordinary declared-from helpers still retain lifetime
restrictions only; they acquire no writable permission from that annotation.

Checked identity helpers preserve the actual input's cursor/window facts. The
runtime control places the helper after its caller and returns an immutable
copy on one branch and the original parameter on the other. Both native runs
observe the original position. Mutable local and recursive helper controls
separately check complete source acceptance and position refusal; the recursive
control is never executed. The native-position suite keeps an opaque native
source refusal even when a checked identity helper forwards that source.

Focused static cases preserve exact primary authored spans, diagnostic framing,
messages and ownership reasons. They check explicit opt-in, marker validity,
exact index/element/nominal types, source authority, retained loans and escape,
and conservative repeated-range, different-window, ambiguous-join and helper-window
boundaries. They do not freeze generated C names, byte lengths or module counts.

Readonly ranges captured outside repeatable regions retain their exact parent
and once-evaluated bounds. Byte and typed-word controls check original addresses
and initialized reads through these captures. Literal loop captures over stable
incoming or module parents also retain their original site and endpoint proof.
Finite loop-body and loop-condition controls check original addresses, nested
stable parents, descriptor copies and equal joins. Bound bindings, dynamic bounds,
changed owners, unknown parents and distinct capture sites remain unproved; an
earlier cursor cannot identify a later dynamic capture.
Ordinary borrowed-result calls lose exact-window identity while retaining lenders.

The typed read-only opt-in is covered by unrelated native integer and observed
floating aliases plus canonical WChar backing. Original addresses, element stride
and alignment, initialized reads, start/interior/one-past, once-only index capture,
empty/null backing, imported identity, copies and lexical release are checked
under the same strict native flags. Native fixture state has one linked C owner.
A separate normal Clang failure proves that the constructor does not cast away
constness to accept a mutable native destination.

Original constructor bounds trap before the native consumer. Four native runtime
controls inject fixture-owned malformed descriptors to check stride, alignment,
extent multiplication and address overflow before arithmetic. They neither
provide Wove source facts nor expose a pointer construction workaround. Static
cases retain exact primary spans and meaningful named-loan reasons for mutation,
move and old-copy history; type/marker/index/repeated-range/escape and byte-position
boundaries remain explicit. Construction supplies no NUL-termination certificate.
