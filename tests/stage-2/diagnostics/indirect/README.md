<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Resolved indirect call argument counts

Issue [#1466](https://github.com/wove-lang/wove/issues/1466) reserves reason 33,
`indirect_call_arity`, and public identifier `call.indirect_arity_mismatch`.
The two existing indirect-call arity rejections retain Source 35 and their
original whole-call missing-argument or first-excess-operand spans. The checked
callable signature and actual operand chain provide both counts, including
zero. Result compatibility and target resolution still precede these checks.

A bare target retains its written name and the actual local/parameter binding
name. An interned structural signature never supplies declaration provenance:
identical signatures can originate in unrelated providers. A checked inline fn-ref retains its actual selected function declaration
through #2750 while its message stays unnamed. Other accepted inline targets
contribute counts while omitting unretained names and locations. Neither presentation performs a resolver search or invents a
missing value, deletion or repair. No transient or owned record grows.

The immutable before corpus has 45 programs in both output modes, captured
from reviewed `50787861` final release, whose full tree and embedded providers
match actual master `98619832f4b1b90633043f16568834f11fa89858`. Producer source,
version and hash retain that original attribution. Thirty-three checked arity
failures cover parameters, local/mutable/copied bindings, named aliases,
shadowing, imports and specialized bodies, same-shape providers, accepted
inline/conditional targets, void signatures, UTF-8/physical CRLF, recovery and
long names. Twelve controls preserve other resolution, type, direct-call and
ownership failures and four accepted programs. Arity still precedes argument
descent where the old checker rejected the call before visiting an argument.

The public manifests retain paired check outcomes, separate failed build
publication controls, and real native repairs. Ordinary direct calls and authored
native fixed/variadic signatures remain comparison controls. The selected fn-ref
extension adds only declaration notes to thirteen JSON and eleven human rows,
and declaration evidence to two graph frames; original messages, counts,
primary spans and all unrelated recovery records remain exact.

Standalone packet scenarios overwrite and release all caller,
written-target and declaration buffers before either renderer runs. They
cover zero/missing counts, inline unnamed calls, absent primary or binding
snapshots, unavailable/invalid declaration evidence, another provider,
plain/unknown/invalid contexts and argv locations. Long target names and
escaped UTF-8 paths force allocation growth. Exact, one-byte-short and zero
output capacities, insufficient nesting, sentinel bytes and rerendering after
failed writes protect the existing bounded JSON writer. Make builds this
ordinary-main utility through its shared final release compiler rule.

The unsigned byte-position carry keeps logical argument counts signed while
migrating source spans, byte views and writer capacities to `u32`. Invalid
optional evidence uses an out-of-range unsigned span; it does not restore a
negative byte sentinel. The two ownership controls use unsigned byte-array
indices and retain their original diagnostic precedence and locations.
