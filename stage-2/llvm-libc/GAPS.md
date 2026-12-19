<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native header contracts and gaps

Bundled standard and platform providers expose actual native API names with
all caller-supplied arguments. A provider's presence does not imply complete
header coverage. Declarations remain trusted Wove contracts: Wove checks types,
arity, ownership and lifetimes; Clang processes native headers and emitted calls.
Native availability still depends on the target and feature profile.

Renamed companions and signatures with hidden selector, flags or null operands
have been removed. They must not be relocated into another bridge or library,
retained as disabled declarations, or counted as implemented native APIs.
The language still supports user-authored bridge aliases and fixed operands;
that capability is not a policy for bundled standard header APIs.

## LLVM checklist coverage

Compare the [upstream headers](https://libc.llvm.org/headers/index.html)
with the active target and feature profile. File presence alone does not
establish member coverage.

Every header in the LLVM checklist has a provider. Target availability
and the partial member contracts below still limit coverage.

The `stdio.h`, `string.h` and `wchar.h` providers share the `stddef.h`
declaration of `NULL`. The wide header also forwards `WEOF` from `wctype.h`
and `WCHAR_MIN` and `WCHAR_MAX` from `stdint.h`. Use `limits.h` for
`PTHREAD_STACK_MIN`. The audited `pthread.h` alone supplies that name
only in the glibc extension profiles.

Select pthread attributes, locks, conditions, keys and once controls through
`sys/types.h` with the same ownership rules as `pthread.h`. Barrier types
and spin locks require Linux. `unistd.h` and Darwin `sys/shm.h` forward
`IntPtr` from `stdint.h`. These type exports load the defining provider
only when selected.

With extensions, `sys/types.h` also exports the block counts and sizes
from `sys/stat.h` and `sys/statvfs.h`, `Key` from `sys/ipc.h` and `Id`
from `sys/wait.h`. Its optional `Inode64` shares the `dirent.h` identity
on Linux. `sys/time.h` forwards `DescriptorSet` for `select`. The
`netinet/in.h` provider exports `UInt32` from `arpa/inet.h` for its
byte-order calls and `UInt8` from `stdint.h`.

### Function inventory

The 82-header checklist has 1,124 function rows. Five use declarations
forwarded from another provider. `netinet/in.h` forwards `htonl`, `htons`,
`ntohl` and `ntohs` from `arpa/inet.h`. `sys/time.h` forwards `select`
from `sys/select.h`. A spelling match alone does not establish support
for every target, signature or lifetime.

The 45 unmatched spellings span 15 headers. The C17 extensions profile
exposes addressable declarations for 11 on at least one of the tested
Darwin and x86-64 glibc SDKs. The other 34 were absent on both. In the
middle column an unqualified name was declared on both targets. These
checks establish declaration visibility only. Linkage, types, constants
and partially supported calls are tracked separately.

| Header | Declared on at least one target | Neither target |
| --- | --- | --- |
| `dirent.h` | `readdir_r` | `posix_getdents` |
| `fenv.h` | — | `fe_dec_getround`, `fe_dec_setround` |
| `locale.h` | — | `getlocalename_l` |
| `math.h` | — | `isnanf128`, `isnanf16`, `isnanf80` |
| `mqueue.h` | — | `mq_clockreceive`, `mq_clocksend` |
| `pthread.h` | `pthread_cancel`, `pthread_setcanceltype`, `pthread_testcancel` | `pthread_getstack_np`, `pthread_getthreadid_np`, `pthread_getunique_np` |
| `signal.h` | — | `sig2str`, `str2sig` |
| `stdio.h` | `sprintf`, `vsprintf` | — |
| `stdlib.h` | — | `free_aligned_sized`, `free_sized`, `memalignment`, `strfromd128`, `strfromd32`, `strfromd64`, `strfromf16`, `strtod128`, `strtod32`, `strtod64` |
| `string.h` | — | `strnlen_s` |
| `sys/mman.h` | `remap_file_pages` (glibc) | `posix_mem_offset`, `posix_typed_mem_get_info`, `posix_typed_mem_open` |
| `sys/uio.h` | `process_vm_readv` (glibc), `process_vm_writev` (glibc) | — |
| `termios.h` | — | `tcgetwinsize`, `tcsetwinsize` |
| `unistd.h` | `crypt`, `encrypt` (Darwin) | `posix_close` |
| `wchar.h` | — | `wcstod128`, `wcstod32`, `wcstod64` |

### Partial native contracts

A saved immutable status can establish a record write for the same
destination on every incoming path. For example, check a zero result
from `sigaction` before reading the flags or a positive result from
`sigtimedwait` before reading the signal number. Retrying the write
invalidates the original status even when the retry fails. This proof
does not extend to pointer results backed by separate storage.

Linux `fopencookie` accepts a static or null cookie and an explicit
`cookie_io_functions_t` table. The seek callback reads and updates the
original `off64_t` through an exclusive reference. The read callback may initialize a
contiguous output prefix and the write callback may inspect the original
input bytes within its declared size. A mutable caller-owned cookie with
retained state still needs a lifetime and synchronization proof.

`pthread_atfork` accepts three independently nullable handlers. All three
roles currently require the same restricted async-signal-safe call graph,
including prepare and parent. More general callback bodies remain open.

Linux `pkey_alloc`, `pkey_get`, `pkey_set` and `pkey_free` use a local
integer obligation. Rights apply to the calling thread. `pkey_mprotect`
retains one key per mapping and one mapping per key until successful
whole-region release, even if the protection change reports failure.
Reassociation and multiple mappings per key remain unsupported. For `mincore`, bind the result
of `getpagesize` in an immutable local before the call. The original mapping
bounds the byte range. The output requires one native `Residency` element
per complete or partial page (Darwin `char`, Linux `unsigned char`).
Linux `mremap` accepts a complete live mapping, nonzero sizes and either
zero flags or `MREMAP_MAYMOVE`. Fixed destinations, copying with an old
size of zero and keeping the old range need additional ownership rules
for replacement, aliasing and possible partial completion.
Linux deprecates `remap_file_pages`. Its [emulation](https://github.com/torvalds/linux/blob/v6.6/mm/mmap.c#L2831-L2837)
uses fixed replacement. Linux 6.6 [unmaps the old interval](https://github.com/torvalds/linux/blob/v6.6/mm/mmap.c#L2527-L2536)
before [fallible allocation and file mapping](https://github.com/torvalds/linux/blob/v6.6/mm/mmap.c#L2585-L2605).
Failure can leave a hole that a subsequent allocation reuses. Whole-region
cleanup could then unmap that allocation. The current mapping owner cannot
represent such a failure or discharge only the surviving ranges.

`sys/time.h` also exposes `timercmp` where available. Its third argument
is a literal comparison token. Use `<` and `>` for portable calls because
some targets implement `>=`, `<=` and `==` inconsistently.

Five rows share callable declarations. `sys/time.h` re-exports `select`
from `sys/select.h`. `netinet/in.h` re-exports `htonl`, `htons`, `ntohl`
and `ntohs` from `arpa/inet.h`. These count once each in the name audit.
`getentropy` is available through
`sys/random.h` on both targets and through `unistd.h` on Linux.

On Linux, `ctype.h`, `langinfo.h`, `monetary.h`, `stdlib.h`, `string.h`,
`strings.h`, `time.h`, `wchar.h` and `wctype.h` export `Locale` as an alias
of the `locale.h` owner. Rename imports with `as` to avoid local collisions.
The staged glibc headers expose `locale_t` in POSIX, X/Open and extension
profiles, except that `stdlib.h` requires extensions. None of the nine
standalone Darwin headers exposed the type in those profiles.

Use `Stamp` from `semaphore.h` or `sys/select.h` and `Clock` from `pthread.h`
with `time.h` calls. `Time` from `sys/select.h` or `utime.h` has the same
identity as `time_t` from `time.h`. Linux also exports `Clock` in
`semaphore.h`, `Time` in `sched.h`, `Pid` in `time.h` and `Stamp` in
`poll.h`, `sched.h`, `sys/sem.h` and `sys/socket.h`. The staged glibc
`poll.h`, `sys/sem.h` and `sys/socket.h` expose the record under extensions.

The native `pthread_once` and Linux `call_once` controls use one static
object per module binding and the actual native initializer. These calls
do not enable retained callbacks or cancellation.

POSIX and Linux C11 create, join and detach require explicit discharge of
each successful launch. Pass null or proven joinable attributes for POSIX creation.
Use null or a direct static string literal for a raw receiver. Both also accept a mutable local
or an exclusive parameter of a Send record. The receiver returns `void`
for POSIX or `i32` for C11. An indexed
loan from a mutable local heap array pins the entire owner. The address remains exclusive until a
failed create or successful join. Such a launch cannot detach.
A successful launch into a local heap array can also transfer the right and its
array into a checked retained record. Its cleanup must join before freeing storage. An entry reached exclusively through checked payload
edges can copy its nullable input with `native:copy-cstr`. POSIX entries return null and joins take a null result pointer.
C11 joins can write an integer result on success. The native `thrd_start_t` and
`tss_dtor_t` types select checked thread callbacks. The destructor may
also be null. Neither type grants indirect invocation or storage. Both operands of
`pthread_equal` and `thrd_equal` accept a live joinable slot directly.
Successful join or detach ends this permission. Escaping payloads, raw
pointer results, cancellation and escaping identity conversions still
need separate lifetime and ownership proofs.

A raw entry can terminate with `pthread_exit null` or Linux `thrd_exit`
with an integer status when all callers have finished cleanup. The joining
thread still owns its join or detach obligation. For deferred cancellation,
`pthread_setcancelstate` accepts a checked disable and matching restoration.
Arbitrary enabling, `pthread_cancel`, `pthread_setcanceltype` and `pthread_testcancel`
need a separate proof for pending cancellation, re-enabling delivery,
native cancellation points and cleanup handlers. Asynchronous cancellation
also needs safety at every interruptible instruction.

The socket providers expose caller-owned generic, IPv4, IPv6 and Unix
addresses, linger settings, Linux credentials, packet information, IPv4
options and fixed multicast requests. Fill family, network-order values
and any Darwin length fields explicitly. `bind`, `connect`, `sendto` and
`getnameinfo` accept shared IPv4, IPv6 and Unix pathname records with the same
local’s full byte size converted to `SockLen`, or a live resolver pair.
Unix pathname callers can also pass the same address's direct `SUN_LEN`
measurement converted to `SockLen`. Use `AF_UNIX`, a nonempty terminated
`sun_path` and on Darwin set `sun_len` to the supplied count. The glibc
numeric service query returns the pathname. Darwin returns `EAI_FAMILY` for that query. Other partial lengths, unnamed and binary
abstract addresses and arbitrary generic storage stay gated. The storage in
group requests stays opaque. Variable-length source filters, control
message tails and interpretation of truncated output remain unsupported.

Socket messages use `sendmsg` and `recvmsg` on both targets and
`sendmmsg` and `recvmmsg` under Linux extensions. Supply initialized fixed
vectors and an aligned initialized byte window for the optional address.
The address count is checked on each call. Only completed rows have fresh
results, limited to the submitted capacity even after truncation. Typed
address projections, ancillary data, descriptor passing and retained or
asynchronous payloads remain unsupported. Supply null and zero for control.

POSIX and C11 thread-specific keys support checked direct destructors
or null. Both accept static literal payloads and
immediate presence tests. Dynamic payload lifetimes and typed access
through the returned pointer still require additional contracts.

Narrow and wide formatted output, including `asprintf`, `dprintf` and
`syslog`, accepts promoted scalars and synchronous terminated copies
of shared native integer views such as `Char` and `WChar`. Callers match formats to
supported operands and check signed results before using output. `openlog` accepts null or a static identifier.
`syslog` takes the raw narrow format. The six narrow and wide
scanning functions support initialized scalar outputs only. Buffer,
allocation and pointer conversions and other variadic arguments remain
open. `vprintf`, `vfprintf`, `vdprintf`, `vsnprintf`, `vasprintf`,
`vscanf`, `vfscanf`, `vsscanf`, `vwprintf`, `vfwprintf`, `vswprintf`,
`vwscanf`, `vfwscanf`, `vswscanf` and `vsyslog` accept an active
`va_list` directly from an exported parameter once per path. The native
caller supplies compatible arguments and owns list cleanup. `sprintf`
and `vsprintf` lack a proven output bound. Wove-side list creation and
copying remain open.

| Remaining families | Examples and shared prerequisites |
| --- | --- |
| `sched.h` | Linux `CPU_ALLOC`, `CPU_ALLOC_SIZE` and `CPU_FREE` preserve logical bit counts separately from rounded bytes. All nine `CPU_*_S` macros accept fixed records or checked allocations. All six scheduler and pthread affinity operations accept fixed prefixes or dynamic masks. Dynamic outputs require whole words and a checked zero status. Linux x86-64 and AArch64 support the four-argument glibc `clone` with `SIGCHLD`, a checked asynchronous entry, an aligned allocation end and null payload. The caller sizes the stack and reaps the child. Shared resources, other flags and optional tails remain unsupported. |
| `pthread.h`, `threads.h`, `semaphore.h` | Escaping payloads, caller-supplied stacks, detached creation, escaping identities and concurrent or repeated lock ownership. |
| `sys/mman.h`, `sys/uio.h`, `sys/socket.h` | Partial remapping, remote address spaces and ancillary data. |
| `stdio.h`, `stdlib.h`, `string.h`, `wchar.h`, `wctype.h`, `syslog.h` | Format and scan arguments, stream and buffer ownership, stateful cursors and locale-associated descriptors. Darwin null locale descriptors need a static source. |
| `dirent.h`, `dlfcn.h`, `search.h`, `signal.h`, `unistd.h` | Callback types, nested allocations, loader lifetimes, retained signal state and process-global parsing state. |
| `time.h`, `locale.h`, `mqueue.h` | Retained timer and message queue pointer payloads, retained `uselocale` handles and previous-handle provenance. |
| `fenv.h`, `math.h`, `termios.h` | Decimal rounding, width-specific classification and window-size calls depend on target declarations. Generic `isnan` does not export the individual names. |

`getline` and `getdelim` accept a reusable native allocation slot and the
caller's actual mutable capacity. `asprintf` accepts an empty slot and the
existing raw variadic argument forms. The native format must match the
supplied types. The bindings preserve signed counts, embedded zero bytes and
cleanup after failed line reads. `vasprintf` requires the same empty output slot and publishes
the allocation on a nonnegative result. Allocated byte and memory-stream
results accept `u32` or `u64` element indices after success. The separate
`u32` length report remains checked. Direct allocation views and unsupported
format operands remain open.

<a id="tokenizer-state"></a>

The caller-managed `strtok_r` and `wcstok` slots keep their input exclusive
until a proven null result or scope exit. A direct test or a null test on the
immutable one-operand string copy of the latest result permits continuation
only on the present edge. The wide input is checked in place for a whole
zero element before starting. Explicit copies of first and resumed wide tokens retain the original
WChar element identity and distinguish empty text from null.
`strsep` retains its mutable cursor loan and distinguishes empty fields from
null. Cursor construction checks for a NUL in the remaining bytes.
Ambient `strtok` accepts a private writable static literal and explicit null
continuations after a present result. Repeated visits reuse mutated storage.
Callers must exclude concurrent and reentrant users of the saved position.
Transient inputs and escaping token pointers remain unsupported.

Select exactly one `strerror_r` contract with `--define strerror_r_posix`
or `--define strerror_r_gnu` and matching native feature flags. POSIX returns
status. GNU requires positive capacity and the actual pointer keeps the buffer
borrowed even when the message uses static storage. Automatic signature
selection remains unavailable.
`strnlen_s` depends on the optional bounds-checking interfaces.

The `msgctl` and `shmctl` bindings cover `IPC_STAT` and `IPC_SET` with
mutable native records and `IPC_RMID` with explicit null. Inspect status
only after successful retrieval. Supply initialized permissions and queue
limits for updates. On Linux, pass a table index and writable status to
`msgctl` with `MSG_STAT` or `MSG_STAT_ANY`, or to `shmctl` with `SHM_STAT` or
`SHM_STAT_ANY`. Success returns the queue or segment identifier.
`SHM_LOCK` and `SHM_UNLOCK` take a segment identifier and explicit null.
For Linux `shmctl`, use `SegmentLimits` for `IPC_INFO` and `SegmentUsage`
for `SHM_INFO`. Read fields only after a nonnegative result. For Linux
[`msgctl`](https://man7.org/linux/man-pages/man2/msgctl.2.html), pass a direct
mutable loan of a `QueueInfo` local for `IPC_INFO` or `MSG_INFO`. Its
`max_align_t` alignment accommodates the `struct msqid_ds *` carrier on
x86-64 glibc. Clang checks the actual object alignment. Read only on
nonnegative status. For `MSG_INFO`, `msgpool`, `msgmap` and `msgtql` report
queue count, message count and payload bytes respectively.
Semaphore command constants do not supply a `union semun` operand.
The tested SDKs do not expose the `SHM_HUGE_*` size selectors through
`sys/shm.h`. Read `SHMLBA` as a losslessly converted native expression
on each target. The tested headers do not define `SHM_FAILED`.
Use `MAP_FAILED` and `SEM_FAILED` only
in direct equality or inequality comparisons with a matching owner. These
compare native addresses, including failed acquisitions. Use `.is-null`
to check whether an owner is live.
The `shmat` and `shmdt` bindings keep attachment cleanup separate from
segment removal. Explicit null selects a system-chosen address. Linux
`SHM_REMAP` is refused before entry.

`msgsnd` and `msgrcv` use a native `long` followed immediately by the payload.
Supply a positive message type for sends. The byte count excludes the type.
A successful zero-length receive still publishes the type. Failure invalidates
the destination, including any previous message. The queue identifier and
`IPC_RMID` remain the caller's responsibility.

Linux `sigwaitinfo` and `sigtimedwait` write optional `WaitInfo` storage.
A proven positive result permits `psiginfo` and reads of `si_signo`,
`si_errno` and `si_code` on that local. Signal-dependent union fields
remain inaccessible. Both targets offer legacy signal mask,
disposition and restart calls under extension profiles. Neither tested SDK
exposes `sig2str` or `str2sig`. Linux `sigqueue` accepts a direct
integer `sival_int` initializer by value. Pointer payloads, callback
dispositions and retained alternate stacks still need lifetime contracts.

Extension profiles expose the fixed `ifr_name` array of `struct ifreq`.
Its request-dependent union remains unavailable. Darwin also supplies
`struct winsize` in `<termios.h>`. The staged glibc terminal header alone
does not supply this record.

The Linux bridge declares `isnanf` and `isnanl` with native integer results.
On the staged glibc SDK only the extensions profile exposes these names
in C11, C17 and C23. Darwin exposes neither in the tested profiles.
Neither SDK exposes `isnanf16`, `isnanf80` or `isnanf128` in those profiles.
Generic `isnan` remains a separate macro. Clang controls availability
under the selected flags and SDK. The staged glibc target also exposes
`sem_clockwait`, while Darwin exposes `wcslcat` and `wcslcpy`.

### Stateful stdlib functions

The C17 extension profiles on the tested Darwin SDK and glibc sysroot
both expose `getsubopt`, `initstate` and `setstate`. Linux `getsubopt` lends
the value from the incoming option storage. Clear the output and all its
aliases before advancing again. An unknown option on glibc returns the
whole token through the value slot. Darwin can retain a pointer in
`suboptarg` and needs a loan for that global beyond the call.

Use `initstate` once per executable-entry process object. Its caller supplies
at least eight bytes within the aligned array. Linux can return a non-null
previous state on a size error, so the bound is checked before native entry.
Only a non-null result for that object permits `setstate`. Both calls preserve
the previous pointer for direct presence tests. Its provenance and remaining
lifetime are unknown, so reading or restoring arbitrary foreign state through
that pointer remains unsupported. Serialize all generator users including
foreign code. None of these objects can be freed or unloaded before process exit.

Darwin `setkey` requires a readable array of at least 64 native
characters containing individual zero or one values. Serialize access to
its global key state.

### Socket and IP selectors

`netinet/in.h` and `sys/socket.h` expose optional integer constants for
IP and IPv6 options, multicast, socket options and message flags. Each
name depends on the selected header profile. Neither tested SDK exposes
`IPV6_FLOWINFO`, `IP_LOCAL_PORT_RANGE`, `MSG_CMSG_CLOFORK` or `SOCK_CLOFORK`.
`IN6ADDR_ANY_INIT` and `IN6ADDR_LOOPBACK_INIT` initialize independent IPv6
values. Only the original `in6addr_any` and `in6addr_loopback` objects
lend native global storage. The public [`s6_addr` array](https://man7.org/linux/man-pages/man0/netinet_in.h.0p.html)
uses the native field extent. Read its network-order bytes on a named value
and write them on a mutable local. Private union members remain hidden.
`CMSG_LEN` and `CMSG_SPACE` compute native sizes
for a caller-supplied representable payload length. Neither establishes
buffer capacity, initialized bytes or a right to transfer descriptors.
Darwin exposes the fixed fields of `struct cmsghdr`. The glibc record has
a flexible tail and needs restrictions on nesting and arrays before use.
`CMSG_DATA`, `CMSG_FIRSTHDR` and `CMSG_NXTHDR` still need an aligned
ancillary buffer, validated extents and loans for interior pointers.

`getsockopt` and `setsockopt` accept a native `Linger` for `SO_LINGER`
and a `Timeval` for `SO_RCVTIMEO` or `SO_SNDTIMEO` under `SOL_SOCKET`.
Both the level and the option may be immutable local aliases of the
declared constants. Matching integer values alone cannot select storage.
For native `int` options, use `OptionInt` with a declared level and name.
`SO_TYPE`, `SO_ERROR`, `SO_ACCEPTCONN`, `SO_DOMAIN` and `SO_PROTOCOL`
have typed query forms only where available. Both targets support
`SO_TIMESTAMP` and reading `SO_SNDLOWAT`. Only Darwin supports setting
`SO_SNDLOWAT` and using `SO_NOSIGPIPE`. Linux supports `SO_PASSCRED` and
querying `SO_PEERCRED` into `Credentials` (native `struct ucred`).
Enabling a switch does not provide ancillary message access.
Both records and native integers require their exact byte size on entry.
Check status and the returned length before interpreting the result.
Import the selectors from `netinet/in.h` to use `OptionInt` with
`IPPROTO_IP` and `IP_TTL` or `IP_TOS`, or with `IPPROTO_IPV6` and
`IPV6_UNICAST_HOPS`, `IPV6_MULTICAST_HOPS`, `IPV6_V6ONLY` or `IPV6_TCLASS`.
Use `MulticastOption` for `IP_MULTICAST_TTL` and `IP_MULTICAST_LOOP`
(unsigned char on Darwin, int on Linux). `IP_RECVTTL`, `IP_RECVTOS`,
`IP_PKTINFO` and `IP_RECVOPTS` take `OptionInt`. These switches do
not expose ancillary messages to Wove.
Use `IPv4` from `netinet/in.h` with `IP_MULTICAST_IF`. IPv6 multicast
interface and loopback options take `OptionUInt`. `IPV6_RECVTCLASS`,
`IPV6_RECVPKTINFO` and `IPV6_RECVHOPLIMIT` take `OptionInt` where present.
Enabling receipt does not provide access to ancillary buffers.
For `setsockopt`, use the same provider for the selectors and the record.
IPv4 add/drop membership takes `Membership4`. Source-specific add/drop
and block/unblock take `SourceMembership4`. IPv6 join/leave takes
`Membership6`. On Linux, add/drop membership also takes
`IndexedMembership4`. For `IP_MULTICAST_IF`, the setter also accepts
`IndexedMembership4` on both targets and `Membership4` on Linux.
The getter still takes only `IPv4`. Opaque variants have no typed row.
Linux also accepts the `IPV6_ADD_MEMBERSHIP` and `IPV6_DROP_MEMBERSHIP`
spellings for `Membership6`. Linux `OptionInt` rows include
`IP_MTU_DISCOVER`, `IP_MULTICAST_ALL`, `IP_FREEBIND`,
`IP_BIND_ADDRESS_NO_PORT`, `IP_RECVERR`, `IP_RECVORIGDSTADDR`,
`IP_PASSSEC`, `IPV6_MTU`, `IPV6_MTU_DISCOVER` and `IPV6_RECVERR`.
`IP_MTU` is query-only. Path MTU queries need a connected socket.
For TCP options, import `IPPROTO_TCP` from `netinet/in.h` and the option
from `netinet/tcp.h`. Both calls accept `OptionInt` for `TCP_NODELAY`,
`TCP_MAXSEG`, `TCP_KEEPINTVL` and `TCP_KEEPCNT`. For the keepalive idle
time use `TCP_KEEPALIVE` on Darwin and `TCP_KEEPIDLE` on Linux.
Other options retain the explicit byte view contract.

### File status timestamps

`<sys/stat.h>` exposes `st_atime`, `st_mtime` and `st_ctime` as read-only
seconds on `Stat` and Linux `Stat64`. Darwin also exposes `st_birthtime`
through `st_birthtimespec`. These aliases have no independent storage.
Use the target's timestamp record to write seconds where available.

On glibc, X/Open 2008 and GNU profiles provide `st_atim`, `st_mtim` and
`st_ctim`. Older X/Open profiles expose separate `st_atimensec`,
`st_mtimensec` and `st_ctimensec` members of type `FileNanoseconds`.
The explicit large-file record requires large-file support as well.
Clang diagnoses projections absent from the selected profile.

### Signal dispositions

On profiles exposing `sig_t`, `signal` and `sigset` admit only `SIG_DFL`
and `SIG_IGN`, plus `SIG_HOLD` for `sigset`. Their return can be compared
with `SIG_ERR` and other native values. Unknown prior handlers cannot be
invoked or installed. `sigaction` and `sigaltstack` accept an explicit null
request for queries. Successful queries expose `sa_flags` and `ss_flags`.
Installing an action requires callback lifetimes and the action union.
Changing the alternate stack requires stable backing through deactivation.
Neither tested C17
extension profile declared `sig2str` or `str2sig`.

### POSIX timers

Linux `time.h` provides `timer_create`, `timer_gettime`, `timer_settime`,
`timer_getoverrun` and `timer_delete`. The initialized identifier can be
zero. A null notification selects the native signal default. A supplied
record accepts `SIGEV_NONE` or `SIGEV_SIGNAL` with an explicit signal number
and `TimerValue` integer arm. For `SIGEV_THREAD` supply the integer arm, a
checked direct callback and explicit null attributes. Code must stay
loaded through late or overlapping delivery. Pointer payloads and custom
attributes remain unsupported. Registration is link-tested only for
thread notifications. Tests exercise delivery with a joined fixture thread,
without scheduling a live notification. Darwin lacks the POSIX
timer family in the tested SDK.

### Streams and temporary names

`popen` returns a distinct pipe owner. Shared file operations borrow
it, and `pclose` alone consumes it. `tempnam` returns native allocated
text. `tmpnam` requires either an explicit null or caller storage of at
least `L_tmpnam` bytes. With caller storage, the direct result supports a bounded `native:copy-cstr`. With null, the recycled result is presence-only.
Neither API reserves a path.

`fmemopen`, `setbuf` and `setvbuf` keep supplied arrays exclusive until
close. Configuration requires a directly acquired fresh handle. Both
`open_memstream` and `open_wmemstream` keep the two original output slots
through close. Only successful close publishes a bounded allocation for
byte or native wide reads. Reopening and transferring retained handles,
using intermediate flush results, reconfiguration after a failed attempt
and borrowing derived or incoming storage remain unsupported.

### Thread attributes

Thread, mutex, condition variable and read-write lock attributes use
noncopyable native storage. Linux also exposes barrier attributes,
`pthread_getattr_np`, condition clock selection, mutex robustness and
read-write lock preference. Only successful initialization permits access
and destruction. The scalar guard and stack sizes do not transfer storage.
For `pthread_create`, pass null or borrow a local after a successful
`pthread_attr_init`. Shared getters and the scalar size and scheduling
setters preserve joinability. A detach-state setter revokes that proof.
On the original initialized object, a proven zero result from
`pthread_attr_setdetachstate` with direct `PTHREAD_CREATE_JOINABLE` restores
it. Unknown exclusive access loses the origin and a missing proof on any
incoming path prevents creation. Stack reservations remain independent. A snapshot of a running thread cannot supply creation attributes.
Linux `pthread_attr_getstack` accepts a local snapshot after a proven zero
return from `pthread_getattr_np`. A successful query permits an opaque
address presence test and a byte count. Plain `pthread_attr_init` supplies
no stack address. Exclusive mutation invalidates the query permission.
Darwin lacks the qualifying initializer. `pthread_attr_setstack` accepts a
successful `posix_memalign` allocation with its original immutable
`<stddef.h>` byte count and a captured `getpagesize` result. The stack
stays reserved after a failed launch or a successful join until successful
attribute destruction. In-place replacement, detach, concurrent reuse,
automatic guard pages and other allocation sources remain unsupported.

Local POSIX and C11 mutexes, condition variables and POSIX read-write
locks use stable initialized storage. Linux also exposes private spin
locks and barriers. A single outstanding acquisition is supported per
owner. Recursive or multiple read holds, sharing between threads or
processes, cancellation during a wait and module-level lock initializers
remain unsupported. Local mutable bindings accept `PTHREAD_MUTEX_INITIALIZER`,
`PTHREAD_COND_INITIALIZER` and `PTHREAD_RWLOCK_INITIALIZER` in place. A caller selecting attributes must ensure private storage
and meet native initialization and deadline requirements. Linux robust
mutex acquisition includes `EOWNERDEAD`. Repair is the caller's duty.
A POSIX condition wait preserves the hold on timeout and drops it on
Linux `ENOTRECOVERABLE`. Barrier waits preserve the serial result
without establishing a lock hold.

### Network, protocol and service databases

On glibc, `getprotoent_r`, `getprotobyname_r`, `getprotobynumber_r`,
`getservent_r`, `getservbyname_r` and `getservbyport_r` write a caller-owned
`ProtocolResult` or `ServiceResult`. Check for zero status before testing
absence. Names and aliases borrow both the entry and the supplied bytes.
Ports stay in network byte order. The protocol filter may be null. Serialize
enumeration and close its shared cursor even when the lookup fails.

`getnetent_r`, `getnetbyname_r` and `getnetbyaddr_r` additionally require
a mutable resolver error after the `NetworkResult` slot. Network numbers
use host byte order.

On glibc, `gethostent_r`, `gethostbyname_r`, `gethostbyname2_r` and
`gethostbyaddr_r` use the same trailing resolver error and a separate
`HostResult`. Check the status and the result before reading the canonical
name, address family or byte length. The binary address input uses the
caller's `SockLen`, independently of the scratch capacity. An
`AF_INET` or `AF_INET6` selection through the original constant, an import
alias or an immutable local chain also accepts
a shared `IPv4` or `IPv6` record respectively. Its explicit byte count
must equal the native size before entry. Computed families retain the
bounded byte form. Read `h_aliases` as a
bounded string table and `h_addr_list` as fixed-width byte rows. Each
address borrows the original record and scratch storage for exactly
`h_length` bytes. Raw forwarding of this record remains unsupported.

### Recycled calendar, locale and login records

`asctime`, `ctime`, `gmtime`, `localtime`, `getdate`, `setlocale`,
`localeconv`, `getutxent`, `getutxid`, `getutxline` and `pututxline`
return native pointers usable only for immediate presence tests. Neither
retention nor copying is supported without exclusion of competing changes.
Callers must synchronize access to shared state, including `tzset`,
`getdate_err`, locale changes and the login database cursor. Use caller
storage with the reentrant time calls where available. Linux `getdate_r`
reports status directly. Only success supplies a readable calendar.
Neither staged SDK exposes the reentrant `utmpx` lookup variants. Caller-owned
records expose `ut_type`, `ut_pid` and the native arrays `ut_user`, `ut_line`,
`ut_id` and `ut_host`. Their capacities come from each target field and include
every element. None of these arrays guarantees a trailing NUL.

The `ut_tv` field uses `LoginTime`. Clang derives its type, `LoginSeconds`
and `LoginMicros` directly from the native members. In particular, glibc
can store narrower seconds than `struct timeval`. Linux also exposes
`ut_session` and the native signed words of `ut_addr_v6`. On glibc with GNU extensions,
`LoginExit` exposes the optional `ut_exit.e_termination` and `ut_exit.e_exit`
members. Strict profiles can still use the rest of the record. Clang
diagnoses access to unavailable members.

### Target-specific providers

* [stdfix.h](https://libc.llvm.org/headers/stdfix.html) requires a compiler
  with fixed-point support (Clang `-ffixed-point`), a public header and
  matching library. The provider uses distinct nominal values for each
  width, signedness and saturation mode. Bit conversions preserve the native
  scale. The three generic macros take explicit specializations. LLVM
  22.1.8 exposes `lkbits` with a `uint_ulr_t` operand and omits `sqrtulk`,
  which is optional. Fixed-point arithmetic and numeric conversions outside
  the native API remain unsupported.
  The Darwin SDK and staged Linux sysroot lack this header. The
  [LLVM Bookworm amd64 packages](https://apt.llvm.org/) for
  `libllvmlibc-22-dev` 22.1.8 and `libllvmlibc-23-dev` 23.1.8 supply
  library symbols without the public header. Isolated verification used
  LLVM 22.1.8’s official `libc.include.stdfix.__generated_hdr__` output,
  the matching Linux x86-64 archive and native arm64 Darwin objects.

* [setjmp.h](https://libc.llvm.org/headers/setjmp.html) binds the standard
  pair, the signal-mask pair and the platform underscore variants where
  available. Each pair uses a distinct nominal environment, including
  the two that share `jmp_buf`. The caller saves a noncopyable local in an
  `if` condition. A transfer must be the first statement of the initial
  arm and cannot skip owner cleanup. Cross-frame exits, intervening work,
  more general controlling expressions, jumps from signal handlers and
  transfers that require analysis of modified nonvolatile locals remain
  unsupported.

* [aio.h](https://libc.llvm.org/headers/aio.html) exposes the eight POSIX
  calls and their cancellation, mode and operation constants on Darwin and
  Linux. Linux large-file profiles also expose the eight explicit `64`
  calls with distinct `Request64`, `Slot64` and `Observer64` types and
  the `Offset64` identity from `sys/types.h`. Link with `--ldlib=rt` on
  Linux. Use named requests, valid byte
  counts and stable buffers. The caller must keep file descriptors valid.
  On glibc, pass a complete `Tuning` record to
  [`aio_init`](https://man7.org/linux/man-pages/man3/aio_init.3.html)
  before other asynchronous I/O calls for the process-wide hints to take
  effect. Initialize the unused fields to zero. The call returns void.
  Fixed lists require known member selectors and a proven submission count.
  Use an i32 literal prefix or the checked i32 length of the submitted
  list itself. Both permit immutable local aliases.
  List operations and the ignored notification mode also admit immutable
  aliases of constants from the same provider as the submission function.
  On partial failure each possible submission remains pinned. Returning
  after partial failure still needs proof of individual acceptance and
  non-submission. Use `SIGEV_NONE` without a payload or `SIGEV_SIGNAL`
  with an explicit signal number and integer `EventValue`. Notification
  selectors must originate in `<signal.h>`, including through immutable aliases.
  Only active requests and a non-ignored list notification require this proof.
  Compare a poll against `EINPROGRESS` from `<errno.h>` or an immutable
  alias of that declaration before collecting a completed request.
  `SIGEV_THREAD` requires the integer arm, a checked callback and null
  attributes. Delivery never releases the request, its backing or the
  list attachment. Collect every accepted result independently.
  Darwin `aio_readv` and `aio_writev` use a separate `VectorRequest` with
  the native descriptor array and count. Poll, cancel and collect that
  same local. Vector wait and submission lists, dynamic selectors, pointer
  payloads and non-null attributes remain outstanding.

* [complex.h](https://libc.llvm.org/headers/complex.html) covers the standard
  float, double and long double function families using the native `complex`
  type specifier. `I` and `_Complex_I` retain their expression types. The
  component constructors and version constant depend on the selected header.
  LLVM's extended float16 and float128 complex typedefs, constructors and
  functions require corresponding target declarations and native real types.
* [iconv.h](https://libc.llvm.org/headers/iconv.html) provides POSIX
  `iconv_open`, `iconv` and `iconv_close` on Linux and Darwin. Link with
  `--ldlib=iconv` on Darwin. The caller supplies nullable slots and valid
  remaining byte counts. Darwin exposes `iconvctl` with a mutable native
  `Control` integer for `ICONV_TRIVIALP` and the get/set pairs for
  transliteration, discarding illegal sequences and reporting invalid
  sequences. Use a named request and check status before reading a query
  result. Darwin `iconvlist` passes the original count, nullable name table
  and caller context to a synchronous visitor. Test presence before copying
  individual names with `(native:copy-cstr names index)`. Supply an exclusive
  scalar context or specialize with `HookData` and pass explicit `null`.
  For `ICONV_SET_HOOKS`, supply a complete mutable `Hooks` table before
  opening the converter. Both callbacks may be null. The data operand must
  be explicit null. Every submitted table stays borrowed until close,
  including on failed replacement. `ICONV_SET_FALLBACKS` accepts explicit
  null to clear fallbacks. Installing a non-null fallback table still needs
  support for nested callback signatures.
  Darwin `iconv_open_into` accepts caller-owned descriptor storage. In a
  native probe, closing the address of an automatic `iconv_allocation_t`
  with `iconv_close` attempted to free that storage. A matching storage
  and release contract is required. The Darwin SDK's `iconv_canonicalize`
  documentation describes an unchanged canonical input and null for an
  unknown encoding. The tested implementation returned a distinct empty
  string for both `UTF-8` and an unknown name. Its result lifetime and
  absence contract remain unresolved.
* [ndbm.h](https://libc.llvm.org/headers/ndbm.html) uses Darwin's original
  `datum` fields and handle lifetime. Darwin declares `dbm_forder` but the
  system linker reports an undefined symbol. The Linux system include set
  lacks `ndbm.h`. Third-party compatibility libraries need their own ABI and
  linkage profile. The caller must supply valid binary pointer/count pairs.

* `nl_types.h` preserves the `(nl_catd)-1` failure value. A live catalog
  and the caller's terminated fallback are both required through consumption
  of `catgets`. Use `native:copy-cstr` for text needed after close.
* `pwd.h` and `grp.h` expose the integer status and final caller-owned
  pointer slot for `getpwuid_r`, `getpwnam_r`, `getgrgid_r`, `getgrnam_r`,
  glibc `getpwent_r`, `getgrent_r`, `fgetgrent_r` and Darwin `getgruuid_r`.
  Use a mutable `PasswdResult` or `GroupResult` and check zero status before
  testing absence or unwrapping. Saved status values do not prove readiness.
  On Darwin the present caller-backed `Passwd` view also exposes read-only
  `pw_change` and `pw_expire` values of type `Time` from `time.h`. Its nullable
  `pw_class` uses the same bounded scratch storage as the portable text fields.
* Direct `getpwnam`,
  `getpwuid` and `getpwent` return nullable pointers. Darwin callers may
  explicitly copy the portable ID and text fields. Linux still needs
  exclusion for shared reads. Darwin-specific password record extensions
  remain outside the portable copy layout.

## Resolver and interface lists

`getaddrinfo` accepts nullable node, service and hints and publishes an
`Addresses` owner only on zero status. `if_nameindex` returns the nullable
`Interfaces` owner. The respective release operations consume the original
heads. Borrowed loops follow `ai_next` to null for addresses or stop before
the first zero `if_index` for interfaces. Callers may explicitly copy `if_name` or
the nullable `ai_canonname` while the entry is live. `getnameinfo`, `bind`,
`connect` and `sendto` accept `ai_addr` and `ai_addrlen` from the same
entry. `getnameinfo` checks each optional output against its own native
capacity. A connected `sendto` can take null with zero address length.

`accept`, Linux `accept4`, `getsockname`, `getpeername` and `recvfrom`
write into aligned `SocketStorage` through the caller's in/out
`SockLen`. A returned length can exceed the supplied capacity.
Read `ss_family` or Darwin's `ss_len` on the same local after a
proven zero return from `getsockname` or `getpeername`, or a nonnegative
return from `accept` or `accept4` with a supplied output pair. Close a
successful descriptor even when the pair was omitted.
The complete field must fit both the original offer and the
returned length. Changing the length later cannot extend that prefix.
A complete IPv4 or IPv6 result can also be passed as `&address` with
its explicit reported count to `getnameinfo`, `bind`, `connect` or `sendto`.
The original offer must cover the entire result. The native family selects
the exact address size, and Darwin also checks `ss_len`. Truncated, Unix
and unknown families cannot be forwarded.
Other writers invalidate the result. In particular, a successful
`recvfrom` need not supply an address. Byte reads and
family-specific address projections remain unsupported. Message vectors
have separate payload bounds and no ancillary storage.
`struct ifreq` requires support for request-dependent union members.

The host, network, protocol and
service database pointers allow immediate presence tests only. Reading or
copying recycled records requires exclusion of competing lookups and bounds
for nested aliases and addresses.

## Native values still replaced by snapshots

No bundled function result uses `c-ext-snapshot`. Only one global still does.
Each symbol is counted once across supported profiles.

| Family | Remaining | Symbols | Required support |
| --- | ---: | --- | --- |
| Environment global | 1 | `environ` | Preserve the vector and its entries across environment mutation only with proven loans. |

The GNU `errno.h` globals `program_invocation_name` and
`program_invocation_short_name` expose replaceable pointers for immediate
null tests or explicit copies. Callers must synchronize access to the
globals and their backing bytes. The integer lvalue `errno` is separate.

Darwin `getgrgid`, `getgrnam`, `getgruuid` and `getgrent` return the native
pointer. Callers can copy the thread-local record and its nested strings
with `native:copy-record` before another lookup. On Linux, `getgrgid`,
`getgrnam` and `getgrent` allow only an immediate null test. The same
restriction applies to the three previous state words returned by `seed48`
on both platforms. Reads and copies still require proven exclusion across
all callers that can replace process-wide storage. Returning a pointer
alone gives no such proof.

`getcwd` and `if_indextoname` lend the original destination. On Darwin and
glibc an explicit null buffer for `getcwd` selects native allocation. Keep
the supplied size argument. Linux extensions `get_current_dir_name` and
`canonicalize_file_name` also return nullable owned text. Synchronize directory
and environment changes when using the current directory or `PWD`.
`ctermid` permits immediate consumption of either caller or static text.
The remaining immediate text providers preserve the native result too.
Callers must copy before reuse if they need independent bytes.

## Removed specializations

| Header | Removed surface and remaining requirement |
| --- | --- |
| `arpa/inet.h` | Raw `inet_pton` and `inet_ntop` accept statically matched IPv4 and IPv6 families through direct constants, import aliases or immutable local aliases. Computed selectors remain unsupported. The optional network and NSAP parsers and formatters check caller storage. `inet_net_pton` and `inet_net_ntop` also accept a matching IPv4 object on both targets and IPv6 on Darwin. Parsing needs initialized storage and its exact native byte size. Only the parsed prefix is meaningful. Formatting bounds the bit count by the selected object and keeps the separate text capacity. `inet_neta` and `inet_net_ntop` lend the destination. Use `native:copy-cstr` on a direct `inet_ntop`, `inet_neta` or `inet_net_ntop` call to preserve null or save an independent copy of the formatted text. `inet_nsap_ntoa` accepts null for native shared storage and restricts either result to immediate use. Only a supplied destination permits `native:copy-cstr`. |
| `dirent.h` | `readdir` and Linux `readdir64` now return nullable stream-backed records. Callers explicitly copy `d_name` within `d_reclen`. `scandir` and `scandirat` own counted rows and accept a synchronous filter and native `alphasort`. Linux extensions also include `versionsort` and the corresponding `64` forms. Wove comparators borrow both records through checked slots for one invocation. Selectors and comparators can read fixed fields and explicitly copy `d_name` during the call. Darwin uses the exact `d_namlen` plus a terminator because allocated rows can omit padding counted by `d_reclen`. The slots themselves stay opaque. Layouts without a proven readable text extent cannot grant copies. The deprecated `readdir_r` and `readdir64_r` take no capacity. A static `d_name` size check alone cannot establish the maximum native write across filesystems. `posix_getdents` needs a target exposing the native interface. |
| `unistd.h`, `stdlib.h` process interfaces | `execl`, `execlp` and `execle` require explicit pointer termination. Linux `execvpe`, `secure_getenv` and `clearenv` preserve the native search and environment contracts. Exclude concurrent environment mutation during reads and all concurrent access during writes. `putenv` requires a writable static literal and synchronization covering all retained aliases until removal or replacement. Locals and computed strings remain unsupported. `getopt` accepts retained entry arguments with explicit resets on glibc and on Darwin with `optreset`. Exclude concurrent and reentrant use. Copy `optarg` only for a matched option taking an argument. Arbitrary vectors, dynamic specifications and escaping pointers remain unsupported. `crypt` and `encrypt` need target availability and storage guarantees. Neither staged SDK supplied `posix_close`. |
| `stdlib.h` | `malloc`, `calloc`, `aligned_alloc` and `posix_memalign` produce opaque native allocations released by `free`. `realloc` and Linux `reallocarray` check each dynamic dimension for zero before entry. Zero-size replacement remains unavailable because failure does not establish ownership. Interior access and sized release need allocation extent and alignment evidence. |
| `semaphore.h` | Named semaphores use the target failure sentinel, explicit or automatic close and independent unlink. Private storage uses sem_init and sem_destroy with a distinct exclusive loan for operations, including Linux sem_clockwait. Process-shared initialization still requires proven shared storage. Darwin exposes deprecated initialization without a portable success guarantee. |
| `mqueue.h` | Linux `mq_open` accepts the entire mode and nullable attribute pair or neither. Queue descriptors remain caller-managed. `mq_notify` accepts `SIGEV_NONE`, `SIGEV_SIGNAL` with an explicit number and integer payload, `SIGEV_THREAD` with that payload, a checked receiver and null attributes, or null for removal. Removing the registration does not join any invocation. Pointer payloads and non-null attributes remain unsupported. |
| `fcntl.h` | `open` and `openat` accept an omitted mode outside creation, including their Linux large-file variants. The Linux guard uses glibc’s complete `__O_TMPFILE` mask even in profiles hiding `O_TMPFILE`. `fcntl` and Linux `fcntl64` require a declared command and its empty, integer or exact lock, timed-lock, signal-owner or Linux write-hint operand. Darwin also supports typed range and attribution requests, bounded path queries and explicit null security for `openx_np`. On Darwin, `F_SETSIZE` reads a shared `Offset`, `F_TRANSFEREXTENTS` takes a second descriptor and `F_NOCACHE_EXT`, `F_NODIRECT`, `F_GLOBAL_NOCACHE` and `F_SINGLE_WRITER` take integer flags. Computed commands, other command-specific pointer and union shapes, typed file-security properties and `name_to_handle_at` flag-dependent mount-ID types remain open. |
| `fenv.h` | Callers now supply `FE_DFL_ENV` or the supported native denormal, no-mask and mode macros directly to the applicable setter or updater. No companion functions are needed. |
| `glob.h` | `glob` and Linux `glob64` accept fresh and append calls with the original flags, callback and reserved prefix. `GLOB_ABORTED` and `GLOB_NOSPACE` retain partial results. A zero count never reads the pointer table. `GLOB_ALTDIRFUNC` requires initialized directory callback fields and is rejected. |
| `langinfo.h`, `xlocale.h` | `nl_langinfo` and `nl_langinfo_l` accept caller-supplied items and return opaque immediate-use pointers. Marked text choices, including immutable local aliases, allow an immediate owned copy under caller synchronization. Binary, composite and dynamic items have no inferred text or extent. Raw storage across calls remains unsupported. |
| `libproc.h` | Darwin `proc_pid_rusage` now accepts V0 through V6 and CURRENT with the matching native record, including immutable local aliases of the flavor constant. Computed selectors and unrelated process APIs remain outside this provider. |
| `locale.h`, `xlocale.h` | Linux `newlocale` replaces a live owning local only on success. Darwin `freelocale` preserves its integer result for live owners, null and the global sentinel. Only the null query of `uselocale` is supported. |
| `math.h` | Type-suffixed companions for native classification and comparison macros. The native classification and comparison macros infer independent scalar input widths, including native long double. Optional macros still require a providing target. Type-dependent results require explicit specialization. |
| `sys/sem.h` | Both targets expose `struct semid_ds`, including permissions and timestamps. GNU profiles also expose `struct seminfo`. `semctl` supports the four single-semaphore queries and `IPC_RMID` with no variadic operand. Linux `semtimedop` accepts a counted operation prefix and nullable timeout. Darwin `SETVAL` accepts a direct `SemaphoreValue` constructor for the native `union semun` integer arm. The glibc header leaves this union to the application. Darwin `IPC_STAT` borrows a mutable `SemaphoreQuery` through `SemaphoreStatArgument.buf`. Only a proven zero status permits reading the count, timestamps and individual `sem_perm` fields. `IPC_SET` reads an initialized `SemaphoreStatus` through `SemaphoreSetArgument.buf`. `GETALL` and `SETALL` need an array capacity proven against the live set size. The caller must remove private sets. |
| `ulimit.h` | `ulimit` takes the original command, no tail for `UL_GETFSIZE` and one native long for `UL_SETFSIZE`. Computed commands cannot establish the tail signature. |
| `wordexp.h` | `wordexp` now accepts fresh, append and reuse calls with the original flags and reserved prefix. `WRDE_NOSPACE` permits partial words and cleanup. Other failed appends retain cleanup without granting further reads. Updates after partial returns and changes of prefix mode during reuse remain unsupported. |

## Raw contracts awaiting generic support

Linux `strerror_l(error, locale)` and `ptsname(fd)` return the original nullable
`ConstCharCursor`. Both require immediate use. A null test or a nullable
reader such as `mblen` consumes the result without extending its lifetime.
Use `native:copy-cstr` on a direct `strerror_l` call to keep the message after
releasing the locale or performing another lookup. The copy keeps the
locale loan through consumption. Copies of `ptsname` remain unsupported
because of shared storage. Serialize conflicting operations or use
`ptsname_r` with caller storage.
See [glibc message lifetimes](https://sourceware.org/glibc/manual/latest/html_node/Error-Messages.html)
and the [native ptsname contract](https://man7.org/linux/man-pages/man3/ptsname.3.html).

GNU `strerrorname_np`, `strerrordesc_np`, `sigabbrev_np` and `sigdescr_np`
now return the native nullable `ConstCharCursor` with immutable static
storage, no destructor and no extent grant. Their original integer inputs
remain explicit. Availability depends on the selected Linux header and
feature profile. These results have no ambient invalidation contract.
A direct `native:copy-cstr` preserves absence and copies present text.
Static lifetime alone gives no termination guarantee to other bridges.
See the [GNU error contract](https://sourceware.org/glibc/manual/latest/html_node/Error-Messages.html)
and [GNU signal contract](https://man7.org/linux/man-pages/man3/sigabbrev_np.3.html).

## Retained severity text

GNU `addseverity(severity, text)` retains both caller-supplied arguments.
Its shared byte-string formal combines `c-ext-static-cstr` with
`c-ext-nullable`: a direct NUL-free literal registers or replaces retained text,
and genuine native null removes the selected class without backing storage.
Borrowed, local and temporary strings remain ineligible. Default classes and
invalid or nonexistent severity values retain native error behavior. Native
declaration availability selects supported target and feature contexts.

## Read-only wall-clock queries

`gettimeofday(sample, timezone)` retains both caller-supplied native record
operands and its native integer status. `Timeval` preserves `time_t` and
`suseconds_t`; `Timezone` preserves the legacy record identity. Existing generic
nullable record loans represent absence without a replacement API, hidden null
or erased Wove type. Native headers retain their requirements for present time
output and whether a complete timezone record is exposed. Linux requires a
present time output; macOS also admits a null time output. A null timezone needs
no materialized timezone record. Runtime qualification compares native field,
status and errno observations while respecting target timezone behavior; it does
not promise a monotonic wall clock or perform clock adjustments.

## Native loader paths and explicit stream locks

`dlopen(path, flags)` accepts a terminated caller path or native null for the
main program. Optional GNU `dlmopen(namespace, path, flags)` retains all three
caller operands; a null path requires `LM_ID_BASE`. Native flags, namespace and
search rules, dependency constructors, errors and reference counts remain the
caller's obligations. Successful `Library` values retain the existing owned
`dlclose` reference; failed null results acquire no resource.

`dlsym` borrows a live library or accepts the native `RTLD_DEFAULT` or
`RTLD_NEXT` macro where available. The latter searches after the calling
image. Darwin `RTLD_SELF` starts with the calling image and `RTLD_MAIN_ONLY`
searches the main executable. GNU `dlvsym` adds an explicit version string
to the same lookup contract. None of these pseudo-handles owns a reference.
Keep the defining image loaded through symbol use. Clear `dlerror` before lookup and check it
afterward because a null address alone does not establish a lookup failure.
The caller can explicitly copy a diagnostic with `native:copy-cstr`.
The original symbol address permits a presence test or immediate `dladdr`
query. Only positive status establishes the opaque image output. GNU
`dlinfo` accepts `RTLD_DI_LMID` and `RTLD_DI_TLS_MODID` with initialized
`Lmid_t` and `size_t` storage respectively. Check zero status before using
either result. A zero module ID is valid. `RTLD_DI_SERINFOSIZE` exposes
only `dls_size` and `dls_cnt` after success on a standalone `Dl_serinfo`.
`RTLD_DI_SERINFO` needs variable-sized storage and bounded path lifetimes.
Other requests, escaping pointers, invocation and access
to image-backed fields still need additional lifetime or type contracts.
See the [native loader contract](https://man7.org/linux/man-pages/man3/dlopen.3.html).
The registered `dlfcn` group covers both bridge origins and real image cleanup;
GNU execution requires an available native declaration.

Actual-name `flockfile`, `ftrylockfile` and `funlockfile` already retain explicit
borrowed `File` arguments. The registered `stdio-locks` group exercises recursive
acquisition, balanced release, another thread's lock observations and owner
cleanup. Callers must balance their locks before releasing the stream and obey
native threading and lock ordering requirements.

Optional actual `fileno_unlocked`, `feof_unlocked`, `ferror_unlocked` and
`clearerr_unlocked` borrow the existing canonical File. Native macro/function
availability selects the original calls; no locked fallback is substituted.
Descriptor and indicator queries preserve native int values; clearing returns
void and neither repositions the stream nor repairs a failing I/O operation.
The descriptor remains owned by its stream and must not be independently closed.
Callers coordinate concurrent access, for example with balanced stream locks.
The stdio-locks fixtures compare native values and indicator transitions,
legitimate reuse and owner cleanup under held/released lock observations. See
[unlocked stdio](https://man7.org/linux/man-pages/man3/unlocked_stdio.3.html).

`fmtmsg` exposes its complete native classification, severity, four nullable
text operands and result. Registered bundled/project fixtures compare every
selected native constant and actual stderr bytes/results with an independent
six-argument native call. Only stderr-printing and no-output classifications
execute; console flags are compared as values without console or syslog effects.
Native headers and feature profiles select availability.

## Actual terminated character APIs

Darwin's `atoi_l`, `atol_l`, `atoll_l` and `atof_l` expose their original text
and live explicit locale arguments through `xlocale.h`. Checked text stages its
terminator; native integer and floating results retain their canonical widths
and errno behavior. Callers provide representable input, as for the existing
narrow value-only conversions. No stopping pointer, range validation or separate
status is added. Both bridge origins compare actual native results in real
locales; scalar results retain no input or locale loan.

`strtol`, `strtoll`, `strtoul`, `strtoull`, `strtof`, `strtod`, `strtold`,
`strtoimax` and `strtoumax` retain every native argument and numeric result.
Their nullable end-pointer argument accepts either `null` or an initialized
mutable `CharCursor` slot, including explicit `(CharCursor:null)`.
The three floating conversions always write a present slot on normal return,
including no-conversion and range cases, and expose their trusted original
input relation for `native:position` and ordinary readonly parsing.

For the six narrow integer conversions, a base of 0 or 2 through 36
supplied as a literal or through immutable local aliases proves that a
present end slot is written into the original input on normal return.
This includes no conversion and range errors. Use `native:position`
against that same input. A computed or out-of-domain base still reaches the
native function and supplies no position proof. An invalid base can leave
the output unspecified, so do not read it. Both lender histories remain
in force. Neither errno nor a numeric result establishes the base domain.

All sixteen wide numeric conversions below accept an explicit shared
`WChar` view in addition to the original cursor. The compiler checks the
view through the first wide NUL before native entry. A written end slot
supports `native:position` in elements against that window for floating
conversions and for integer conversions with a base of 0 or 2 through 36
supplied as a literal or through immutable local aliases.
Raw cursor inputs and unproved bases supply no position proof.

`wcstol`, `wcstoll`, `wcstoul` and `wcstoull` expose the original
`ConstWCharCursor`, nullable initialized mutable `WCharCursor` end slot and
native base. The input must remain readable through a genuine native wide NUL;
a cursor does not certify that precondition. No copy, appended terminator,
embedded-zero rejection or stopping-index adapter is supplied. Both prior and
input lenders survive in copied end cursors, without an unconditional interior
relation. Full canonical integer values and errno are preserved.

`wcstoimax` and `wcstoumax` expose original `ConstWCharCursor` input,
a nullable initialized mutable `WCharCursor` end slot and the full native base.
The canonical `IntMax` and `UIntMax` aliases remain defined by `stdint.h`.
The caller keeps input readable through a real native wide NUL; there is no
staging, appended terminator, embedded-zero rejection or stopping-index adapter.
Both prior-slot and source lenders remain in copied output cursors. As for the
narrow integer conversions, invalid-base output must not be read or projected,
and no unconditional interior relation is promised. Scalar results retain no
input loan.

`wcstof`, `wcstod` and `wcstold` forward original caller-terminated wide input
and a nullable initialized mutable `WCharCursor` end slot. Results preserve the
exact native float/double/canonical `LongDouble` values, including precision,
signed zero, NaNs, native range behavior and errno. Every normal return writes
a present slot, including no conversion. The current cursor captures the input
lenders; old copies and enclosing-block loan history keep their restrictions.
The caller supplies readability through a real wide NUL and coordinates
LC_NUMERIC changes. Raw cursors do not certify a checked view extent, so no
unconditional Wove position or element authority is added.

The generic `c-ext-terminated-array-offset` adapter remains supported for
explicit user-bridge contracts. Dedicated typed endpoint, null output,
invalid-pointer, vocabulary and byte-span fixtures retain that separate
checked-index contract; removing bundled uses does not remove compiler support.

The explicit-locale `strtol_l`, `strtoll_l`, `strtoul_l` and `strtoull_l`
use the same contract through Darwin `xlocale.h` and Linux `stdlib.h` where
native headers expose them. All four original operands remain caller supplied,
including the full base and nullable initialized end-pointer slot. The live
locale loan ends with the call; output retains only its prior and text lenders.
The same literal-base position proof and invalid-base restrictions apply.
Native no-conversion, range and errno behavior is preserved.

`strtof_l`, `strtod_l` and `strtold_l` retain original checked NUL-terminated
text, a nullable initialized mutable `CharCursor` end slot and the caller's
supplied live locale through Darwin `xlocale.h` and Linux `stdlib.h` where
native headers expose them. Each present end slot is written on normal return,
including no-conversion and range cases. Current output keeps the original
input's checked readonly window; surviving old copies and lexical history keep
their restrictions. Exact native floating types, sign, range and errno are
preserved. Neither output nor result keeps the locale loan; no copy or appended
terminator is added.

`wcstof_l`, `wcstod_l` and `wcstold_l` retain original caller-terminated wide
input, a nullable initialized mutable `WCharCursor` end slot and the caller's
supplied live locale through Darwin `xlocale.h` and Linux `wchar.h` where native
headers expose them. Exact native floating types, sign, range and errno are
preserved. Present end slots are written on normal return. Current output keeps
input lenders, with old copies and lexical history unchanged; neither output
nor result keeps the locale loan. Raw wide cursors certify no checked view
extent: callers supply readability through real native NUL, with no scan,
copy, appended terminator or unconditional Wove position/element authority.

`wcstol_l`, `wcstoll_l`, `wcstoul_l` and `wcstoull_l` preserve the same
original wide-input/end-cursor contract through Darwin `xlocale.h` and Linux
`wchar.h` where native headers expose them. Input, nullable initialized output,
full native base and the supplied LC_CTYPE/LC_NUMERIC locale all remain
caller supplied. Neither the scalar result nor the end cursor retains the
locale; both possible input lenders remain attached to copied output cursors.
Native invalid-base output still grants no unconditional position or element
authority. Bundled and equivalent user declarations use the same rules.

`strchr`, `strrchr`, `strpbrk` and `strstr` return the actual native pointer,
including native null, as a `CharCursor` borrowed from the original text.
For these searches and `index`, `rindex`, `strcasestr`, `strchrnul` and
`strcasestr_l`, use `native:copy-cstr` on the direct call to keep the
matched suffix independently. Matching the terminator yields a present
empty copy. A null result yields absence. Counted binary searches do
not establish termination.
Plain native `Char` is defined once in `stddef.h`; the existing stdio and unistd
names, and the supported Linux dirent name, explicitly forward that identity.
Independent user declarations remain nominally distinct.

`strcpy` and independently optional `stpcpy` copy original canonical `Char`
views through the source's first NUL. The complete NUL-inclusive prefix must
fit the nonoverlapping writable destination, which need not initially terminate.
The actual destination-start or copied-NUL result retains only the destination;
the source loan ends with the call. An explicit `native:copy-cstr` on
`strcpy` saves the written text. On `stpcpy` the returned pointer is at
the terminator, so the copy is present and empty. The same operation on
`strcat` or `strncat` copies the whole concatenated destination. The
counted copies below do not guarantee a terminator.

`strncpy(destination, source, count)` and independently optional `stpncpy` keep
all three original native operands. The mutable canonical `Char` destination
has a checked count-sized prefix; canonical `ConstCharCursor` source remains
readable through its first NUL or all count characters. Early NUL with a larger
count and nonterminated count-limited input remain valid. No source-view minimum,
scan, replacement string or pointer-validity exception at zero count is added.
Both write exactly count characters, padding after an early NUL. The actual
destination-start or first-NUL/one-past-count result retains only destination;
source cursors retain their own lenders. See [strncpy](https://man7.org/linux/man-pages/man3/strncpy.3.html)
and [stpncpy](https://man7.org/linux/man-pages/man3/stpncpy.3.html).

`strcat(destination, source)` and `strncat(destination, source, count)` use
original canonical `Char` views and the generic `append-zero` relation.
The destination must already terminate within its writable view. Its
zero-inclusive prefix plus the copied source's nonzero prefix must fit.
Unbounded source termination must lie within the source view; counted input
may instead supply exactly count readable nonzero elements. An earlier NUL
can make a count larger than the source view valid. Count zero reads no source
element but retains nonnull original backing and destination termination.
The final destination NUL is written without padding. The original operands,
native count, destination-start result, errno behavior and nonoverlap rules
remain intact; only destination is retained by the result. See
[strcat and strncat](https://man7.org/linux/man-pages/man3/strcat.3.html).

The shared scoped `char *` pointer identity is declared in `stddef.h` and reused by
the string, stdlib and inttypes providers. Secondary search inputs are
call-scoped; the result retains the searched text. These declarations require
a NUL within the supplied input view. Callers may prepare an ordinary owned
terminated copy and must keep that actual owner alive while its alias lives.
Entry argument extents retain their existing meaning and exclude the host NUL.

`CharCursor` supports the ordinary `is-null` predicate, including copied and
relayed cursors and initialized mutable end-pointer slots. Null checks retain
all lenders on both branches. Null predicates alone grant no pointee access,
position, extent or checked view. Separately declared trusted original-window
relations support bounded positions; pointer dereference and recovered views
remain unsupported.

`memchr`, `memrchr` and `memmem` expose their complete native bounded binary
search contracts and exact opaque `void *` result as `MemoryCursor`, borrowed
from the searched input. The original byte inputs require non-null backing even
at zero count; owned empty views may supply it, while NULL-backed empty views
fail before native entry. Counts, the full character operand and the call-scoped
`memmem` needle are preserved. Native headers select extension availability.
Pointer null predicates do not grant positions, extents or pointee access.
The original byte arguments of `memcmp` and Linux `explicit_bzero` also require
non-null backing at zero count. `strxfrm` and `strxfrm_l` retain their explicit
zero-capacity destination query exception. Byte extents alone do not turn one
native API's pointer contract into a rule for unannotated user bridges.

Conversion companions that omit end pointers remain removed. Bundled byte
and wide searches expose native aliases. A checked position does not grant
access through a mutable pointer.

## Additional terminated searches

`index`, `rindex`, `strcasestr` and `strchrnul` expose their actual native names
and every original operand. Their checked original input must contain NUL;
no bridge-owned terminated copy supplies a returned alias. Results preserve the
shared `CharCursor` identity and searched input lenders. A `strcasestr` needle
is call-scoped. Header and feature-profile availability remains native selected.

Darwin `strcasestr_l(text, needle, locale)` uses that same original-text
`CharCursor` contract through `xlocale.h`, with all three native operands.
Both original checked views contain NUL; empty needle returns the original
text start, a missing match returns native null, and matches keep their original
readonly text window and lenders. Needle and supplied live-locale loans end
with the call. Explicit null locale selects C independently of ambient state.
The [Darwin substring contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/strcasestr.3.html)
and [xlocale convenience rules](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/xlocale.3.html)
remain native behavior. The direct call returns a borrowed pointer. Only
an explicit `native:copy-cstr` creates an owned copy.

Darwin `strnstr(input, needle, count)` preserves the original raw
`ConstCharCursor` haystack, original checked terminated needle and full native
`Size` count. The caller supplies valid backing even at zero count and
readability through the first NUL or all count bytes. Early NUL can make a
larger count valid; count-limited input need not terminate. Native null, an
empty needle's original start and the first match remain original
`CharCursor` values retaining input lenders. Needle loans end with the call;
no return extent, element access or position relation is granted. See the
[Darwin bounded substring contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/strcasestr.3.html).

Bounded binary searches use independent original-view byte-extent and
non-null backing contracts. Unannotated user APIs retain their NULL+0 contract.
Where available, `rawmemchr` checks for the selected byte inside the
original view before calling C. [memccpy](https://man7.org/linux/man-pages/man3/memccpy.3p.html)
checks both original views through the first match or the caller's full
count. Its nullable, possibly one-past result retains only the exclusive
destination and grants no position or pointee access.
For tokenization, see the [caller-managed and ambient state rules](#tokenizer-state).

## Bounded native equality comparison

Optional `timingsafe_bcmp(left, right, count)` in its declaring `string.h`
retains both original binary views, the full native `Size` count and native int
result: zero for equal prefixes, nonzero for different prefixes, without an
ordering promise. Both view extents and non-null original backing are checked,
including at zero count. Shared aliases are allowed; both loans end with the
scalar result. Functional probes compare native results and errno for equal and
differing prefixes. See the [native comparison contract](https://man.openbsd.org/timingsafe_bcmp.3).

## Writable binary memory

Optional `memset_explicit(destination, character, count)` preserves the actual
native explicit-write operation, full native int character, native `Size` count
and original destination pointer. The original mutable prefix must fit and have
non-null backing even at zero count. `MemoryCursor (from destination)` retains
only that destination's exclusive lender and grants no position or pointee
access. Native standard/feature profiles select availability, including GNU
exposure before C23. Functional probes observe native values, original pointer
identity and bounds. See the [C23 contract](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf#page=321).

Optional Darwin `memset_pattern4`, `memset_pattern8` and `memset_pattern16`
retain their original destination, binary pattern and full native `Size` count.
The original destination prefix must fit; the original pattern must supply the
named fixed width. Both require non-null original backing, including zero count.
Unaligned views and truncated final repetitions remain native behavior. Both
loans end with the synchronous void call. See the [native pattern-fill contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/memset_pattern.3.html).

The existing optional `bzero(destination, count)` declaration preserves its
native void result, mutable original destination and native-width count.
It checks the original view's byte extent and requires non-null backing even
at zero count. Its exclusive loan ends with the synchronous call; owned empty
storage can supply backing without a fabricated pointer.

Opaque scoped results can retain an original mutable byte/array source through
the existing `(from destination)` contract. The result keeps its source's
exclusive restrictions and parent lifetimes without gaining pointee access,
bounds or position authority. Native alias-output declarations retain their
separate readonly source admission. The reduced actual `memset` user bridge is
covered by `tests/stage-2/cli/native/scoped-native-mutable/native-memset.wove`.

Bundled `memcpy(destination, source, count)`, `memmove(destination, source,
count)` and `memset(destination, character, count)` preserve every native operand
and return `MemoryCursor (from destination)`. Counts use native `Size`, and the
fill character retains its full `i32` value for native unsigned-byte conversion.
Original byte extents and non-null backing are checked before entry, including
zero count. Copy-source loans end with the call. The native member/profile
controls live in `tests/stage-2/cli/native/memory-write/`.

Optional `mempcpy(destination, source, count)` uses the same original-view
contracts and retains its actual native destination-derived end pointer,
including one-past at exact fit. The opaque `MemoryCursor (from destination)`
does not add pointer access, extent or position recovery. Native header/profile
availability selects whether its runtime controls execute.

Ordinary Wove exclusive/shared loans continue to restrict overlapping `memmove`
views. These declarations do not add overlapping-view authority, mutable
pointer access, cursor positions or view recovery.

The zero-count backing contracts of existing `bcopy` and `bcmp` remain
unresolved across C libraries. [glibc declarations](https://raw.githubusercontent.com/bminor/glibc/master/string/strings.h)
mark both pointer operands non-null; Apple's [published declarations](https://raw.githubusercontent.com/apple-oss-distributions/Libc/main/include/_strings.h)
have no equivalent explicit attributes. Attribute absence and a successful
Darwin NULL+0 experiment do not establish a documented nullable contract.
Current authored target selection has no C-library discriminator, so Linux
cannot stand for glibc. These declarations remain unchanged pending an exact
applicable contract; no blanket backing requirement or nullable guarantee is
inferred from the other memory APIs.

## Native temporary paths

`mkstemp(template)`, `mkostemp(template, flags)`, `mkstemps(template, suffixlen)`
and `mkostemps(template, suffixlen, flags)` preserve the original terminated
mutable template, every native operand and the raw descriptor or negative
failure result. Callers close successful descriptors and remove their paths.
Suffix lengths, flags, errno and invalid-template outcomes remain native
behavior; the providers impose no replacement flags policy.

`mkdtemp(template)` returns the actual opaque `CharCursor (from template)` or
native null. Its result retains the original exclusive lender, including on
failure. An explicit `native:copy-cstr` on the call saves a successful
directory name independently and preserves null on failure. Callers remove
successful directories. The two compiler callers reserve a checked terminator,
consume the pointer predicate, then reuse their original owned path without
its logical trailing NUL. The registered `temporary-paths` group exercises
both bridge origins under native declaration and feature-profile selection.

`realpath` borrows a supplied writable `PATH_MAX` destination or returns a
nullable native owner for literal `null`. `strdup` and `strndup` return native
owners as well. Callers can request independent bytes with `native:copy-cstr`.
The `<libgen.h>` forms of `basename` and `dirname` consume writable terminated
paths and restrict use of the original result to immediate consumption,
covering input aliases and recycled static storage. The GNU `<string.h>`
form of `basename` remains separate because including `<libgen.h>` can
change the active declaration for the translation unit.

## Actual descriptor control

Optional `dup3(fd, target, flags)` retains all three native int operands and the
actual target descriptor or negative result. Zero flags and `O_CLOEXEC` retain
native behavior; invalid flags and same-descriptor rejection are not replaced
by `dup2`. Darwin uses the existing macOS 27 deployment boundary of `pipe2`;
native feature profiles remain authoritative. The `descriptor-duplicates`
fixtures use only owned pipe descriptors, compare native results, flags and
errno, and release every descriptor on normal and early exits. See the
[native duplication contract](https://man7.org/linux/man-pages/man2/dup.2.html).

`fcntl(fd, command, ...)` and Linux `fcntl64` require a declared command or
its import alias. Production callers pass `F_SETFL` or `F_DUPFD_CLOEXEC`
explicitly. Lock queries borrow initialized mutable requests and lock setters
read shared requests. Linux supports explicit large-file and signal-owner
records. The four Linux [write lifetime hint commands](https://man7.org/linux/man-pages/man2/F_GET_RW_HINT.2const.html)
borrow `UInt64` from `stdint.h`. Getters require mutable storage and setters
read a shared value. Check the native status before using a result, since
a header may declare commands that the running kernel rejects.
Darwin also accepts timed lock inputs. `F_GETPATH`,
`F_GETPATH_NOFIRMLINK` and `F_GETPATH_MTMINFO` on Darwin take writable
`Char` views of at least `PATH_MAX` elements. Check the returned status
before inspecting the buffer. Fixed and variadic commands retain their
signature through immutable local aliases. Mutable, unlisted and computed
selectors cannot supply a proven signature. Native errors and descriptor
ownership remain the caller's responsibility.

Darwin `F_RDADVISE`, `F_SPECULATIVE_READ`, `F_PUNCHHOLE` and
`F_TRIM_ACTIVE_FILE` take shared `ReadAdvice`, `SpeculativeRead`, `FileHole`
and `ActiveFileTrim` records respectively. Use mutable storage for
`F_PREALLOCATE` (`FileStore`), `F_LOG2PHYS` and `F_LOG2PHYS_EXT` (`Log2Phys`)
and `F_ATTRIBUTION_TAG` (`FileAttributionTag`). The tag name uses the
native member's extent. Initialize the fields required by the command and
check its status before interpreting output. A failure does not imply
that the request record or the file stayed unchanged.

## Calendar records and caller-owned text

Optional `strftime_l` and `wcsftime_l` preserve their five original native
arguments, canonical character/count/calendar identities and live explicit
`Locale`. Linux exposes them through `time.h` and `wchar.h`; Darwin uses
`xlocale.h`. They check the original output capacity and stage the appropriate
zero-free format terminator. Keep original output backing native-valid even at
zero capacity. Native zero can mean empty output or insufficient capacity and
grants no output contents; a nonzero result excludes the terminating NUL.
Calendar fields, LC_TIME data, timezone interpretation and errno remain native
behavior. All call-scoped leases end with the scalar result; callers coordinate
locale/timezone changes and preserve valid calendar fields. See the
[POSIX byte formatting](https://man7.org/linux/man-pages/man3/strftime.3p.html)
and [Darwin wide formatting](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/wcsftime_l.3.html) contracts.

`time.h` exposes the nine standard integer members of `struct tm` as
`Calendar`, retaining the complete native allocation and layout. `mktime`
normalizes that original record and returns native `Time`; callers preserve
native errno, timezone and daylight-saving interpretation, including the
ambiguity of a minus-one result. `strftime` writes bounded original `Char`
storage and retains its native count/empty/truncation behavior.

Optional `strptime` updates an initialized record and retains its actual
stopping pointer or null from original terminated text. Use `native:position`
on the same input to measure the consumed prefix, or `native:copy-cstr`
on the direct call to save the unparsed suffix. Format and calendar
loans are call-scoped. Optional `asctime_r` retains the actual original mutable
output-buffer lender without granting pointer access; its native valid-domain
and at-least-26-character storage requirements remain the caller's contract.
Caller coordination of locale/timezone changes and native extension fields
remains necessary. Native headers select compatibility/profile availability.

For `asctime_r` and `ctime_r`, an explicit `native:copy-cstr` on the
direct call preserves null or saves the formatted text including its newline.
The native input range and output capacity requirements still apply.

Optional `ctime_r` uses its original shared `Time` reference and mutable
caller buffer, retaining only the latter through its opaque pointer result.
The generic scalar-address composition from
[issue #2758](https://github.com/wove-lang/wove/issues/2758) preserves the
readonly input's call-scoped lease without adding a result source or pointer
access. Its compatibility API requires at least 26 `Char` elements and native
time values whose representation fits the defined domain; the original buffer
extent check does not validate the time value. See the
[POSIX compatibility contract](https://man7.org/linux/man-pages/man3/ctime.3p.html).
No native operands, values, timezone behavior or errors are replaced.

Optional `gmtime_r` and `localtime_r` take the original shared `Time` and
exclusive caller-owned `Calendar`, returning its actual `CalendarPointer`
or native null. The generic mutable native-record lender support in
[issue #2780](https://github.com/wove-lang/wove/issues/2780) retains only the
output record through copies and helpers; input storage is call-scoped.
The opaque result permits null tests without field, dereference or position
authority. Preserve native errno, timezone/daylight-saving interpretation and
overflow behavior. Failed output contents remain native-defined, and even
a null result retains its conservative output loan. See the
[POSIX UTC](https://man7.org/linux/man-pages/man3/gmtime.3p.html) and
[local-time contracts](https://man7.org/linux/man-pages/man3/localtime.3p.html).

Reading a recycled calendar record still needs proof of exclusion. The
[POSIX timer bindings](#posix-timers) separately track timer ownership.

## Unlocked byte and line I/O

Optional actual `fgetc_unlocked`/`fputc_unlocked` preserve native int byte or EOF
results, including the distinction between 0xff and EOF. `fputs_unlocked` keeps
the complete checked terminated input and raw native int result. Input and File
loans end with these scalar calls. No getc/putc alias or locked fallback is added.

`fgets_unlocked` uses the existing original mutable canonical Char buffer,
explicit native int capacity and nullable `CharCursor (from buffer)` contract.
Only the buffer remains a lender; the unrelated File borrow ends with the call.
Native availability, EOF/error behavior and failed interiors remain authoritative.
Callers coordinate concurrent access, for example with balanced stream locks.
The stdio-input group covers both origins, native presence/absence, raw results,
capacity and cursor/owner lifetimes. See
[native unlocked stdio](https://man7.org/linux/man-pages/man3/unlocked_stdio.3.html).

## Caller-owned stdio input

`fgets` and `fgetws` preserve their original mutable `Char`/`WChar` buffer,
explicit native `int` capacity and borrowed `File`. Their `CharCursor` and
`WCharCursor` results retain only the buffer, including native null. Stream
loans end with the call, so closing the unrelated stream does not release or
invalidate the caller buffer's loan. Preserve native errno, EOF/error flags,
stream orientation and locale conversion behavior. Failed output contents
and termination remain governed by the native outcome; the bridge does not
allocate a string snapshot or treat embedded NUL data as an early return.
For these calls and their available unlocked forms, an explicit
`native:copy-cstr` on a direct call copies only through the first terminator
into an optional byte or wide array. The terminator itself is excluded.
A null result skips the buffer read, including at EOF.
See [POSIX fgets](https://man7.org/linux/man-pages/man3/fgets.3p.html) and
[fgetws](https://man7.org/linux/man-pages/man3/fgetws.3p.html).

The generic handle-loan composition is tracked in
[issue #2786](https://github.com/wove-lang/wove/issues/2786). Native-owner
constructor components now retain their actual received resource through
record-field transfers; see
[issue #2789](https://github.com/wove-lang/wove/issues/2789). This preserves the
same raw stdio contracts and adds no native-content access.

## Native radix-64 snapshots and rand reseeding

Optional `l64a` retains its complete native `Long` input and explicitly copies
libc's returned text into an owned optional byte snapshot. Zero produces a
present empty string. Callers use nonnegative inputs and the native low-32-bit,
least-significant-digit-first encoding; no static pointer or borrowed access is
granted. Serialize native calls through the copy because subsequent calls may
overwrite libc's result storage. See the [POSIX contract](https://man7.org/linux/man-pages/man3/a64l.3p.html).

Optional `sranddev` exposes the actual no-argument native operation for reseeding
`rand` from system entropy. Its process-wide generator state and coordination
with `srand` and `rand` remain native behavior. Header and feature profiles select
availability; no alternate generator or seed is substituted. See the
[Apple manual](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/sranddev.3.html).

## Native sorting and binary search

`qsort<T>` exposes the original mutable base, count, native `Size` width and
comparator. `bsearch<K,T>` keeps its key independent from the element type and
exposes all five native operands. The explicit source/element-size contracts
retain original array elements and key identity for readonly invocations.
Positive counts check the caller's width against target-native `sizeof(T)`;
zero counts access no data and invoke no comparator. Native pointer validity
and comparator ordering remain caller obligations, including at zero count.
See the [C searching/sorting contract](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf#page=383).

These generic declarations use the currently admitted primitive/native scalar
receiver categories. `bsearch` returns an opaque `SearchResult` retaining the
base lender. It permits null checks and a checked `native:position` in the
original shared integer window, bounded by the searched count. Readable
result projection remains
[issue #2714](https://github.com/wove-lang/wove/issues/2714).

`qsort_r<T,C>` exposes the Darwin context-first and GNU context-last
comparator signatures in their native argument order. Use a distinct
exclusive scalar reference or specialize `C` to `SortContext` and supply
explicit `null`. Only a presence test is available on that opaque input.
Retained contexts and mutable composite contexts remain unsupported. Native header and feature profiles determine availability.

## Native linear search

`<search.h>` exposes `lfind<K,T>` with its complete five-operand native
contract: independent key, readonly base, original mutable native `Size`
count pointer, native element width and synchronous comparator. COUNT is
snapshotted once for the initial array bound; native mutation does not resize
the view or grant additional DATA access. Positive counts require the target
native element size. Zero count invokes no comparator or element access;
native pointer validity remains the caller's obligation.

The opaque nullable `SearchResult` retains only the original base lender.
It supports presence checks and, for integer elements, `native:position`
against the exact original shared window. A non-null match must be aligned
and inside the initial count. No element read or ownership is implied.
Mutable `lsearch` results remain presence-only.
See the [native lfind contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/lfind.3.html).
`lsearch<T>` exposes the actual five operands with the same canonical T for
key and mutable base, since insertion copies one element-width key object.
Its generic `c-ext-array-spare base count 1` contract requires one initialized
spare element inside the original view on every invocation, including found
and zero-prefix calls. It preserves the original pointer/count/width and
base-only opaque result lifetime. Width equality also applies at count zero;
there is no zero-access promise. See the [native lsearch contract](https://man7.org/linux/man-pages/man3/lsearch.3.html).

Linux `hsearch` accepts an explicit by-value `ENTRY` with static writable
literal backing and nullable data. Synchronize process-global access from
creation through destruction. The result supports immediate presence only.
The GNU reentrant operations own zeroed `struct hsearch_data` storage.
A successful `hsearch_r` result borrows that table until the slot scope ends.
Copy the stable key with `(native:copy-cstr result key)` after a direct
nonzero check. The original slot and table loan must still be live.
The payload remains opaque.
Linux `insque` and `remque` support linear chains of local `struct qelem`
nodes. Callers must explicitly unlink each member. Circular lists, user
payloads and Darwin queue storage remain open. The Darwin SDK leaves
`struct qelem` incomplete.

Linux tree calls use an explicit opaque root with caller-controlled
destruction. Keys are immutable static strings. Comparators can read the first byte
or copy either terminated input with `native:copy-cstr`.
Use `native:copy-cstr` on a direct `tsearch` or `tfind` result or on the
node inside either synchronous visitor to copy the stored key. A miss
returns absence. Discard the result of `tdelete` directly. The `tdestroy`
callback can test presence only. The `twalk_r` context accepts
an explicit null or an explicitly specialized mutable callback context.
General key storage, other node access and Darwin tree discharge remain open. Darwin
lacks the consuming `tdestroy` operation on the tested SDK.
General hash payloads and arbitrary entry access remain open. On the tested Darwin SDK, `hdestroy`
attempts to free an inserted static key even with null data. Darwin
`hsearch` needs a separate transfer contract that distinguishes insertion
from finding an existing entry, and remains gated.

<a id="archived-disabled-material"></a>

## Other unsupported native contracts

The removal does not implement missing capabilities or broaden other providers.
The following boundaries remain relevant to future native API work:

- Native nullable values, failure sentinels, returned interior aliases and
  invalidation rules need explicit representation and lifetime contracts.
- Retained callbacks, callback record graphs, C Blocks, local `va_list` construction and indirect
  borrows require their corresponding generic language support.
- Native unions admit a direct by-value constructor with one selected
  integer arm. A command-selected variadic operand can also carry a single
  record loan for the duration of the call. Shared inputs require an
  initialized record. Exclusive query outputs require a proven zero result
  before reading. Nested or returned unions, stored pointers, inactive
  member reads and array arms remain open under #1204.
- Runtime-sized records, flexible storage and nested mutable
  buffer loans must preserve the target layout and real storage extent.
- Original `mbsinit`, `mbrlen`, `mbrtowc` and `wcrtomb` retain opaque caller-supplied
  `mbstate_t`, native zero initialization and exact nullable operands.
  `mbrlen` and `mbrtowc`, like `mblen` and `mbtowc`, use canonical
  `ConstCharCursor` input and preserve the complete native maximum count.
  Callers keep the original backing readable through the next complete character
  or that maximum; no full-count source-view minimum is imposed.
  `wcrtomb` uses the ordinary imported live `MB_CUR_MAX` for its original
  mutable output bound. [Restartable string conversions](#unlocked-wide-streams-and-restartable-string-audit)
  advance the caller’s original source slot.
  The active `mblen`, `mbtowc` and `wctomb` APIs retain libc's anonymous state;
  callers must serialize their calls and locale changes. Wide list calls still require compatible native formats and arguments.
- `mmap` accepts explicit null and rejects `MAP_FIXED` before entry. The
  returned owner supports whole-range `munmap`, bounded `msync`, `mprotect`,
  `madvise`, `posix_madvise`, `mlock`, `munlock` and Linux `mlock2`. Non-null
  hints, direct byte access and partial unmaps remain open. The supported
  `mincore` and Linux `mremap` forms require [page-count and whole-mapping
  proofs](#partial-native-contracts).
- Socket address/message/ancillary structures and scatter vector I/O
  retain their own layout, aliasing and lifetime requirements.
- Static libc database records and text may be invalidated by subsequent native
  calls. Owned snapshots only establish the contract explicitly declared for
  that actual API; they do not justify substituting a narrowed native call.
- Ambient `wctype` and `wctrans` descriptors survive pure computations,
  `iswctype`, `towctrans` and declared preserving calls. An unmarked call
  requires a fresh lookup. Explicit `_l` descriptors retain a distinct owner
  loan. Exclude concurrent locale changes throughout ambient use. Passing
  ambient descriptors through ordinary Wove helpers remains unsupported.
- Unsupported platform headers and feature profiles remain Clang availability
  boundaries. No replacement native implementation or fallback shim is implied.

Restore an omitted API only after its complete actual-name contract is
expressible. Preserve native status, errno, ownership, failure cleanup and authored
source diagnostics in meaningful tests. Equivalent user bridges obey the same
language rules. The header test harness exercises bundled and project providers;
its registered groups describe tested contracts, not complete header coverage.

## Explicit-locale wide operations

Optional `wcscasecmp_l`, `wcsncasecmp_l` and `wcscoll_l` preserve all original
native operands and signed results through Linux `wchar.h` and Darwin
`xlocale.h`. A supplied canonical `Locale` stays live and unmutated through the call.
Darwin null selects C; Linux still requires a present locale. Unbounded comparisons stage checked
zero-free `WChar` strings. The counted comparison uses original
`ConstWCharCursor` inputs readable through NUL or the full native count,
without imposing a source-view count minimum or copying input. Scalar results
retain neither input nor locale; existing cursors keep their original lenders.
Preserve native errno and coordinate locale mutation; this does not add a public
locale acquisition operation.
See the [case comparison](https://man7.org/linux/man-pages/man3/wcscasecmp.3p.html)
and [collation](https://man7.org/linux/man-pages/man3/wcscoll.3p.html) contracts.

Darwin `xlocale.h` additionally exposes actual `wcwidth_l`, `wcswidth_l`,
`iswhexnumber_l`, `iswideogram_l`, `iswnumber_l`, `iswphonogram_l`, `iswrune_l`
and `iswspecial_l`. Widths retain signed native results; classifiers retain
complete native int masks for valid `Wint` characters or WEOF. A present live
Locale supplies LC_CTYPE and remains stable through each scalar call.
`wcswidth_l` keeps original `ConstWCharCursor` backing and the full native count,
requiring readability through NUL or count rather than a full-count source-view
minimum. Keep pointers native-valid at zero count. Copies and relays preserve
cursor lenders; the scalar result retains none. Header/profile declarations
determine native availability.

The existing actual-name `wctype_l` and `iswctype_l` contracts preserve the
producing locale association of `Class` descriptors. A descriptor must remain
associated with that live locale; a global or unrelated locale is not a
substitute. The corresponding transformation contracts retain their own locale
association. A Linux locale replacement therefore needs exclusive access
to its original base until the call returns.

Darwin synchronous `_l` convenience calls accept an explicit null locale to
select C, independently of the ambient locale. The supported fixed-function
bindings use the existing nullable owner-loan contract: supplied owners stay
live and unmutated through the call, while scalar results and caller-owned output
retain no locale loan. Numeric end pointers retain only their existing original
input lenders and write policies. Linux declarations remain present-only.

Darwin `wctype_l`, `wctrans_l`, `iswctype_l` and `towctrans_l` accept
explicit null for the fixed C locale. A descriptor from null requires
null at the paired reader. A present locale still requires its original
owner, and ambient descriptors remain separate. Linux requires a live owner.
Variadic `strfmon_l` separately needs nullable owner borrowing in its fixed prefix;
existing support admits fixed native functions only. A direct Darwin SDK
probe with a null locale succeeded with literal text, but numeric formatting
failed under AddressSanitizer. Native validation remains outstanding. The remaining gap does not change these
native APIs' documented null/C behavior. The [per-function nullability audit](https://github.com/wove-lang/wove/issues/318#issuecomment-7716717274)
records the 78 bindings examined at that time, the 77 fixed-function native
comparisons and the separate incomplete monetary control. Acquisition/release exceptions remain distinct.

Darwin `newlocale(mask, name, base)` and `duplocale(source)` preserve all
native arguments, including null/current and the borrowed global sentinel,
through `xlocale.h`. Their successful results are independent canonical Locale
owners; failure produces a missing owner. A present Darwin base/source is
borrowed and remains valid. Linux `duplocale` accepts a live locale or the global
sentinel, with independent result ownership, and Linux `freelocale` consumes a
present owner with its actual void result. Native null/global release is
undefined on Linux. Canonical implicit cleanup skips missing results and
discards the exact native destructor result, including Darwin's integer result.

Linux `newlocale(mask, name, base)` accepts null or an exclusive loan of a
live owning local. A present result retires the original base without a
second release. Failure leaves it intact. Projected and indexed bases remain
unsupported. Darwin `freelocale` accepts a moved live owner, null or the
borrowed global sentinel. The latter two preserve the native error return
without a transfer.

`uselocale(null)` queries the calling thread through Darwin `xlocale.h` or
Linux `locale.h`. Its opaque result supports an immediate null test and
comparison with `LC_GLOBAL_LOCALE`. Installation requires previous-handle
provenance and an exclusive loan through successful same-thread restoration.
A failed restore must preserve that obligation. The [lifecycle audit](https://github.com/wove-lang/wove/issues/318#issuecomment-7715132380)
records the original acquisition and release constraints.

[Native member coverage tracker](https://github.com/wove-lang/wove/issues/318)

## Destination string follow-ons

Optional `wcsxfrm_l(output, input, count, locale)` retains every native operand
and the full canonical `Size` required-length result through Linux `wchar.h`
and Darwin `xlocale.h`. The live explicit locale selects LC_COLLATE. Original
mutable `WChar` output has a checked count-sized capacity; explicit native null
is valid at count zero. The zero-free shared input stages a typed terminator.
Only a result below count guarantees a complete terminated key; insufficient
capacity leaves the permitted output unspecified. Preserve native errno,
nonoverlap and locale validity, and keep the locale unmutated through the call.
The scalar result retains no lender. See the [native transformation contract](https://man7.org/linux/man-pages/man3/wcsxfrm.3p.html).

Optional `strlcpy(destination, source, capacity)` preserves the original mutable
destination, original terminated source and full native `Size` capacity/result.
The destination need not initially terminate. Positive capacity terminates the
truncated copy; the result remains the complete source length. Both pointers
require non-null backing even at zero capacity, and the source still requires
a terminator within its view. No source copy or destination scratch adapter is
introduced. Native headers select availability.

Linux optional `memfrob(buffer, count)` preserves the original binary storage,
native-width count and exact opaque `MemoryCursor (from buffer)` result. Its
exclusive lender and non-null backing rules include zero count. NUL bytes have
no special meaning. Runtime controls use the real GNU symbol where declared.

## Original mutable terminated strings

Optional `strlcat(destination, source, capacity)` checks each original view for
NUL and independently bounds the destination's supplied capacity. An existing
destination terminator may lie beyond that prefix, including capacity zero.
The full native `Size` operands/result and original buffers are preserved. A
truncated prefix with no NUL inside capacity is not rewritten or silently sized.

Linux optional `strfry(text)` shuffles the original bytes before NUL and returns
the exact opaque `CharCursor (from text)`, retaining its exclusive lender.
Use `native:copy-cstr` on the call for an independent copy up to the NUL. Native headers select
availability; the tests use real GNU execution and check permutation, original
identity and preserved guards/tail without fixing a random order.

Both use original mutable `c-ext-cstr-view` inputs without copying, scratch or
copy-back. The generic pragma promises input termination only and rescans each
call. Native post-call guarantees remain API-specific. The separate
[tokenizer contracts](#tokenizer-state) retain the original input across calls.

## Regular-expression raw pointer obligations

`<regex.h>` exposes actual `regcomp`, `regexec`, `regerror` and `regfree`, native
`Regex`, `Match` and `Offset`, and the selected header's flags and statuses.
Darwin's original `REG_PEND` interval and prepared `REG_ATOI` diagnostic input
retain their native selectors, source backing and object lifecycle. For
`REG_ATOI`, the caller must provide a valid NUL-terminated symbolic name at
`re_endp`. The raw scoped-pointer prepared-member contract establishes presence,
construction, read permission and lifetime; it does not scan for termination or
prove a dereference extent. An absent
`REG_PEND` macro selects the original ordinary NUL-view contract; it does not
supply a substitute flag value.

Diagnostic output may be null only when its original native capacity is zero;
the optional compiled-object operand remains independently nullable.

Execution preserves the complete native source, count, match pointer, flags and
status. The generic first-record interval contract checks first-record presence and
capacity before either native `REG_STARTEND` field is read, including at count
zero, then validates both offsets against the original source window. Successful original
`REG_NOSUB` initializer evidence suppresses the output-count obligation before
narrowing; it never suppresses that input record. Ordinary calls retain bounded
NUL validation. Explicit null match storage requires every selected access
obligation to be empty. Neither native flags nor the native count is rewritten.

See the [Darwin regex contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/regex.3.html)
and [Linux regex contract](https://man7.org/linux/man-pages/man3/regex.3.html).

## Darwin file transfers

Darwin's six-argument `sendfile` accepts a nullable `struct sf_hdtr *`.
Its header and trailer arrays each have an independent count and retain
the lenders of their `iovec` entries. The direct vector gather contract
needs to support both nested pointer/count pairs before this call can
expose the full native interface.

## Native vector I/O

`<sys/uio.h>` exposes the actual `Iovec` layout, shared originating `IovecBase`
byte cursors, and complete native `writev`, `pwritev`, `readv`, `preadv`,
`preadv2` and `pwritev2` signatures, including the caller's original count,
positioned offset and v2 flags. Header/profile availability
remains native selected. Explicit readonly gather access retains every actual
initialized descriptor component and shared lender; overlapping shared backing
is valid and raw native descriptor stride is unchanged.

The independently authored original-count domain uses the actual native
`IOV_MAX`. Outside the native interval, no descriptor access is promised and
original arguments, results and errno pass through. Explicit no-access absence
is separate. Missing native bounds are failures, never evidence of no access;
no numeric maximum or runtime sysconf fallback is synthesized.

The caller remains responsible for native pointee/length validity and other
native operation requirements. No per-vector byte-bound relation or sidecar is
inferred. `readv` and `preadv` use explicit exclusive scatter access through the
same canonical `Iovec` and `IovecBase`. Each actual pointed component needs a
current genuine mutable cursor acquisition; complete occurrence multiplicity and
all native arguments are checked together. Native field layout, descriptor
metadata, count, offset, result and errno are unchanged. There is no second,
narrowed Iovec declaration or replacement native call.

Linux `preadv2` and `pwritev2` preserve all five original operands, including
all native flag bits and the offset-minus-one current-position behavior. Named
`RWF_*` constants are optional original native values, independent of the raw
integer flag argument; unknown bits are forwarded for the native implementation
to handle. No legacy fallback call or fixed flag selection is synthesized.
Header/profile availability stays native selected, and raw pointee/length,
alignment, filesystem and flag validity remain caller/native obligations.

## Original wide-character memory

`wmemchr(source, character, count)`, `wmemcpy(destination, source, count)`,
`wmemmove(destination, source, count)` and `wmemset(destination, character, count)`
retain every native operand and exact opaque `WCharCursor` result. Bounds count
original `WChar` elements, including NUL, rather than bytes or terminated text.
Search results retain only the original shared source; writable results retain
only the original exclusive destination. Copy-source loans end with the call.
Native pointer validity remains the caller's obligation, including at zero count;
there is no declared NULL+0 exception or synthesized backing.

Ordinary Wove loans continue to restrict overlapping exclusive/shared views,
including for `wmemmove`. All cursors allow null tests without pointer access or
independent ownership. Only `wmemchr` supplies `native:position` in the
original shared window, measured in native wide elements. The registered `wchar-memory` group
compares native pointer identity, complete element values, guards and errno for
both provider origins, with native sanitizer execution. See the native
[wmemchr](https://man7.org/linux/man-pages/man3/wmemchr.3.html),
[wmemcpy](https://man7.org/linux/man-pages/man3/wmemcpy.3.html),
[wmemmove](https://man7.org/linux/man-pages/man3/wmemmove.3.html) and
[wmemset](https://man7.org/linux/man-pages/man3/wmemset.3.html) contracts.
Other mutable terminated wide-string writers retain their separate termination
and result-validation gaps. Original
`mbsinit`, `mbrlen`, `mbrtowc` and `wcrtomb` use the existing opaque native record value,
zero construction and shared/exclusive native loans. The `wchar-restartable`
group compares real native results, errno, state continuation, independent states
and output guards, including explicit null state and nonzero-count null reset.
Original `mbrlen`, `mbrtowc`, `mblen` and `mbtowc` input uses canonical
`ConstCharCursor`: each native count remains a maximum, rather than a source-view
minimum. Callers keep the original backing readable until the next complete
character or the maximum. A typed null cursor retains each native reset operation
with the original ignored count. Both declaration origins test actual one-element
ASCII/NUL backing at count two and SIZE_MAX under strict optimized sanitizers,
alongside partial/error/state and source-lender contracts. See C11 sections
7.29.6.3.1, 7.29.6.3.2, 7.22.7.1 and 7.22.7.2 in
[N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf).
The original `wcrtomb` output uses the current imported live `MB_CUR_MAX`
bound, including across C/UTF-8 locale changes and for equivalent user bridges.

Optional `wmempcpy(destination, source, count)` preserves all three operands
and both original typed prefixes. Its actual cursor points immediately after
the copied destination elements, including the original destination at zero
count, and retains only destination. Native pointer validity and nonoverlap
remain caller obligations. Whole elements, embedded NUL, native Size and errno
are preserved; availability follows the native header and feature profile. See
[the GNU contract](https://man7.org/linux/man-pages/man3/wmempcpy.3.html).

## Original C11 code-unit conversions

Linux `c16rtomb(output, character, state)` and `c32rtomb(output, character, state)`
preserve all three native operands, distinct native Char16/Char32 identities and
the canonical `<wchar.h>` MbState. Original writable Char storage uses the live
imported `MB_CUR_MAX` bound. Null output ignores the supplied unit and performs
the native zero-character operation using internal storage. Null state selects
each function's anonymous state; callers serialize it with locale changes.
Full Size results, errno, pending-unit state and zero-byte output are preserved.
Error-state contents are unspecified; replace them before independent reuse.
The `uchar` group checks equivalent user and bundled bridges with original
guarded storage, native state continuations and copied pending states across
C/UTF-8/C locale changes under sanitizers. See C11 sections 7.28.1.2 and 7.28.1.4
in [N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf).

`mbrtoc16(output, input, count, state)` and `mbrtoc32(output, input, count, state)`
use original-backing `ConstCharCursor` input and the complete native maximum.
Readability through the next complete character or count remains the caller's
obligation. An earlier complete character can make a larger finite maximum or
SIZE_MAX valid over a one-element source; there is no full-count source-view
minimum, scan, replacement input or completion certificate. Original indexed
native output uses the shared checked-address correction in
[#3203](https://github.com/wove-lang/wove/pull/3203).

Both decoders preserve all four caller operands, exact native code-unit and
state identities, full Size results, errno and original guarded output/state.
Typed null source ignores output/count and performs the native empty-input
operation. Null output suppresses storage; null state selects that function's
anonymous state. Pending output can consume no input. Error states are
unspecified and must be replaced before independent reuse. The separate
decoder executable compares independent C calls, valid state continuations and
copies, partial UTF-8 input, additional units, original consumed-prefix writes,
non-null zero-count backing and C/UTF-8/C locale cleanup for both providers.
Optional C23 `mbrtoc8` and `c8rtomb` use the existing native `Char8` identity,
canonical `MbState`, original cursor/full maximum input and live `MB_CUR_MAX`
output bound. Each actual native member selects its own profile coverage;
neither function changes the default C standard. The UTF-8 decoder can publish
successive additional units without consuming more source; the encoder can
accept prefix units without writing output. Both preserve native Size outcomes,
errno, null/reset behavior and explicit or anonymous state. Error states remain
unspecified and must be replaced before independent reuse. The existing uchar
owner compares native continuations, copied pending states, original guards and
backing, while member-gated negative checks preserve writable/type/source-loan
boundaries. See C23 sections 7.30.1.1-.2 in
[N3220](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf).
Darwin SDK and inspected compiler resource roots have no `uchar.h`.

## Original counted wide-string copies

`wcsncpy(destination, source, count)` and optional
`wcpncpy(destination, source, count)` keep every native operand. The original
mutable destination has a checked `count` element prefix; source is the
canonical `ConstWCharCursor` over original native `WChar` backing. It must remain
readable through the first NUL or all `count` elements. A nonterminated
count-limited source is valid; an early NUL may make a larger count valid even
when it exceeds the source view length. No source length requirement, scan,
termination certificate or replacement array is added. Native pointer validity
remains the caller's obligation, including at zero count; tests use real
non-null backing for that boundary.

Both functions write exactly `count` elements, padding with NUL after an early
terminator. `wcsncpy` returns the original destination. `wcpncpy` preserves its
distinct native first-NUL or one-past-count result. Each opaque `WCharCursor`
retains only the original exclusive destination; the source loan ends with the
call unless the caller keeps its own source cursor. Ordinary Wove loans retain
actual overlap, write and retirement restrictions. No element access or
position-recovery authority is granted by the result. The `wchar-copies` group
checks both provider origins, original shared-source helpers, complete native
output and guards, original source preservation, returned pointer identity,
padding and zero/exact counts under sanitizers. See the native
[wcsncpy](https://man7.org/linux/man-pages/man3/wcsncpy.3.html) and
[wcpncpy](https://man7.org/linux/man-pages/man3/wcpncpy.3.html) contracts.

## Original zero-terminated wide-string copies

`wcscpy(destination, source)` and independently optional
`wcpcpy(destination, source)` retain their two original native operands.
Both use the generic `(c-ext-array destination (through-zero source))`
relation over original shared and writable `WChar` views. The source's first
typed NUL must lie within its view, and its complete zero-inclusive prefix
must fit the destination. The destination need not initially contain a NUL.
An early source NUL ends the required copy even with trailing source storage.
Checks preserve original pointers and native errno behavior; no source length
operand or preliminary native call is added.

`wcscpy` preserves the destination-start result; `wcpcpy` preserves its distinct
pointer to the copied NUL. Each canonical `WCharCursor` retains only the original
exclusive destination. Source loans are call-scoped; actual overlap, write and
retirement restrictions remain enforced. A direct `native:copy-cstr` can
copy the returned suffix, which is empty for `wcpcpy`. The cursor grants
no general dereference or position recovery. Existing counted `wcsncpy`/`wcpncpy` contracts and
controls retain their separate count-limited and padding behavior. See
[C23 N3220, 7.31.4.2.1](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf)
and the native [wcpcpy contract](https://man7.org/linux/man-pages/man3/wcpcpy.3.html).

`wcscat(destination, source)` and `wcsncat(destination, source, count)` use
the same generic `append-zero` relation over original canonical `WChar`
views. Termination and copied-prefix bounds count whole wide elements,
including nonzero values that contain zero bytes. Destination must already
terminate, and the final NUL must fit after the copied prefix. Counted source
access stops at an earlier NUL or exactly the original native count; zero
count retains backing and destination termination. These calls append without
padding and preserve the original pointers, count, native result/errno and
exclusive destination lender. A direct `native:copy-cstr` copies the completed
destination through the returned pointer. Source loans end with the call. See
[wcscat](https://man7.org/linux/man-pages/man3/wcscat.3.html) and
[wcsncat](https://man7.org/linux/man-pages/man3/wcsncat.3.html).

## Unlocked wide streams and restartable string audit

The original `fgetwc_unlocked`, `getwc_unlocked`, `getwchar_unlocked`,
`fputwc_unlocked`, `putwc_unlocked`, `putwchar_unlocked`, `fgetws_unlocked` and
`fputws_unlocked` contracts use the canonical native File, WChar and Wint types.
They preserve every original operand and native result/error. Availability is
optional and follows the selected native headers and feature profile. These
functions omit native stream locking; callers must coordinate concurrent access
and obey native orientation and update-stream sequencing. See the native
[unlocked stdio contracts](https://man7.org/linux/man-pages/man3/unlocked_stdio.3.html).

`fgetws_unlocked` bounds the complete original mutable output prefix and retains
its actual native result pointer with that buffer, including null at EOF/error.
`fputws_unlocked` uses the ordinary terminated-input staging contract: the shared
view excludes its terminator and rejects embedded zeros. Neither function retains
the unrelated stream. Equivalent user providers use the same bounds and loans.

The original `mbsrtowcs` and `wcsrtombs` contracts use initialized mutable
`ConstCharCursor` and `ConstWCharCursor` source slots, canonical Char/WChar/Size
and the caller's original MbState. Every native operand remains explicit. The
source slot advances or becomes null through its incoming lender contract;
old copies and conservative source restrictions survive those updates. Native
counts, Size results, errno and state updates remain unchanged.

Non-null outputs borrow the complete original count prefix, in WChar elements
or Char bytes respectively. Null output forwards the native query with its
ignored count, and null state selects libc's anonymous state. Callers serialize
anonymous state and LC_CTYPE changes; encoding errors leave state unspecified,
so independent conversion requires replacing it with a fresh initial value.

Source cursors must point into readable genuinely NUL-terminated native input
on entry. Their constructors retain original bounded backing and lenders but do
not certify termination, stage scratch or scan the input. The mutable cursor
aliases keep their separate native identity.
See the [native restartable string conversion contracts](https://sourceware.org/glibc/manual/latest/html_node/Converting-Strings.html).

Optional `mbsnrtowcs` and `wcsnrtombs` preserve all five native operands,
including an independent native input limit and output capacity. The input limit
counts original Char bytes or WChar elements respectively; capacity counts
WChar output elements or Char output bytes. The initialized source slot retains
its original lender and native advance/null/no-write publication. Native input
readability through NUL or the input limit remains a caller obligation; the
cursor certifies no terminator or extra readable extent. No source-view minimum,
scan, staged replacement input or hidden count is added.

Null output forwards the native query with output capacity ignored, while the
input limit and native state behavior remain active. In particular, do not
assume query means an unchanged conversion state. Partial multibyte input may
stop before the incomplete character or consume its bytes into state, depending
on the native implementation. Preserve that source/state pair for continuation;
replace unspecified state after errors before independent conversion. Null state
uses the native function's anonymous state and requires serialization along with
locale changes. Native results, errno and selected header/profile availability
remain unchanged. See [mbsnrtowcs](https://man7.org/linux/man-pages/man3/mbsnrtowcs.3.html)
and [wcsnrtombs](https://man7.org/linux/man-pages/man3/wcsnrtombs.3.html).

## Wide comparison and calendar formatting

`wcsncmp` and optional `wcsncasecmp` take canonical `ConstWCharCursor` inputs
and the original native `Size` count. Each original pointer must be readable
through its first NUL or all count elements, and remain valid at zero count.
Nonterminated count-limited input and early NUL with a larger count are both
preserved. Neither a source-view count limit, scan nor replacement terminated
string is added. Both calls preserve the full native signed result and leave
no input loan after returning; a caller's retained cursor keeps its own lender.
`wcsncasecmp` follows the caller's LC_CTYPE and native header/profile availability.
`wmemcmp` keeps its distinct complete-prefix array bounds, including after NUL.
The existing `wchar-buffers` group compares native results, errno, original
pointer identity and complete inputs for both provider origins, with genuine
nonnull zero-count backing and early-NUL native maximum counts. See the native
[counted wide comparison contract](https://man7.org/linux/man-pages/man3/wcsncmp.3.html).

`wcscasecmp` preserves its complete native signed result and uses the caller's
LC_CTYPE locale. Like `wcscmp`, both logical wide-string views stage a typed
terminator and reject embedded zeros. `wcsftime` forwards all four original
operands, using canonical `Calendar` storage and original counted writable
`WChar` output. Its format uses the existing checked terminated-array adapter.
Capacity includes the terminating element; the raw Size result excludes it.
Zero does not distinguish an empty formatted string from insufficient capacity,
and no failed-output contents are promised. Locale/timezone coordination and
valid native calendar fields remain caller obligations. Neither call retains
input loans after its scalar result. Native headers own extension availability.

`wcschr`, `wcsrchr`, `wcspbrk` and `wcsstr` require original views containing
a wide zero and return nullable native cursors borrowing the searched text.
An immediate explicit copy preserves the matching suffix. `native:position`
on the original shared window reports a wide element index, including a
matched terminator. General cursor dereference remains unsupported.
`wcstok` supports immediate typed copies under the continuation rules above.
`wcsdup` preserves its nullable native allocation. An explicit direct
`native:copy-cstr` consumes the owner and returns independent WChar elements.
A saved immutable allocation from the direct producer can also transfer
to the copy with `(native:copy-cstr (move saved))`. As for narrow strings,
a prior loan invalidates the termination proof. General pointer access
and copies through forwarded owners remain unsupported.
The counted `wcsncpy`/`wcpncpy` pointer-result contracts
are documented above, including nonterminated count-limited sources and early
NUL with a larger count; other writer families retain their separate native
input/output requirements.

## Native last-set-bit queries

Optional `strings.h` declarations `fls(value)` and `flsl(value)` preserve the
original native `int` and canonical `Long` bit patterns and return the native
one-based most-significant set-bit position, or zero for zero. Negative inputs
keep their native signed representation; the long operand is never narrowed to
int. Header and feature-profile availability remain native decisions. Both
bridge origins compare results and errno against independent native calls for
zero, separated and multiple bits, extrema and full-width long inputs.


## Unlocked bulk stream transfers

Optional actual `fread_unlocked` and `fwrite_unlocked` use the same checked
byte-product contract as `fread` and `fwrite`: the caller supplies the original
byte view, complete native `Size` element size and element count, and a borrowed
canonical `File`. Their product must fit that original view without native-width
overflow. Either zero operand is accepted, including when its companion is the
native maximum. The native return is an item count, including short transfers,
with no retained buffer or stream loan. EOF, errors, errno and partial-item
contents retain their native meaning. The caller owns stream synchronization;
availability follows the target's actual declarations without a fallback.

## Explicit nullable stream flushing

The nullable native pointer-owner borrow support from #2590 already permits
actual `fflush(&stream)` and `fflush(null)`. Optional `fflush_unlocked` uses the
same canonical File contract and explicit nullable operand: a present owner
retains close responsibility, while null creates no owner or loan and flushes
all output streams. Preserve native status and errno. Callers synchronize the
unlocked stream operation and exclude concurrent writers for all-stream flushes.
The stdio-locks fixtures observe private backing bytes before owner closure,
including unrelated output that must remain buffered for a stream-specific
call, subsequent output flushed by explicit null, balanced locks and cleanup.
See [native unlocked stdio](https://man7.org/linux/man-pages/man3/unlocked_stdio.3.html).

## Native rename extensions

Optional actual Linux `renameat2` and Darwin `renamex_np`/`renameatx_np` preserve
both caller pathnames, independent directory descriptors where declared, and the
complete unsigned flag mask. Public `RENAME_*` constants retain their native
values. C-string checks apply to both paths; results preserve native status and
errno. The bridge adds no emulation or fixed operands. Filesystem support for
no-replace, exchange, whiteout and other modes remains a native requirement.
The stock fixtures compare private native/Wove file pairs, descriptor-relative
paths, real successful replacement, no-replace success and EEXIST preservation
before owner cleanup through both origins and supported/absent profiles. See
[Linux rename](https://man7.org/linux/man-pages/man2/rename.2.html) and
[Darwin rename](https://keith.github.io/xcode-man-pages/rename.2.html).

## Descriptor formatted output

Optional actual `dprintf(descriptor, format, ...)` reuses the existing fprintf
raw-format and native variadic contract. Preserve the explicit descriptor,
complete native tail, integer/float promotions, output count or negative result,
and errno. The descriptor remains caller-owned and reusable after the call.
The bridge does not parse formats, validate their conversion language or insert
a stream/descriptor operand. Stock fixtures compare native binary output and
counts through both origins, no-tail calls, promoted operands, EBADF, subsequent
reuse and owner cleanup. Profile availability follows native declarations. See
[native dprintf](https://man7.org/linux/man-pages/man3/dprintf.3.html).

## Large-file stream entry points

Linux optional `fseeko64`, `ftello64`, `fopen64`, `tmpfile64` and `freopen64`
preserve their original native names and complete caller operands. They reuse
canonical `off64_t` (`Offset64`) and the existing fclose-owned `File` contract.
Seek/tell borrow the stream and preserve full native positions and errors;
constructors acquire ownership only on success. Reopen consumes the original
on every outcome and returns only the native replacement or null, including
explicit null-filename mode changes. Native feature definitions determine
availability; `_FILE_OFFSET_BITS=64` alone does not request these additional
names. Stock fixtures compare native calls, ordinary counterparts, offsets
beyond 32 bits without large writes, failure recovery and private-resource
cleanup through both origins. See the [GNU large-file stream interfaces](https://www.gnu.org/software/libc/manual/html_node/Opening-Streams.html)
and [native positioning](https://man7.org/linux/man-pages/man3/fseeko.3.html).

## Opaque large-file positions

Linux optional `fgetpos64` and `fsetpos64` use the complete native `fpos64_t`
object as `Position64`, alongside ordinary `Position`. Preserve the original
File borrow, exclusive getter output and shared setter input. A native position
is not a numeric offset: writable storage is not a saved position, failed output
must be ignored, and restore requires a successful capture on the same live
stream. The caller retains these native protocol obligations. Native status,
errno, EOF clearing and pushed-back-input rules remain intact. Stock fixtures
compare actual native calls and ordinary counterparts without inspecting layout
or padding; pipe-backed getter failures never restore failed/cross-stream data.
See [GNU portable positions](https://sourceware.org/glibc/manual/latest/html_node/Portable-Positioning.html).

## Large-file descriptor entry points

Linux optional `pread64`, `pwrite64`, `lseek64`, `ftruncate64` and `truncate64`
reuse the canonical native `sys/types.h` Offset64. They retain every original
descriptor, buffer, count, offset, origin and path operand. Native short counts,
cursor behavior, sparse-file semantics, status and errno remain unchanged;
raw descriptors remain caller-owned. Feature definitions govern availability,
and `_FILE_OFFSET_BITS=64` alone does not expose these additional names.
Fixtures compare both bridge origins with ordinary native counterparts using
bounded transfers and private files, including offsets beyond 32 bits without
large writes. See [positioned I/O](https://man7.org/linux/man-pages/man2/pread.2.html)
and [file truncation](https://man7.org/linux/man-pages/man2/truncate.2.html).

## Large-file vector entry points

Linux optional `preadv64`, `pwritev64`, `preadv64v2` and `pwritev64v2` reuse
canonical `sys/types.h` Offset64 with the existing Iovec lender and count
contracts. Every descriptor, vector prefix, offset and v2 flag bit remains
caller-supplied. Original readonly gather and genuine exclusive scatter
authority apply unchanged; invalid/no-access counts retain native behavior.
The v2 minus-one offset preserves current-position updates, while explicit
offsets and append flags keep their native cursor semantics. Native feature
definitions control availability; a large-file typedef alone does not expose
the corresponding functions. Both bridge origins retain bounded transfers,
sparse wide offsets, native errors and private-resource cleanup.

## Large-file status records

Linux large-file status calls `stat64`, `fstat64`, `lstat64` and `fstatat64`
use the existing optional native `Stat64` record. Paths, descriptor inputs and
lookup flags retain the native API contract; failed calls do not initialize
usable status output. Clang owns actual feature-profile availability.

## GNU effective-user access queries

Optional Linux `euidaccess` and `eaccess` retain the original path and mode
operands through the existing C-string contract. They preserve native return
status and errno without introducing a permission policy or credential change.
Clang owns actual feature-profile availability; both GNU names require the
extensions profile on the supported Linux headers.

## GNU native identity snapshots

Optional Linux `getresuid` and `getresgid` preserve real, effective and saved
outputs as three mutable scalars of the existing native Uid/Gid types. They
retain native status without changing credentials, assuming equal IDs or
introducing a wrapper. `_GNU_SOURCE` controls actual native availability.

## GNU process-local queries

Optional Linux `gettid` returns the existing native Pid for the calling thread,
and `group_member` accepts the existing native Gid and returns the original
native int. Both retain native behavior without PID-equality or membership
assumptions, emulation, credential changes or new provider dependencies.
Actual declaration and link availability are checked independently.

## Host and NIS domain names

`unistd.h` exposes native bounded `gethostname` and `getdomainname` calls with
the original buffer and capacity arguments. `getdomainname` preserves Linux's
`size_t` and Darwin's `int` capacity, native profile availability, status and
errno. Short output need not be terminated. No host configuration is changed.

## UTC calendar normalization

`time.h` exposes native `timegm` with the original exclusive canonical Calendar
and canonical Time result. Normalization, native errno, valid minus-one results
and profile availability stay with libc. No timezone/environment emulation or
new lifetime machinery is used. `timelocal` was audited separately and remains
unexposed; it is not synthesized as an alias.

## Darwin nanosecond clock queries

`time.h` exposes `clock_gettime_nsec_np` on macOS 10.12 and later, with the
existing canonical Clock parameter and stdint UInt64 result. The selected clock
controls monotonicity and suspension behavior. Zero reports native failure
through errno. The direct binding does not substitute another clock on Linux or
under hidden native profiles. Its guarded private UInt64 import leaves
independent time functions usable with incomplete user stdint replacements;
selected clock members still demand that exact canonical export.

## Darwin process taint query

Darwin's `issetugid()` returns the native `int` for the calling process.
The bridge preserves the result without comparing process IDs or changing
credentials. Clang controls visibility under restricted feature profiles.
The Linux provider does not export this Darwin interface.

## Darwin filesystem enumeration

Darwin's `getfsstat` takes a nullable array of `struct statfs` and an
independent signed byte capacity. The array contract counts records and
`c-ext-bytes` requires a byte view. Exposing the native call needs a byte
bound on a typed record loan while preserving the null count query.
