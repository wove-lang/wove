<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native scalar field assignment

The user-authored provider retains native integer identity and C member names
through renamed imports, mutable locals, nested native fields and writable
references. Independent C state checks full-width values, builtin scalars,
volatile storage, hidden canaries, the original object's address, RHS call order
and a RHS that mutates the destination before the final store. C11, C17 and C23
use strict optimized builds, with additional address/undefined-sanitizer runs.

The containing-storage control places the native record in a Wove wrapper,
retains a sibling sentinel, and observes its original embedded address, native
values and RHS mutation through the same independent C oracle under O3/ASan/UBSan.

The scope control ends a shared loan before writing. Rejections retain exact
Wove locations for immutable/shared storage, wrong builtin or nominal alias
values, unknown fields, aggregate replacement, temporary receivers, live named
and call loans and opaque owners. These Wove
failures preserve the complete existing publication snapshot.

Actual C const members, bitfields and missing native members reach Clang. Their
failed builds preserve the previous executable and retain generated C under the
normal native-failure contract. The conversion control advertises an i32 field
backed by an unsigned native member: C's legal assignment conversion succeeds,
confirming that Wove neither audits the bridge nor casts away the actual lvalue.

The Termios provider's separate field-write fixture acquires real terminal
settings, toggles c_lflag locally and through a writable reference, applies and
reads back each change, checks the untouched state against C, and restores both
owned terminals. Both bundled and project providers share that fixture.
