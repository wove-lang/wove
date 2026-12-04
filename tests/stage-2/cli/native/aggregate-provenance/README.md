<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These cases retain shared byte views directly in heap and fixed arrays, and
through a nonowning `Cursor` in record fields, heap elements, and fixed elements.
The original byte backing precedes and outlives each container. Successful cases
read the original bytes and return 42. The ownership ledger checks exact owner
identities and destruction order; borrowed payloads never destroy their backing.

The negative pairs keep a captured loan alive through the enclosing block,
including after the final use. They reject backing mutation, exclusive access,
move, shorter-lived backing, and movement into an earlier cleanup destination.
A copied heap element can outlive its source container and does not observe later
stores into that container; its original backing remains protected. Other
controls cover copies, aliases, branches, earlier operands, loop conditions,
continue edges, and later iterations. Mutation before the first capture and after
the container's block ends remains valid.

Heap storage keeps occupancy separate from payload ownership. Empty slots are
safe to destroy; initialized slots copy their nonowning payload without destroying
borrowed bytes. Native checks exercise partial initialization, growth, removal,
and the existing vacant and bounds guards. Successful programs use ASan/UBSan.
The three fatal heap guard cases use UBSan, matching the existing optional heap
storage cases: fatal termination deliberately bypasses owner cleanup. The
separate-unit occupied-slot runtime tests additionally exercise these guards with
ASan and explicit process-exit descriptor cleanup.

Scoped aggregate replacement and mutable indexed references remain rejected.
Fixed scoped values require full initialization; no default constructor, new
owning type, or broader parameter/return transport is introduced here.
