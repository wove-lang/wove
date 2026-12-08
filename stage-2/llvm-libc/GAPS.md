<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# C standard library bridge corpus

Current compiler boundary: bundled and user bridges are trusted declarations.
Wove checks their Wove types, arity, ownership, and lifetimes. Native spellings
are opaque and Clang processes emitted actual calls. No bridge-versus-header
prototype, macro-shape, result, or layout audit runs in the compiler; legacy
`c-ext-optional` and `c-ext-prototype` annotations do not request one.
The historical SDK/preparatory audits recorded below describe the evidence at
the time of each port, rather than a current compiler admission guarantee.
Required native representation and target facts still come from Clang.

The original fourteen-file corpus mirrors the archived directory at `8ac13c06`.
The current provider collection has grown beyond that starting inventory;
archive counts below describe the historical corpus, not current header or
member completeness. Providers use the ordinary `c-header` bridge and are
tested through installed bundled selections and equivalent project providers.
[Archived directory](https://github.com/wove-lang/.0.wove/tree/8ac13c06c422a2e2e9c66f59ec1a54f1fe106e52/stage-2/c-stdlib)

The bundled `sys/file.h.wove` provider exposes `flock` with the portable
`LOCK_SH`, `LOCK_EX`, `LOCK_NB`, and `LOCK_UN` flags. Descriptors remain caller
owned; shared-library publication uses its existing exclusive-lock contract. The `c-ext-export` pragma applies to
Wove definitions with bodies. Checked pointer/count export adapters lend
caller storage to those definitions. Bundled C imports use their own
bridge contracts.

## Ready member batch

[The recorded member batch #1366](https://github.com/wove-lang/wove/issues/1366) added
23 partial header providers. At that checkpoint, the bundle contained
74 provider modules and covered 69 of the 82 header names in the LLVM libc index. These are presence counts; they do not measure member completeness.
[The coverage tracker #318](https://github.com/wove-lang/wove/issues/318)
remains open.

| Header | Exposed slice | Deliberate omissions |
| --- | --- | --- |
| `utmpx.h` | Enumeration reset/close and Darwin history controls | Static returned records, inline character fields, and retained filename selection |
| `uchar.h` | Native `char16_t`, `char32_t`, and optional `char8_t` aliases | Stateful conversions and their buffer/state lifetimes |
| `threads.h` | Yield, timed sleep with nullable remainder, native thread identity queries, and scalar thread/mutex constants | Thread creation/ownership, TSS callbacks, mutex storage, and synchronization protocols |
| `syslog.h` | Close, mask control, `LOG_MASK`/`LOG_UPTO`, priority/facility extraction and composition, and scalar priority/facility/options | Retained `openlog` identity and formatted variadic logging |
| `sys/types.h` | Ten native scalar aliases: device, group, inode, mode, link count, offset, process, byte count, signed byte count, and user | Other platform typedefs; no assumption that every typedef is scalar |
| `sys/socket.h` | Create, listen, shutdown, socket pair, counted send/receive, checked option bytes with native value-result lengths, and selected message/socket constants | Address-taking calls and address/message/vector/ancillary/union/callback graphs |
| `sys/un.h` | Complete native address values, exact family and optional length fields, and immediate pathname access using the actual inline member count | Socket address-taking calls, implicit pathname lengths, `SUN_LEN` and abstract namespace policy |
| `sys/shm.h` | Native key/count aliases, `shmget`, and scalar flags | Mapping ownership and shared-memory control records |
| `sys/sem.h` | Native operation record/count, `semget`/`semop`, and fixed GETVAL/GETPID/GETNCNT/GETZCNT/IPC_RMID commands | Union variadic commands and unmodeled semaphore controls |
| `sys/msg.h` | Native key, `msgget`, and scalar flags | Message buffer layouts and control records |
| `sys/mman.h` | Native-mode shared-memory open/unlink and process lock/unlock controls | Mapping extents, ownership, and failure sentinels |
| `strings.h` | Native-width first-set-bit calls, checked case comparisons, and bounded byte compare/copy/zero | Returned interior aliases and permission to overlap independent Wove loans |
| `stdbit.h` | All 70 typed functions, 14 type-generic operations and four version/endian constants | The native header is unavailable in the local Darwin toolchain |
| `semaphore.h` | Checked-name unlink | Named-handle failure sentinels and unnamed semaphore initialization/destruction protocols |
| `search.h` | Table creation/destruction | Retained entries, search results, and callbacks |
| `sched.h` | Yield, policy limits, Linux process-policy/CPU queries, scalar policies, and native process parameter/interval calls | Affinity masks and variable CPU sets |
| `pwd.h` | Enumeration controls and caller-backed UID/name lookups with explicit status | Static record getters and nullable string projections; the record exposes only native UID/GID fields |
| `nl_types.h` | `NL_SETD` and `NL_CAT_LOCALE` | Catalog handles, the native failure sentinel, and borrowed message lifetimes |
| `netinet/tcp.h` | `TCP_NODELAY`, `TCP_MAXSEG`, and optional native keepalive idle/interval/probe-count identifiers | Other TCP option groups, protocol records/bitfields and option execution contracts |
| `netinet/in.h` | Native address/port values, opaque IPv6 predicates and readonly unspecified/loopback objects | IPv6 union/byte views, initializer macros and further packet layouts |
| `netdb.h` | Enumeration controls, copied error messages, and scalar error constants | Static database records and linked address-info result ownership |
| `net/if.h` | Native unsigned interface index lookup | Interface lists, retained names, and name-buffer extents |
| `mqueue.h` | Native descriptor/attribute types, close/unlink, and get/set attributes | Queue creation, timed transfers, and retained notifications |
| `arpa/inet.h` | Checked IPv4 parse and native-width byte-order conversions | Static formatting results and address buffer contracts |

`strxfrm` writes a bounded mutable byte view and preserves its native `size_t`
required length. A complete, terminated key exists only when that result is
smaller than the supplied capacity. The fixtures do not read indeterminate
truncated contents or pass a terminated key back through the checked C-string
input contract.

`strspn` and `strcspn` expose native byte-prefix lengths for accepted and
rejected byte sets through two checked C-string inputs. They preserve native
`size_t` results and count bytes independently of multibyte character boundaries
and locale. Set order and repeated bytes preserve the same membership tests.

Locale case comparisons use the existing shared `Locale` contract. Their
defining bundled header is `strings.h` on Linux and `xlocale.h` on Darwin.
Darwin's `xlocale.h` supplies these declarations after `string.h` has been
included. The locale-string fixture selects that ordinary C context explicitly.
Similarly, the selected Darwin strict POSIX `net/if.h` context needs
`sys/types.h` included first. These are native header requirements, not compiler
rules or automatic includes. Darwin also defines `PF_UNIX` and `PF_LOCAL` in
strict POSIX/X/Open contexts where their `AF_LOCAL` expansion is hidden. The
fixtures retain Clang's resulting error rather than inventing a usable value.

Explicit-locale `strcoll_l` and `strxfrm_l` borrow the existing `Locale` owner,
with `LC_COLLATE_MASK` available for an independent C locale. Their declaring
provider is `string.h` on Linux and `xlocale.h` on Darwin; the existing locale
fixture group retains both header contexts. These authored declarations are
trusted; Clang diagnoses native mismatches when compiling the emitted calls.

Each header has a grouped fixture under `tests/stage-2/cli/native/`, registered
in `headers/targets.tsv`; `strings-locales` is the additional shared locale
group. The existing harness installs the compiler outside the checkout and
tests bundled and equivalent project providers in C11, C17, and C23 across
the ISO, POSIX, X/Open, and extension profiles. Positive macro comparisons
share native compilations through the existing constant-batch protocol.
Unavailable constants and typedefs retain individual source-span expectations.
Native fixtures keep behavior assertions in Wove and compare values, records,
status/errno, and resource cleanup with independent C controls. Caller-owned
socket and IPC descriptors have explicit cleanup. Copies of native error text
do not promise that native shared scratch storage is thread-safe; callers must
serialize invalidating operations where their C library requires it.

The local native evidence is Darwin arm64. `uchar.h`, `threads.h`, `stdbit.h`,
and `mqueue.h` are absent from the inspected Darwin SDK/resource roots, so their
runtime fixtures are selected only on Linux. Retained glibc SDK admission and
generated-C compilation are separate cross-target evidence, without a Linux
link or runtime claim. The existing Ubuntu C interop header target supplies
the native Linux execution path after integration.

The ready batch initially left `sys/select.h`, `pthread.h`, `ndbm.h`, `libgen.h`, and
`regex.h` excluded. The bounded pthread query follow-up below adds a partial
query provider; the later identity-only slice adds native pthread IDs without synchronization or management. The central `aio.h`, `complex.h`, `iconv.h`,
`setjmp.h`, `stdfix.h`, `sys/uio.h`, and `sys/un.h` interfaces
also remain outside this batch. The descriptor-set follow-up now exposes `sys/select.h` through existing native record loans. The focused libgen follow-up below exposes
owned pathname-component snapshots through existing contracts. The focused termios control-character follow-up
exposes immediate indexed storage through the selected native extent.
The Unix-domain address follow-up below adds `sys/un.h` fields through the
generic member-derived inline count, without a platform capacity literal.

## Source forms

- Each bridge starts with `bridge c-header` and the quoted original header,
  including its angle brackets. The bridge metadata follows the header. A
  bodyless `fn` records the Wove
  parameter and return types. Its optional `(c-name "symbol")` records the
  native spelling when it differs. An omitted archive result becomes
  `(returns void)`. Fixed C operands inside `params` accept i32 header
  constants, checked signed i32 literals, and a literal null with an
  explicit native pointer type.
- `(c-type "native spelling")` preserves the header type on an alias, record,
  or enum. `(& T)` and `(mut T)` borrow native scalar, record, or
  resource storage. `(& ([] T))` and `(mut ([] T))` represent borrowed spans.
  An `optional` result containing an `([] T)` owner preserves null and
  successful ownership separately. `fn-type` records a callback signature.
- Native `const`, `let`, and `let-mut` distinguish header constants,
  read-only values, and writable lvalues. A `cfg` directive stays on its
  declaration or `decls` group, preserving the archive's selection order.
- Each archived active `c_*` annotation is a directive under its
  declaration's `@pragma`. Named arguments use forms such as
  `(drop fclose)` and `(field d_name)` in their original argument order.
  `disabled` has a documentation entry and no operands. Its text retains
  the original comment delimiters, rationale, and declaration sketches.

The current parser and renderer can read these forms structurally. The seed
skips bridge members. Stage 2 resolves selected native integer aliases and
record views and lowers checked record fields and call-scoped borrows.
Further activation requires the declaration, type, selection, and lowering
work below. [Seed bridge behavior](../LANGUAGE-SUBSET.md#imports-and-c-headers)

## Bundled `<sys/wait.h>` coverage

`IdType` keeps the SDK's `idtype_t` spelling. `P_ALL`, `P_PID`, and
`P_PGID` are native values of that type. `waitid` lends a complete
`siginfo_t` for one call and exposes the six child-status fields,
including the glibc child member aliases. The installed fixture
observes an exited child by PID and process group with `WNOWAIT`, reaps
it with `P_ALL`, and checks `ECHILD` after collection.

Darwin exposes `waitid` outside the `_ANSI_SOURCE` profile. glibc
exposes it with POSIX.1-2008, extended X/Open, and the audited default
and GNU extension profiles. The driver checks the selected function,
complete record, and optional option macros against the header.
Select `Id`, `IdType`, and the typed selector constants in profiles
that supply their C declarations. Conditional scalar typedef
selection is tracked separately. [Optional scalar typedefs #638](https://github.com/wove-lang/wove/issues/638)

The audit covered both Clangs, both SDK architectures, C11, C17, and
C23. `wait`, `waitpid`, `WNOHANG`, `WUNTRACED`, and the ordinary
status macros remain available across the audited profiles. Older
glibc profiles also omit the function-like macro `WIFCONTINUED`.
`wait3` and `wait4` use a complete `ResourceUsage` record from
`<sys/resource.h>` and return the native `pid_t`. They accept a mutable
integer status loan or explicit null. The installed fixture forks and
reaps a child for each call, compares the exit status and projected
usage with C, and verifies that a subsequent wait reports `ECHILD`.
Both calls are native extensions on Darwin. On glibc, both appear with
miscellaneous extensions and the older X/Open 500 profile also exposes
`wait3`. Both status and usage slots now opt into `c-ext-nullable` through
the existing mutable native-record contract from
[closed #686](https://github.com/wove-lang/wove/issues/686).
[The activation batch #1239](https://github.com/wove-lang/wove/issues/1239)
adds bundled/project null-usage and both-null runs, preserves present usage
and unavailable-profile cases, and retains rejection when a project provider
omits the opt-in. See the [bounded reconciliation](#bounded-merged-compiler-reconciliation)
for the earlier readiness evidence.

The audited Darwin and glibc extension profiles expose `WCOREDUMP`.
Wove returns the original integer mask, verified as 0 or 128 with
synthetic statuses. The bridge uses ordinary `c-ext-macro`. Clang reports
the missing expansion if the C profile hides it. The audited SDKs
omit the POSIX.1-2024 spelling `WCORE_DUMPED` in every tested profile.
The archive sketch remains disabled.
[LLVM libc wait checklist](https://libc.llvm.org/headers/sys/wait.html)

## Active archive declarations

Header/member lists below describe the archived inventory; the contract column
describes the current boundary. Authored bridge declarations are trusted. SDK
audits and native fixtures are separate evidence from compiler admission.

| Header and declarations | Form or contract | Compiler behavior needed |
| --- | --- | --- |
| All fourteen headers and their active members | `(bridge c-header "<header>" …)`, bodyless `fn`, and `(c-name "symbol")` | Resolve a selected member from the declared header. Bind its Wove name and exact C name, check Wove calls against the authored signature, and emit the include, call and link dependencies. Clang diagnoses native names and incompatible calls when compiling the selected header context. |
| `dirent.h` aliases for stream positions, GNU byte counts and offsets, `fcntl.h` typedefs, `math.h` floating and integer aliases, `signal.h` signal types, `spawn.h` attributes and actions, `stdio.h` file and position types, `sys/stat.h`, `sys/wait.h`, `time.h`, and `unistd.h` aliases | `(type Name (c-type "…"))` | Native aliases retain the selected C spelling and nominal identity in their supported value and reference positions. Scalar categories, conversions and extent operands follow their existing declared Wove contracts. |
| `fcntl.h` `Lock`, `spawn.h` `Scheduling`, `sys/stat.h` `Timespec` and both `Stat` views, `sys/wait.h` `SignalInfo`, and `time.h` `Stamp` | `struct` with `c-type` and `fields` | Allocate, borrow, and read the header's complete native object. The Linux and macOS `Stat` fixtures cover target-specific timestamps and native field types. The installed `waitid` test checks the native child-status view in `siginfo_t` on Darwin and glibc. |
| `sys/wait.h` `IdType` | `type` with `c-type` and typed `const` declarations | The native `idtype_t` carries the selected header values for `P_ALL`, `P_PID`, and `P_PGID`. |
| `time.h` `Clock` | `type` with `c-type "clockid_t"` and typed `const` | Keep the native `clockid_t` argument and the live C `int` constant as distinct types. |
| `errno.h`, `fcntl.h`, `math.h`, `signal.h`, `spawn.h`, `stdio.h`, `sys/stat.h`, `sys/wait.h`, and `unistd.h` constant declarations | `const` with an explicit type | Select integer constants with their declared Wove types; Clang diagnoses native value and constant-expression constraints during compilation. `UTIME_NOW` and `UTIME_OMIT` already use target-selected i32/i64 declarations. |
| `errno.h` `errno`, `math.h` `signgam` and floating values, `stdio.h` standard streams, `unistd.h` `optind`, `opterr`, `optopt`, and `environ` | Typed `let` and `let-mut` | Read scalar lvalues and borrow standard streams live. Writable scalar bindings such as `errno` retain the original C lvalue. Read-only expression macros and copied snapshots have separate contracts. |
| `math.h` native floating aliases and Darwin half-width family | `float_t`, `double_t`, `long double`, and target-selected `f16` | Preserve the native floating representation in named aliases and out pointees. The Darwin half family still needs its feature and deployment contract. |
| `dirent.h` raw reads and `fdclosedir`, guarded members in `errno.h`, `fcntl.h`, `math.h`, `signal.h`, `spawn.h`, `stdlib.h`, `sys/stat.h`, and `unistd.h` | `(cfg (all …))`, `any`, `os`, `arch`, `os_min`, feature names | The native driver passes Clang's effective OS, architecture, and macOS deployment through source and scalar bridge selection. Feature selection and additional member shapes remain pending. |
| `fcntl.h` `fcntl_*` | `(const command i32 F_GETFD)` and `c-name` | Stage 2 supplies checked i32 header constants in the native fixed prefix. The Wove caller supplies only the ordinary operands. |
| Native pointer parameters across the corpus, including `math.h` `frexp`, `fcntl.h` lock operations, and `time.h` `clock_gettime` | `(& T)`, `(mut T)`, typed and byte slices | Lower declared native pointees and maintain borrow lifetimes through the call. Allow writable out parameters only through the applicable mutable views. |

### Bridge directives

The archived corpus carried 537 active `c_*` directives and 24 `cfg` directives.
The archive supplied two commented `#[c-ext-macro]` lines for the wait
provider. The current `sys/wait.h.wove` activates `WCOREDUMP` and keeps
`WCORE_DUMPED` omitted. Counts below describe the archive, including its
commented sketches.

| Directive and count | Header and affected declarations | Compiler behavior needed |
| --- | --- | --- |
| `c-ext-array` · 15 | `dirent.h` `getdirentries{,64}`, `stdio.h` `fgets`, `sys/stat.h` `futimens` and `utimensat`, `unistd.h` `getgroups`, `pipe`, `pipe2`, `confstr`, `gethostname`, `getlogin_r`, `readlink{,at}`, `getcwd`, and `ttyname_r` | The scalar bridge checks literal and named element counts for shared and mutable slices of built-in and native integers. The native fixture exercises `pipe`. Complete native record slices are verified by the poll fixture. Nullable array arguments still need their own lowering. |
| `c-ext-bytes` · 8 | `dirent.h` `getdents64`, `stdio.h` `fread`, `fwrite`, and `snprintf`, `unistd.h` `read`, `write`, `pread`, and `pwrite` | The scalar bridge checks byte counts and products for shared and mutable slices, including native integer factors. The native fixtures exercise `fread`, `fwrite`, and bounded `snprintf`, including zero capacity and an oversized count. Guarded declarations also need target selection. |
| `c-ext-bytes-nonpositive` · 1 | `unistd.h` `swab` | Explicit count-only byte access: nonpositive integer counts check zero accessed bytes; positive counts retain byte bounds. The original signed native count and call effects are preserved. User and bundled bridges share this rule; strict `c-ext-bytes` stays unchanged. |
| `c-ext-callback` · 2 | `stdlib.h` `atexit` and `at_quick_exit` | Stage 2 passes a direct scalar function reference with executable lifetime; Clang compiles the native registration call. The registered function remains valid through the corresponding process exit. |
| `c-ext-cstr` · 56 | Text inputs in `dirent.h`, `fcntl.h`, `math.h`, `signal.h`, `spawn.h`, `stdio.h`, `stdlib.h`, `sys/stat.h`, and `unistd.h` | Shared and mutable byte slices have checked, call-scoped conversion. Mutable views get full-length copy-back, and borrowed results are copied while that storage is live. |
| `c-ext-cstr-raw` · 3 | `stdio.h` `fprintf`, `printf`, and `snprintf` | Fixed format arguments use raw, call-scoped conversion that preserves embedded NUL bytes. |
| `c-ext-cstrs` · 6 | `spawn.h` `posix_spawn` and `posix_spawnp`, `unistd.h` `execv`, `execve`, `execvp`, and `fexecve` | The scalar bridge copies shared owned-byte rows to a terminated native table. The bundled `posix_spawnp` fixture verifies argument boundaries, empty rows, and environment transfer. |
| `c-ext-init` · 2 | `spawn.h` `posix_spawn_file_actions_init` and `posix_spawnattr_init` | A mutable loan of inactive caller-owned storage activates destruction on a zero i32 status. The bundled spawn file-action fixture exercises initialization, use, and cleanup. |
| `c-ext-macro` · 124 | `assert.h` `assert`, `math.h` macro functions and read-only macro values, `sys/stat.h` `S_IS*` and `S_TYPEIS*`, `sys/wait.h` wait status macros | Stage 2 captures arguments once in source order before expanding value macros such as `S_ISREG` and `S_TYPEISMQ` or statement macros such as `assert`. Additional object-like macro types still need lowering. |
| `c-ext-null` · 1 | `stdlib.h` `realpath` | Stage 2 supports the allocating `realpath` slot. It requires literal `null` and passes C `NULL`. |
| `c-ext-nullable` · 12 | `signal.h` `sigprocmask`, `pthread_sigmask`, `psignal`, `spawn.h` `posix_spawn{,p}`, `stdio.h` `freopen`, `fflush`, `perror`, `sys/stat.h` `futimens`, `utimensat`, `sys/wait.h` `wait`, `waitpid` | Native mutable scalar loans, shared native scalar aliases, shared or mutable complete native records, checked shared C strings, and synchronous C callbacks accept explicit null. Native handle references and nullable array descriptors still need their own contracts. |
| `c-ext-optional` · 289 | `math.h` optional functions, constants, and globals. The `fromfp`, `ufromfp`, `fromfpx`, and `ufromfpx` families use `__STDC_VERSION_MATH_H__`. The `totalorder` and `totalordermag` families retain legacy optional/prototype markers on authored const-pointer signatures. | These legacy markers do not probe native availability or validate bridge signatures. Wove checks the authored declarations; Clang diagnoses actual native uses under the selected flags. The recorded SDK availability audits are separate evidence. |
| `c-ext-owned` · 4 | `dirent.h` `Directory`, `stdio.h` `File`, `spawn.h` `Actions` and `Attributes` | The `c-header` provider supports pointer results as local owners with null preservation and lexical destruction. A `(& T)` or `(mut T)` parameter can lend a present owned pointer for a call, with exclusive access for the mutable loan. A bare owner parameter consumes an explicit move. Storage owners allocate the exact C representation and track activation separately from the allocation. Nullable storage borrows and integer handles need further lowering. |
| `c-ext-snapshot` · 12 | `dirent.h` `readdir{,64}`, `stdio.h` `fgets`, `stdlib.h` `getenv`, `mkdtemp`, `realpath`, `string.h` `strerror`, `unistd.h` `mkdtemp`, `environ`, `getcwd`, `getlogin`, and `ttyname` | Stage 2 copies borrowed and allocating `cstr` function results and `cstrs` globals such as `environ`. Stage 2 also copies fixed inline `char` fields within their declared extent. The bundled `readdir` snapshots the terminated name returned by the native API, including extended entries. The Linux `readdir64` binding snapshots the name using the same field-and-extent contract. |
| `c-ext-variadic` · 16 | `fcntl.h` `open`, `openat`, and `fcntl_*`, `stdio.h` `fprintf`, `printf`, and `snprintf` | Named and open tails check Wove arguments against the authored fixed prefix and use native default promotions; Clang compiles the actual header call. The fixed-command `fcntl_getfd`, `fcntl_getfl`, and `fcntl_getown` queries use an empty tail. Fixtures cover those queries, typed `fcntl` updates and opening modes, and the three open stdio bindings. |

## Native owner composition

Ordinary Wove helpers can return the selected `File` and `Directory`
pointer owners from the existing bundled stdio and directory providers.
A returned handle can already be missing. A present handle is owned and
released by its eventual caller. The SQLite fixture also transfers a
statement acquired through a native output argument. The Stream Merge
fixture owns both bundled pointer types in nested structs stored in an
owned array. A tracked fixture checks native pointer-out initialization of
a field, null checks, direct consuming calls, partial moves, and cleanup
of both removed and remaining rows.
The tested calls use the existing bundled declarations. Caller-owned
storage contracts such as spawn `Actions` and `Attributes` retain their
local allocation and initialization rules.

## Borrowed native record snapshots

The bundled Darwin `<grp.h>` bridge uses one record mapping for
`getgrnam`, `getgrgid`, `getgruuid`, and `getgrent`. Wove copies the
thread-local return into an owning result before another lookup or
enumeration reset can affect it. The explicit `(lifetime thread_local)`
clause promises that the record and every nested pointer stay live during
the copy, including during native calls on other threads. The mapping
covers the native GID, name, nullable password, and every member string.
A relocated compiler exercises
all four functions through C-header selectors, including missing results,
enumeration resets, and independent worker lookups. The source graph
resolves the ordinary layout privately through the fix in #663.

## Caller-backed native group records

The bundled reentrant `<grp.h>` functions preserve libc status and lend a
present result from the caller's record and byte buffer. The loan pins
both inputs while the caller uses the group fields. The bounded strings
and the null-terminated member table stay inside the supplied byte extent.
Darwin can return an unaligned member table. Wove reads its slots without
requiring native pointer alignment. On glibc the installed fixture reads a
temporary stream, passes the complete borrowed record to `putgrent`, and
verifies the GID, name, password, and members after reading it back.

## Fixed native operands

The eleven existing `fcntl.h` fixed commands use header constants. Both
empty-tail queries and named variadic updates are covered by the native
fixtures. No other checked-in provider uses a fixed operand with a signed
literal or typed null. The standalone SQLite fixture passes `-1` and
`const char **` null to `sqlite3_prepare_v2` and tests its statement
pointer-out contract. A project bridge for `realpath` also exercises a fixed
null with a copied C string result. `strtold` still needs a native `long double` result
and a lifetime contract for an end pointer into the input string.


## Bundled assert coverage

Both compiler inventories load `assert.h.wove`. The installed fixture
imports `assert` through `use c-header` from a separate project. It builds and
links in C11, C17, and C23. The focused tests check an enabled success, an
enabled failure that raises `SIGABRT`, and a disabled assertion whose Wove
condition still runs once. [Compiler prerequisite](https://github.com/wove-lang/wove/pull/512)

Apple Clang 21 reported the following members when preprocessing the macOS
27.2 SDK for arm64 and x86-64 and the Debian 13 `libc6-dev`
`2.41-12+deb13u5` headers for aarch64 and x86-64 Linux. All four targets were
checked in C11, C17, and C23, with and without `NDEBUG`. The Wove-emitted
assertion compiled for all four targets. The macOS targets also linked.
[Debian arm64 headers](https://packages.debian.org/trixie/arm64/libc6-dev/download) · [Debian amd64 headers](https://packages.debian.org/trixie/amd64/libc6-dev/download)

| Member | Availability and disposition |
| --- | --- |
| `assert` | Available in all tested target and C mode combinations. The bundled statement macro takes a Wove `bool` and uses the native `NDEBUG` policy after evaluating that argument. |
| `static_assert` | C11 and C17 provide a declaration macro for `_Static_assert`. C23 supports `static_assert` as a keyword without the header. Both tested header sets also publish the compatibility macro in C23. The provider keeps it disabled because Wove needs declaration-time constant expressions and diagnostic text. |
| `__STDC_VERSION_ASSERT_H__` | Absent in all tested combinations. The C23 header-version macro is listed by LLVM libc. The recorded SDK absence is the provider omission rationale. |

[LLVM libc checklist](https://libc.llvm.org/headers/assert.html) · [C11 draft §7.2](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) · [C23 draft §§6.4.1, 6.7.11, and 7.2](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf)

## Bundled ctype coverage

The installed compiler selects `ctype.h.wove` through `use c-header`.
The native fixtures exercise each callable declaration and each exported
classification mask. Target fixtures also reject the opposite platform's
extensions.

Apple Clang 21 inspected the macOS 27.2 SDK for arm64 and x86-64 with
`_DARWIN_C_SOURCE` and Debian 13 glibc 2.41 headers for aarch64 and x86-64
Linux with `_GNU_SOURCE`. The listed members and signatures were the same
in C11, C17, and C23 for each target.

| Members | Availability and disposition |
| --- | --- |
| `isalnum`, `isalpha`, `isblank`, `iscntrl`, `isdigit`, `isgraph`, `islower`, `isprint`, `ispunct`, `isspace`, `isupper`, `isxdigit`, `tolower`, `toupper` | Both header sets provide these as `int(int)`. The shared declarations cover the ISO C classifiers and conversions. |
| `isascii`, `toascii`, `_tolower`, `_toupper` | Both header sets expose these with the tested feature macros. The underscore-prefixed conversions use the argument-capturing C macro contract. |
| `digittoint`, `ishexnumber`, `isideogram`, `isnumber`, `isphonogram`, `isrune`, `isspecial`, `ct_rune_t`, `rune_t` | Darwin extensions. The two aliases retain their header spellings. The seven functions have `int(int)` prototypes. |
| `isctype` and `_ISupper`, `_ISlower`, `_ISalpha`, `_ISdigit`, `_ISxdigit`, `_ISspace`, `_ISprint`, `_ISgraph`, `_ISblank`, `_IScntrl`, `_ISpunct`, `_ISalnum` | glibc extensions with the tested GNU feature mode. The fixture checks each mask through `isctype`. |
| `locale_t`, `newlocale`, `LC_CTYPE_MASK` | The acquisition bridge exposes the same opaque pointer typedef on both targets. It passes a fixed null base to the native `newlocale` function and releases present handles with `freelocale`. The macOS destructor returns `int` and glibc declares `void`. [Pointer typedefs](https://github.com/wove-lang/wove/pull/518) |
| `isalnum_l`, `isalpha_l`, `isblank_l`, `iscntrl_l`, `isdigit_l`, `isgraph_l`, `islower_l`, `isprint_l`, `ispunct_l`, `isspace_l`, `isupper_l`, `isxdigit_l`, `tolower_l`, `toupper_l` | glibc declares them in `<ctype.h>`. macOS declares them in `<xlocale.h>` with `<ctype.h>` visible. Both use the same defining locale owner from `<locale.h>`. The two fixtures exercise all fourteen borrowed calls. [Cross-header type dependencies](https://github.com/wove-lang/wove/pull/520) |
| `digittoint_l`, `ishexnumber_l`, `isideogram_l`, `isnumber_l`, `isphonogram_l`, `isrune_l`, `isspecial_l` | Darwin publishes these additional `int(int, locale_t)` declarations in `<xlocale.h>`. The Darwin fixture exercises all seven. |
| `isascii_l`, `toascii_l` | GNU macros in glibc `<ctype.h>` under `_GNU_SOURCE`. The shared locale operand is checked and captured before the expansion. Its `c-ext-macro-discard` marker gives the native comma operand a `void` cast and preserves strict warnings. The fixture verifies ASCII range and low-seven-bit results, including non-ASCII inputs. [Compiler prerequisite #522](https://github.com/wove-lang/wove/issues/522) |

The macOS scanner also saw `size_t`, `wchar_t`, and `wint_t` through system
includes. Their bridge aliases belong with the headers that define their
public C interfaces.

[LLVM libc checklist](https://libc.llvm.org/headers/ctype.html) · [Debian arm64 headers](https://packages.debian.org/trixie/arm64/libc6-dev/download) · [Debian amd64 headers](https://packages.debian.org/trixie/amd64/libc6-dev/download)

## Bundled dirent coverage

Both drivers load the existing provider from `dirent.h.wove`. The
installed-compiler fixtures cover ownership transfer from `fdopendir`,
descriptor access through `dirfd`, ownership consumption through
`closedir`, and a `telldir` position passed back to `seekdir`. They also
verify that `rewinddir` returns to the first entry and that `readdir`
snapshots remain valid after another call and after closing the stream.
The borrowed-entry fixture reads the native fields and copies the name
while the stream is borrowed. It compares native and large-file records
on glibc and checks Darwin's seek offset and name length.

Returned and borrowed name snapshots declare `d_name` and the native
record byte extent `d_reclen` through `c-ext-snapshot`. The shared bridge
contract uses the actual C field offset and copies through the first
terminator inside the reported extent. The borrowed projections use
`(from entry)` to retain the original stream loan through the copy.
[Shared snapshot contract #699](https://github.com/wove-lang/wove/pull/699)

Clang exposed the same selected members in C11, C17, and C23 on arm64 and
x86-64 with the macOS 27.2 SDK and Debian glibc 2.41. The audit used the
driver's Darwin and GNU feature definitions. The supported members and
remaining SDK differences are listed below.
[LLVM libc dirent checklist](https://libc.llvm.org/headers/dirent.html)

| Members | Coverage or outstanding contract |
| --- | --- |
| `DT_UNKNOWN`, `DT_FIFO`, `DT_CHR`, `DT_DIR`, `DT_BLK`, `DT_REG`, `DT_LNK`, `DT_SOCK`, `DT_WHT`, `IFTODT`, `DTTOIF` | Darwin and glibc expose these under the driver's feature flags. The fixture checks each type against its mode bits, including permission-bit masking. |
| `MAXNAMLEN`, `DIRBLKSIZ` | The fixture checks the name limit on both SDKs and the Darwin-only block size. |
| `DIR`, `opendir`, `fdopendir`, `closedir`, `dirfd`, `readdir`, `rewinddir`, `seekdir`, `telldir` | The provider owns `DIR *` and returns copied entry names. Installed fixtures exercise stream creation, descriptor transfer, navigation, and snapshot ownership. |
| `struct dirent`, `struct dirent64`, `ino_t`, `ino64_t`, `readdir_entry`, `readdir64_entry`, `entry_name`, `entry64_name` | The optional record borrows the stream exclusively, preserving EOF and error as a null result. Both records expose `d_ino`, `d_reclen`, and `d_type`. Darwin also exposes `d_seekoff` and `d_namlen`, while glibc exposes `d_off`. The explicit name accessors snapshot the terminated `d_name`, including bytes beyond the nominal glibc field extent. [Compiler prerequisite #531](https://github.com/wove-lang/wove/issues/531) |
| `readdir64`, `getdents64`, `getdirentries`, `getdirentries64` | The 64-bit Linux provider snapshots the wide name before the stream can reuse it. It checks byte or element counts and keeps the raw read results and native position outputs. The emitted fixture builds against glibc in all audited C modes. Darwin redirects its `getdirentries` declaration to an unavailable symbol under the current 64-bit inode ABI, as confirmed by a link with the macOS 27.2 SDK. [glibc directory reads](https://sourceware.org/glibc/manual/latest/html_node/Low_002dlevel-Directory-Access.html) |
| `fdclosedir` | macOS deployment 26.4 and later can consume the owned stream and transfer its open directory descriptor to the caller. The installed fixture adopts it into a second stream, reads an entry, and closes it. Selection uses Clang's effective deployment and queries the native declaration in the selected SDK. Direct imports are checked at macOS 26.3 on both architectures and on Linux, where the member is unavailable. [Compiler prerequisite #535](https://github.com/wove-lang/wove/issues/535) |
| `readdir_r`, `readdir64_r` | Deprecated interfaces require storage sized for the native name limit and return a nullable alias into caller storage. |
| `scandir`, `scandirat`, `fdscandir`, `scandir64`, `scandirat64`, `alphasort`, `alphasort64`, `versionsort`, `versionsort64` | The scanning calls need ownership for the allocated pointer vector and entries, plus borrowed native-record callbacks. The comparators need indirect borrowed entry pointers. |
| `scandir_b`, `scandirat_b`, `fdscandir_b` | The Darwin variants require a C Blocks callback ABI. |
| `posix_getdents`, `struct posix_dent`, `reclen_t`, `DT_MQ`, `DT_SEM`, `DT_SHM`, `DT_TMO` | The audited SDKs do not expose these POSIX.1-2024 members. |

## Bundled errno coverage

Both drivers load `errno.h.wove`. The installed-compiler fixture reads and
writes the `errno` lvalue and restores the original value. It selects and
evaluates every error code in the provider for its target.

Clang preprocessing with Wove's feature definitions exposed 89 shared
error codes, 20 additional Darwin codes, and 45 additional glibc codes.
Each platform had the same entries across arm64, x86-64, C11, C17, and C23
in the macOS 27.2 and Debian glibc 2.41 headers. The ISO C names are
`EDOM`, `EILSEQ`, and `ERANGE`. The remaining codes follow the audited
SDKs. [LLVM libc errno checklist](https://libc.llvm.org/headers/errno.html)

Both SDKs alias `EWOULDBLOCK` to `EAGAIN`. glibc also aliases
`EDEADLOCK` to `EDEADLK` and `ENOTSUP` to `EOPNOTSUPP`. The fixture
checks those relations and Darwin's distinct `ENOTSUP` and
`EOPNOTSUPP` values. Darwin's `__error` and glibc's
`__errno_location` are reserved implementation spellings called by the
header's `errno` macro.

glibc exposes the writable `char *` lvalues `program_invocation_name`
and `program_invocation_short_name` in the GNU feature profile. Reads
copy the native value into an optional owner. Assignments through either
Wove spelling retain writable literal storage for the life of the
executable. The installed fixture checks native edits, repeated use of
an assignment site, null reads, and restoration of both original
pointers. Clang reports the missing declarations under strict POSIX
flags. [Writable string lvalues](https://github.com/wove-lang/wove/pull/668)

## Bundled dlfcn coverage

Both drivers load `dlfcn.h.wove`. The installed-compiler fixture opens
a library, releases the handle, and verifies that `dlerror` consumes the
loader error and leaves the copied message readable. It also exercises
the native null filename form of `dlopen`.

Clang exposed the same members for each platform across the macOS 27.2
SDK and Debian glibc 2.41 target matrix. Clang prints the Darwin preflight
result as `_Bool` before C23 and `bool` in C23.
[LLVM libc dlfcn checklist](https://libc.llvm.org/headers/dlfcn.html)

| Members | Coverage or outstanding contract |
| --- | --- |
| `dlopen`, `dlclose`, `dlerror` | The bridge owns the loader reference until explicit or lexical close. The error snapshot copies borrowed bytes from the current thread's diagnostic. |
| `RTLD_LAZY`, `RTLD_NOW`, `RTLD_LOCAL`, `RTLD_GLOBAL`, `RTLD_NOLOAD`, `RTLD_NODELETE` | Driver feature flags expose the integer modes on both SDKs. The fixture passes each flag through the loader API. |
| `dlopen_preflight`, `RTLD_FIRST` | Darwin-only. The fixture checks a missing and a linked path and opens the loaded image with the first-image flag. |
| `dlmopen`, `Lmid_t`, `LM_ID_BASE`, `LM_ID_NEWLM` | glibc namespace selection with an owned handle result. The fixture uses the base namespace and checks the new-namespace sentinel. |
| `RTLD_BINDING_MASK`, `RTLD_DEEPBIND`, `RTLD_DI_*`, `RTLD_DL_LINKMAP`, `RTLD_DL_SYMENT` | glibc integer flags and request codes. The installed fixture evaluates each selected name. |
| `DLFO_STRUCT_HAS_EH_COUNT`, `DLFO_STRUCT_HAS_EH_DBASE`, `DLFO_EH_SEGMENT_TYPE` | glibc exposes the two record field flags on both audited ABIs. The fixture verifies both are zero. The segment-type macro needs the ELF segment constant from `<elf.h>` at the point of expansion. |
| `RTLD_DEFAULT`, `RTLD_NEXT`, `RTLD_SELF`, `RTLD_MAIN_ONLY` | The native pointer sentinels need a borrowed pointer value contract. `RTLD_SELF` and `RTLD_MAIN_ONLY` are Darwin-only. |
| `dlsym`, `dlvsym` | Typed symbol addresses must keep the loaded object live. A null value needs to remain distinct from a loader diagnostic. |
| `dladdr`, `dladdr1`, `dlinfo`, `Dl_info`, `Dl_info_t`, `Dl_serinfo`, `Dl_serpath`, `dl_find_object` | Native address and flexible-array fields and request-specific pointer outputs need exact compiler contracts. The provider records the reserved glibc profiling and object-inspection extensions. |

## Bundled fcntl coverage

The hosted provider is loaded from `fcntl.h.wove` in both compiler inventories.
The installed fixture verifies the twelve newly covered shared constants, including
the distinct Darwin and glibc values for lease and open-file-description lock commands.

Clang exposed 127 object-like macros and one function-like macro in the audited Darwin
fcntl families, and 125 object-like macros in Debian glibc 2.41. Macro names were stable in
C11, C17, and C23 on both architectures. On glibc, `O_DIRECTORY`, `O_DIRECT`,
`O_NOFOLLOW`, and `O_TMPFILE` have architecture-specific values. Darwin's
`O_POPUP` and glibc's `DN_MULTISHOT` have unsigned native expression types.

| Members | Coverage or outstanding contract |
| --- | --- |
| `O_ASYNC`, `O_FSYNC`, `O_NDELAY`, `LOCK_EX`, `LOCK_NB`, `LOCK_SH`, `LOCK_UN` | Expose and verify the shared legacy open flags and BSD advisory-lock constants with their native values. |
| `F_GETLEASE` | Query the descriptor's lease on Linux or its file's lease on Darwin. The fixture checks the unlocked value and invalid-descriptor error. |
| `F_SETLEASE` | Bind the public glibc setter with its integer mode and exercise acquisition, query, and release in the Linux fixture. Darwin requires the private file-leases entitlement, which produced `EPERM` for the unentitled caller during the native audit. The Darwin provider retains the command constant and the integer encoder. [Linux lease commands](https://man7.org/linux/man-pages/man2/F_SETLEASE.2const.html) · [XNU file-lease authorization](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/vfs/vfs_subr.c#L12033) |
| `F_OFD_GETLK`, `F_OFD_SETLK`, `F_OFD_SETLKW` | Bind fixed commands and the native `struct flock` operand on Darwin and glibc. The fixture checks that duplicated descriptors share a lock, separate opens contend, and releasing the lock makes the range available. [Native record construction #543](https://github.com/wove-lang/wove/issues/543) |
| `F_SETLKWTIMEOUT`, `F_OFD_SETLKWTIMEOUT`, `flocktimeout` | Darwin's two timed variants take a native `Lock` and the original `<time.h>` `Stamp` by value in `TimedLock`. Separate fixture runs verify contention returns `ETIMEDOUT` and the same command acquires the lock after release. [Nested native records #546](https://github.com/wove-lang/wove/issues/546) |
| Darwin open, path, allocation, and descriptor commands | The fixture checks 72 Darwin-specific constants and the `F_SETLEASE_ARG` encoder. The provider keeps the native unsigned type of `O_POPUP`. These spellings also appear in the earlier public XNU header. [XNU fcntl.h](https://github.com/apple-oss-distributions/xnu/blob/xnu-11215.1.10/bsd/sys/fcntl.h) |
| `AT_NODELETEBUSY`, `AT_RESOLVE_BENEATH`, `AT_UNIQUE`, `F_DUPFD_CLOFORK`, `F_RDADVISEV`, `F_RDADVISEV_NOAGE`, `O_RESOLVE_BENEATH`, `O_UNIQUE` | All eight constants are exposed as optional `i32` on Darwin. macOS SDK 27.2 supplies each in C11, C17, and C23 on both architectures. The fixture checks each native value and the import diagnostic on SDKs without the definition. [Compiler prerequisite #539](https://github.com/wove-lang/wove/issues/539) |
| glibc path, directory notification, allocation, seal, descriptor, and splice flags | The fixture checks 73 constants, including unsigned `DN_MULTISHOT` and the architecture-specific values of `O_DIRECT` and `O_TMPFILE`. The glibc re-exports `F_OK`, `R_OK`, `W_OK`, and `X_OK` are provided by `unistd.h.wove`. [glibc fcntl constants](https://github.com/bminor/glibc/blob/glibc-2.39/sysdeps/unix/sysv/linux/bits/fcntl-linux.h) · [Linux allocation flags](https://github.com/torvalds/linux/blob/v6.8/include/uapi/linux/falloc.h) |
| `F_CREATED_QUERY`, `F_DUPFD_QUERY` | Exposed as optional `i32` on Linux. Debian glibc 2.41 declares both query command macros in C11, C17, and C23 on both architectures. [Compiler prerequisite #539](https://github.com/wove-lang/wove/issues/539) |
| `FALLOC_FL_ALLOCATE_RANGE` | Exposed as optional `i32` on Linux. Debian glibc 2.41 includes Linux UAPI `<linux/falloc.h>` with GNU features. The audited UAPI 6.12.118 headers provide the zero-valued flag in all three C modes on both architectures. [Compiler prerequisite #539](https://github.com/wove-lang/wove/issues/539) |
| `fcntl_get_seals`, `fcntl_add_seals` | Linux fixed-command bindings preserve the native `int` mask, status and errno. The descriptor stays caller-owned and duplicate/read-only descriptors observe the same inode seals. The grouped private-memfd controls cover exact masks, rejected descriptors/masks, irreversible seal sets, growth/shrink/write enforcement, writable-mapping conflicts and exactly-once cleanup on normal and early returns. The calls use existing native command/tail contracts; GNU header visibility remains Clang's responsibility. [Linux seal operations](https://man7.org/linux/man-pages/man2/F_GET_SEALS.2const.html) · [#1473](https://github.com/wove-lang/wove/issues/1473) |
| `FALLOC_FL_NO_HIDE_STALE` | Linux reserves the codepoint. |
| `creat64`, `open64`, `openat64`, `fcntl64`, `lockf64`, `posix_fadvise64`, `posix_fallocate64`, `fallocate`, `fallocate64` | Use explicit `off64_t` offsets and the exact variadic prefix for file opens and the descriptor-flag query. The fixture verifies descriptor opens and large-file operations. |
| `readahead`, `sync_file_range`, `tee`, `splice` | Glibc provides exact byte counts and offsets. The signed byte-count result shares the public `ssize_t` from `<unistd.h>`. `splice` accepts mutable offset slots and null offset pointers. |
| `vmsplice` | Linux can retain source pages after the call-scoped `iovec` borrow ends. The binding needs a lifetime or transfer contract for those pages. [Page lifetime #563](https://github.com/wove-lang/wove/issues/563) |
| GNU `file_handle`, `name_to_handle_at`, `open_by_handle_at` | `FileHandle` owns aligned storage with separate allocated capacity and native-reported length. The encode binding fixes flags at zero for the native `int` mount ID. The decode binding borrows an initialized handle. Separate fixtures exercise the header-only probe and retry on supporting filesystems and the invalid-descriptor open. [Trailing native storage #551](https://github.com/wove-lang/wove/issues/551) |
| `filesec_t`, `filesec_init`, `filesec_dup`, `filesec_free`, `openx_np`, `flock` | Darwin exposes owned security property handles, both borrowed and fixed-null extended opens, and descriptor advisory locks. The fixture opens a file through both calls and verifies independent security handles, lock contention, and reacquisition after unlocking. |
| `F_GETNOSIGPIPE`, `F_SETNOSIGPIPE`, `F_NOCACHE`, `F_RDAHEAD` | Darwin uses a fixed query or an exact integer variadic operand. The fixture changes both file-cache controls and verifies SIGPIPE suppression through the setting and an `EPIPE` write. [XNU fcntl manual](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/man/man2/fcntl.2) |
| `filesec_property_t`, `filesec_query_property`, `filesec_unset_property` | Bind the native enum and every public selector, including the `FILESEC_GUID` alias. The fixture queries each selector on an empty descriptor and verifies that a populated mode changes the native presence mask from zero to nonzero and back to zero after unset. |
| `filesec_get_property`, `filesec_set_property` for owner, group, and mode | The six typed bindings fix the native `filesec_property_t` selector and lend exact `uid_t`, `gid_t`, and `mode_t` slots. Owner and group reuse the aliases from `<unistd.h>`. Each fixture verifies native status, `ENOENT` and untouched output on absence, copying on set, and a successful read before unset. [Typed scalar pointers #549](https://github.com/wove-lang/wove/issues/549) |
| `filesec_get_property`, `filesec_set_property` for UUID and group UUID | The four Darwin bindings fix the owner or group selector and borrow an exact 16-byte view. Independent fixtures check native status, all 16 bytes, setter copying, and unchanged output on an absent property. [Exact void pointer views #557](https://github.com/wove-lang/wove/issues/557) |
| `filesec_get_property`, `filesec_set_property` for ACL | The getter preserves status, owns an independent `acl_t` copy, and reports removal through a separate bool. The setter copies from the original live ACL slot. A distinct action marks removal and `filesec_unset_property` clears the property. The `<sys/acl.h>` provider retains the native `acl_free(void *)` destructor. `FILESEC_ACL_RAW` and `FILESEC_ACL_ALLOCSIZE` are implementation-private. [Apple libc filesec](https://github.com/apple-oss-distributions/Libc/blob/main/gen/filesec.c#L117-L252) |
| GNU `f_owner_ex`, `F_GETOWN_EX`, `F_SETOWN_EX`, `F_OWNER_TID`, `F_OWNER_PID`, `F_OWNER_PGRP`, `F_OWNER_GID` | Preserve the exact glibc enum and process ID, the mutable query, and the shared setter. The fixture exercises the thread, process, and process-group modes and checks the older group spelling. [Linux fcntl owner commands](https://man7.org/linux/man-pages/man2/F_SETOWN_EX.2const.html) |
| GNU `flock64`, `F_GETLK64`, `F_SETLK64`, `F_SETLKW64` | Model the native layout with explicit `off64_t` fields and bind the three fixed `fcntl64` command shapes. The fixture exercises a conflicting range above 4 GiB, the returned offsets and owner, and reacquisition after release. |
| Darwin `fstore_t`, `F_PREALLOCATE` | Preserve the four input fields and the native allocated-byte output. The fixture checks preallocation without changing logical file size and rejects a nonzero offset in physical EOF mode. [XNU fcntl manual](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/man/man2/fcntl.2) |
| Darwin `log2phys`, `F_LOG2PHYS`, `F_LOG2PHYS_EXT` | Both calls use the SDK's four-byte-packed structure. The legacy output uses the descriptor's current file position. The extended operation supplies its own file offset and byte count and reads back the device offset and contiguous length. [XNU header](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/sys/fcntl.h) |
| Darwin `radvisory`, `fpunchhole_t`, `ftrimactivefile_t`, `fspecread_t` | The four range commands borrow native input records. Fixtures verify successful read advice, hole contents and neighbors, and the native privilege denial for active-file trim. [XNU range commands](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_descrip.c#L3181-L3302) |
| Darwin `F_GETLKPID` | Reuse the native `flock` view. The child fixture checks the parent's conflicting lock with a matching PID and an unlocked result for a different PID. [XNU fcntl.h](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/sys/fcntl.h) |
| Darwin `fgetsigsinfo_t`, `fsupplement_t` | Bind the mutable signature-info query and the read-only supplemental-signature request. Fixtures check the platform flag on the running image when available, an unsigned file, and a missing original descriptor. [XNU signature commands](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_descrip.c#L3960-L4141) |
| Darwin `fattributiontag_t`, `F_ATTRIBUTION_TAG` | Bind the native flags, unsigned hash, and exact inline `char[255]` name. The query fixtures compare the native status, error, and all record fields for an invalid descriptor and a temporary file. A valid-file query returned `EPERM` under the audited account. [Native inline fields #564](https://github.com/wove-lang/wove/issues/564) · [XNU attribution command](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_descrip.c#L3303-L3329) |
| Darwin `fchecklv_t`, `F_CHECK_LV` | The default and extension SDK profiles expose the command and its 24-byte record. `fcntl_check_lv` stages a mutable diagnostic view in the native `void *` field and restores the original pointer and count after the call. The bundled fixture checks native status, the original count, and both buffer canaries. Strict POSIX and X/Open omit the command and record. Clang reports the missing declarations when compiling the generated C. [Call-scoped C record input](https://github.com/wove-lang/wove/pull/664) |
| Darwin `radvisoryv`, `F_RDADVISEV` | The SDK describes asynchronous I/O. Native probes confirmed that the kernel reads the `rav_count`-bounded array during the call. Its post-return retention remains unverified, so the wrapper remains disabled. [Range retention investigation](https://github.com/wove-lang/wove/issues/565) |
| Darwin `fsignatures_t` | Detached `F_ADDSIGS` and `F_ADDSIGS_MAIN_BINARY` need a byte pointer bounded by `fs_blob_size`. `F_ADDFILESIGS`, `F_ADDFILESIGS_FOR_DYLD_SIM`, `F_ADDFILESIGS_RETURN`, and `F_ADDFILESIGS_INFO` interpret that same pointer field as an image-relative integer offset. The three latter variants write back the signed extent end in `fs_file_start`. INFO additionally returns the inline `char[20]` hash and algorithm when the caller's structure size permits. [Native inline fields #564](https://github.com/wove-lang/wove/issues/564) · [Bounded native record pointers #565](https://github.com/wove-lang/wove/issues/565) · [XNU signature command variants](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_descrip.c#L3759-L3956) |
| Darwin `F_FINDSIGS`, `F_GETCODEDIR` | Both commands retain their public constants. XNU returns `ENOTSUP` for both. [XNU dispatch](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_descrip.c#L4062-L4066) |
| Darwin `F_READBOOTSTRAP`, `F_WRITEBOOTSTRAP`, `fbootstraptransfer_t` | The commands were retired. XNU leaves their former slots 46 and 47 unassigned, and the audited SDK lacks the record. [XNU header](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/sys/fcntl.h) |

## Bundled time coverage

`time.h.wove` supplies the existing monotonic-clock view to both compiler
paths. It exposes `clockid_t`, `time_t`, `long`, `struct timespec`, the
`CLOCK_MONOTONIC` constant as `i32`, and `clock_gettime`. Callers convert the
constant to `Clock` for the native `clockid_t` argument. The installed fixture
checks that the call replaces the sentinel fields with a valid native
timestamp. The Darwin timed fcntl functions use this same `Stamp` identity.

The [standard time batch #1620](https://github.com/wove-lang/wove/issues/1620)
adds `time`, `difftime`, `TIME_UTC`, `timespec_get`, and `timespec_getres`.
`time` returns canonical `Time` and exclusively lends an optional scalar output;
`difftime` keeps both canonical operands and the native C double result.
`timespec_get` requires a nonnull exclusive `Stamp`, whereas
`timespec_getres` also accepts explicit null as a support query. Both retain
the original integer base/status and the existing `Time`/`Long` field identities.
Authored declarations remain trusted when the native C23 name is absent;
Clang diagnoses actual native calls in those contexts.

The grouped fixture compares deterministic differences and same-call
return/output identities with independent native controls. UTC readings are
allowed to advance or change between calls; no sleeps, timing thresholds,
wall-clock monotonicity or equality of separate readings is assumed.
Resolution and unsupported-base outcomes compare native statuses and initialized
field effects. Private oracle owners cover normal, partial and early cleanup.

The standard `<time.h>` provider owns canonical `ClockTicks` (`clock_t`)
and exposes `clock` and `CLOCKS_PER_SEC` through that identity. POSIX
`<sys/times.h>` privately imports the same type for `ProcessTimes` and
`times`; it does not re-export the imported spelling. Consumers select
`ClockTicks` directly from `<time.h>`. `Clock` remains the distinct
`clockid_t` identity. Each API retains its native units: the `clock` scale
must not be applied to POSIX `times` counts.

Both fixture origins compare typed results, the native unavailable sentinel
and the declared tick scale with native calls. Immediate native brackets
allow counter wrap and unavailable samples without signed differences,
positive-duration requirements, sleeps or timing thresholds. No native width,
signedness, layout or function prototype is hardcoded in these controls.

## Bundled floating-point environment coverage

Both drivers bundle `fenv.h.wove`. Clang exposed the shared C environment
functions and constants on macOS SDK 27.2 and Debian glibc 2.41 on arm64 and
x86-64. The audited C11, C17, and C23 profiles use native snapshots for
`fenv_t` and `fexcept_t` so their sizes, alignment, and original pointer types
follow the selected header. [LLVM libc fenv checklist](https://libc.llvm.org/headers/fenv.html)

Set Wove's `--cflag=-frounding-math` to make Clang honor the runtime rounding
mode. For full environment access, including exception-sensitive arithmetic,
use `--cflag=-ffp-model=strict`. The rounding fixture uses
`--cflag=-fno-builtin` to keep `nearbyint` as a native library call. Surrounding
arithmetic needs its own floating-point environment settings.
[Clang floating-point behavior](https://clang.llvm.org/docs/UsersManual.html#controlling-floating-point-behavior)

| Members | Coverage or outstanding contract |
| --- | --- |
| `FE_ALL_EXCEPT`, `FE_DIVBYZERO`, `FE_DOWNWARD`, `FE_INEXACT`, `FE_INVALID`, `FE_OVERFLOW`, `FE_TONEAREST`, `FE_TOWARDZERO`, `FE_UNDERFLOW`, `FE_UPWARD` | The fixture compares every constant to C. It uses all four rounding modes for positive and negative halfway values and exercises each exception mask separately. |
| `feclearexcept`, `fegetexceptflag`, `feraiseexcept`, `fesetexceptflag`, `fetestexcept` | Clear, raise, save, test, and restore flags through the native object. Restoring a selected flag subset preserves an unselected flag. |
| `fegetround`, `fesetround`, `fegetenv`, `feholdexcept`, `fesetenv`, `feupdateenv` | Check the actual rounding effect through `nearbyint`. The fixture also saves, holds, and restores environments, tests flag propagation through `feupdateenv`, and restores its incoming environment. Linux links these calls through the driver's existing `-lm` input. |
| `FE_DFL_ENV` | The fixed-operand setters use the exact `const fenv_t *` from the header. The fixture verifies clearing flags through `fesetenv` and propagating flags through `feupdateenv`. |
| Darwin `FE_FLUSHTOZERO` and `FE_DFL_DISABLE_DENORMS_ENV` | The arm64 group exposes the native flag and fixed setters for the Darwin flush-to-zero environment. The fixture verifies the preset changes the result of subnormal arithmetic and distinguishes installing the preset from raising the previous flags again. |
| Darwin `FE_DENORMALOPERAND` and `FE_DFL_DISABLE_SSE_DENORMS_ENV` | The x86-64 group exposes the native flag and the fixed setters for the SSE preset. The SDK limits the preset to SSE arithmetic. The Darwin alternate presets and the common default use the public macros for their header-owned backing objects. |
| glibc `fesetexcept`, `fetestexceptflag`, `femode_t`, `fegetmode`, `fesetmode`, and `FE_DFL_MODE` | The GNU feature profile exposes these through the Linux group in all three audited C modes. The fixture checks a saved flag independently of current flags and restores control modes while retaining active flags. The opaque `femode_t` preserves its native record or scalar storage as selected by the header. |
| glibc `feenableexcept`, `fedisableexcept`, `fegetexcept`, `FE_NOMASK_ENV`, and `FE_EXCEPT_SHIFT` | The test exercises the enabled mask and calls the two no-mask preset forms with clear flags. Updating to an unmasked environment can trap when a flag was already active. Trap enable support can vary on arm64, where the group also exposes `FE_EXCEPT_SHIFT`. [GNU floating-point control functions](https://www.gnu.org/software/libc/manual/html_node/Control-Functions.html) |
| Decimal round control, `FE_TONEARESTFROMZERO`, `__STDC_VERSION_FENV_H__`, `FE_SNANS_ALWAYS_SIGNAL` | Absent in the tested headers and Clang feature profiles. |

In C11, C17, and C23, the shared and Darwin fixtures ran under ASan and UBSan
on Darwin arm64 and linked on Darwin x86-64. The shared and GNU fixtures
linked against Debian glibc 2.41 on arm64 and x86-64 with a `libm.so.6`
dependency. The Linux checks stop at link validation. [Debian glibc packages](https://deb.debian.org/debian/pool/main/g/glibc/)

## Bundled floating-point limits

Both drivers bundle `float.h.wove`. Apple Clang 21.0.0
(`clang-2100.4.1.1`) and Homebrew Clang 22.1.8 used their own resource
`float.h` for the macOS SDK 27.2 and Debian glibc 2.41 profiles on arm64 and
x86-64. Both expose 40 macros in C11 and C17. In C23, the Clang 21 resource
header exposes 45 and the Clang 22 resource header exposes 48. The default
features and the Wove driver's feature defines exposed the same members in
each profile. [LLVM libc float.h checklist](https://libc.llvm.org/headers/float.html)

The integer fixture builds with `--cflag=-ffp-model=strict` for its runtime
rounding checks. `FLT_EVAL_METHOD` follows Clang's evaluation method, which
can be selected with `-ffp-eval-method`. Both fixtures ran under ASan and UBSan
on Darwin arm64 and linked on Darwin x86-64 in all three C modes. Both glibc
targets cross-linked in those modes. The cross-link from macOS supplies
`-lm` for the integer fixture's floating-point environment calls.

The private `LongDouble` selection shares the native type with `<math.h>`
without adding that header to float-only builds. Optional macro probes
use the selected header and its declared prerequisites. Fixtures select
`<math.h>` and `<float.h>` in both orders. The audited C11 and C17 profiles
report unavailable float imports at `INFINITY` and `NAN`. The C23 fixtures
verify both values and preserve the emitted include order. [Private intrinsic types #576](https://github.com/wove-lang/wove/issues/576) · [Optional macro scope #577](https://github.com/wove-lang/wove/issues/577)

| Members | Coverage or outstanding contract |
| --- | --- |
| `DECIMAL_DIG`, `FLT_EVAL_METHOD`, `FLT_RADIX`, and `FLT_*`, `DBL_*`, `LDBL_*` precision, decimal digits, exponent limits, and subnormal indicators | The installed fixture compares all 27 integer constant expressions to their native values. This includes the signed minimum exponents. |
| `FLT_ROUNDS` | The header expands it to `__builtin_flt_rounds()`. The read-only expression retains type `int` and is evaluated on each read. The fixture compares it to a direct C read under each of the four rounding modes, then restores the original environment. |
| `FLT_EPSILON`, `FLT_MAX`, `FLT_MIN`, `FLT_TRUE_MIN`, `DBL_EPSILON`, `DBL_MAX`, `DBL_MIN`, `DBL_TRUE_MIN` | The expression checks enforce exact C `float` or `double` types. The fixture compares all eight values against the header, including the smallest positive subnormals. |
| `LDBL_EPSILON`, `LDBL_MAX`, `LDBL_MIN`, `LDBL_TRUE_MIN` | The installed fixture passes all four exact values through `fabsl` and compares the results with the native header. The audited type has 53 significand bits and occupies 8 bytes on Darwin arm64, 64 bits and 16 bytes on both x86-64 targets, and 113 bits and 16 bytes on glibc arm64. [Native long double #571](https://github.com/wove-lang/wove/issues/571) |
| `FLT_NORM_MAX`, `DBL_NORM_MAX`, `LDBL_NORM_MAX`, `INFINITY`, and `NAN` | The audited Clang 21 profiles expose all five read-only bindings in C23. Float-only imports in C11 and C17 report unavailable macros at the original names. The fixtures verify all three normalized maxima, positive infinity, and a quiet NaN. [Optional expressions #572](https://github.com/wove-lang/wove/issues/572) |
| `FLT_SNAN`, `DBL_SNAN`, `LDBL_SNAN` | The Clang 22 resource header exposes the three exact signaling NaN expressions in C23. The fixtures compare their representations with the native macros and exclude the six x86-64 extended-format padding bytes. The Clang 21 profiles and Clang 22 C11/C17 profiles report unavailable imports at their original names. |
| `FLT_IS_IEC_60559`, `DBL_IS_IEC_60559`, `LDBL_IS_IEC_60559`, `__STDC_VERSION_FLOAT_H__`, and decimal floating-point limit macros | Unavailable in the audited headers and feature profiles. |

## Bundled integer limits

The bundled `limits.h.wove` binds 146 native integer names, including 48
of the 54 on the LLVM checklist. The audit used Apple Clang 21, Clang 22,
macOS SDK 27.2, and Debian glibc 2.41 for arm64 and x86-64. It covered C11,
C17, and C23 with ten ISO, POSIX, X/Open, and extension feature profiles
per frontend and target. The headers supply the values. The Wove
declarations retain signed minima and the full unsigned range of the
native values. [LLVM libc limits.h checklist](https://libc.llvm.org/headers/limits.html)

The relocated compiler emitted typed comparisons against direct C macro
reads. Clang folded all 24,792 comparisons across the 240 configurations
to equality. The host fixture also links under C11, C17, and C23 with
standard, POSIX, and extension modes, including unsigned plain `char`.
The glibc X/Open cases with an invalid expansion verify Clang's diagnostic
through `wovec build`.

| Members | Coverage or outstanding contract |
| --- | --- |
| `CHAR_BIT`, `CHAR_MIN`, `CHAR_MAX`, `MB_LEN_MAX`, and signed and unsigned integer bounds | Nineteen standard limits are available in every tested profile. `CHAR_MIN` and `CHAR_MAX` follow the frontend's plain-char mode. `UINT_MAX` is `u32`, `LONG_MIN` and `LLONG_MIN` are `i64`, and `ULONG_MAX` and `ULLONG_MAX` are `u64`. |
| C23 widths, POSIX and X/Open limits, and SDK extensions | Explicit optional declarations follow the preprocessed header in the effective C mode. The manifest records the native name and Wove integer type of each binding. |
| `PTHREAD_STACK_MIN` | Darwin declares an `i32` constant. On glibc, it is a C `int` constant in strict POSIX and a C `long` runtime expression with dynamic stack sizes. The Linux binding uses `c-ext-macro-lossless` to read both expansions as `i64`. The native fixture compares the live value with C and checks the expansion type under both profiles. [Generic integer expression contract #677](https://github.com/wove-lang/wove/issues/677) |
| `_XOPEN_IOV_MAX` | In audited glibc X/Open profiles the header can publish the macro while leaving `_POSIX_UIO_MAXIOV` undefined. The ordinary Clang error from that expansion reaches users. The same binding works where the native expansion is usable. |
| `UCHAR_MIN`, `UINT_MIN`, `ULLONG_MIN`, `ULONG_MIN`, `USHRT_MIN`, and `__STDC_VERSION_LIMITS_H__` | Absent from the audited headers. |
| `_POSIX_C_SOURCE`, `_POSIX_SOURCE`, `_XOPEN_SOURCE`, `_XOPEN_SOURCE_EXTENDED`, and `_XOPEN_LIM_H` | Feature selectors and an include guard observed during preprocessing. |

## Bundled `<cpio.h>` archive constants

The provider covers all 21 public names listed by LLVM libc. Apple Clang 21
and LLVM Clang 22 exposed the same 20 C `int` constants and one narrow string
macro on macOS SDK 27.2 and Debian glibc 2.41, on arm64 and x86-64. All
21 were visible in C11, C17, and C23 across the ten audited feature
profiles. The distinct SDK include guards are preprocessing internals.
[LLVM libc cpio.h checklist](https://libc.llvm.org/headers/cpio.html)

The 20 archive mode constants use `i32`, including the reserved `C_ISCTG`
value. `MAGIC` is an immutable shared byte view of the header's six bytes,
with the C terminator excluded. The fixtures compare each integer against
the selected C header and compare the string's length and all bytes. They
exercise both the installed provider and an equivalent project bridge
using the same native header.

The relocated compiler and Clang verified all 21 values for both bridge
origins across the 240 configurations. Both fixtures also link under 12
host C mode and feature profile combinations.

## Bundled `<tar.h>` archive constants

Apple Clang 21 and LLVM Clang 22 exposed 25 public macros across the
macOS SDK 27.2 and Debian glibc 2.41 configurations on arm64 and x86-64.
The 24 common names were present in C11, C17, and C23 in all ten audited
feature profiles. Darwin also exposes `TSVTX` in every profile. Glibc hides
it in the audited POSIX.1-2001, POSIX.1-2008, and default-source profiles.
The binding uses `c-ext-optional` to follow the selected header. The installed
and project bridge fixtures check the native value when present and the
original selector span when hidden. [LLVM libc header index](https://libc.llvm.org/headers/index.html)

The file type codes and mode bits are C `int` values, including the NUL
character code `AREGTYPE`. Darwin's header marks `SYMTYPE` and `CONTTYPE`
reserved. Glibc describes a symbolic link and a contiguous file. The
numeric codes agree across the SDKs. `TMAGIC` and `TVERSION` are immutable
shared views. The magic view contains five bytes, with the terminator
counted by `TMAGLEN` outside the view. The version view contains exactly
the two bytes counted by `TVERSLEN`. The fixtures compare both lengths and
each byte to the native header.

Across the 240 SDK configurations, both bridge origins passed 11,928
value comparisons and 72 unavailable-selector diagnostics. The fixtures
also link under the host C mode and feature profile matrix.

## Bundled `<sys/utsname.h>` identification

Apple Clang 21 and LLVM Clang 22 verified the `int uname(struct utsname *)`
prototype and native layout on macOS SDK 27.2 and Debian glibc 2.41, on arm64
and x86-64. The audit covered C11, C17, and C23 across ten feature profiles
per frontend and target. [LLVM libc uname checklist](https://libc.llvm.org/headers/sys/utsname.html)

The bridge writes into a caller-owned `UtsName` through a mutable reference
and returns the native status. The five exposed fields are `sysname`,
`nodename`, `release`, `version`, and `machine`. Darwin uses 256-byte
character arrays and a 1280-byte record. Glibc uses 65-byte character
arrays and a 390-byte record. Both allocate the complete native C type.
The bundled and project fixtures compare the raw status, each field's
extent, and the bytes through its terminator to a direct C call.

Both origins ran those comparisons in 12 host profiles. The relocated
compiler checked their native layouts across the 240 SDK configurations.
The optional constant had 96 value checks and 384 unavailable-selector
checks across both origins.

| Native member | Coverage or outstanding contract |
| --- | --- |
| `SYS_NMLN` | Glibc exposes the `i32` width constant (65) in the tested default-source and GNU profiles. A public optional declaration follows native availability, including the original selector diagnostic on Darwin and in strict glibc profiles. |
| `domainname` | The public 65-byte glibc field uses `c-ext-optional`. GNU builds can read the full field. When a strict build selects it, Clang diagnoses the hidden name. The common fields continue to use the complete native object, which includes that slot under the internal name `__domainname`. [Field contract #691](https://github.com/wove-lang/wove/issues/691) |
| `_SYS_NAMELEN` and glibc `_UTSNAME_*` | SDK layout macros used to declare the native extents. The bridge exposes the checked field widths directly. |

## Bundled `<poll.h>` readiness

Apple Clang 21 and LLVM Clang 22 checked the native record and declarations
on macOS SDK 27.2 and Debian glibc 2.41, on arm64 and x86-64. Across the 240
C11, C17, and C23 configurations, `struct pollfd` is eight bytes with
`int fd` at offset 0 and `short events` and `short revents` at offsets 4
and 6. `nfds_t` is `unsigned int` on Darwin and `unsigned long` on glibc.
[LLVM libc poll.h checklist](https://libc.llvm.org/headers/poll.html)

The declared `poll` takes a mutable native record slice, its native count,
and a timeout in milliseconds. The `c-ext-array` contract checks the requested
prefix before calling C and preserves the count's original width. The
host fixture exercises a pipe timeout, readiness, and native updates to
both result fields. It checks a shorter prefix and an empty view. The
out-of-bounds count fixture lends two elements from a three-element
allocation and diagnoses the original operand before calling C.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `POLLERR`, `POLLHUP`, `POLLIN`, `POLLNVAL`, `POLLOUT`, and `POLLPRI` | All audited profiles expose these C `int` macro values. The fixtures compare them to the selected C header. |
| `POLLRDNORM`, `POLLRDBAND`, `POLLWRNORM`, and `POLLWRBAND` | Darwin publishes these in every tested mode. Glibc gates them on X/Open or POSIX.1-2008 feature selection. `POLLWRNORM` is 4 on Darwin and 256 on glibc. `POLLWRBAND` is 256 on Darwin and 512 on glibc. |
| `POLLEXTEND`, `POLLATTRIB`, `POLLNLINK`, `POLLWRITE`, and `POLLSTANDARD` | Darwin extensions exposed through ordinary optional integer declarations. |
| `POLLMSG`, `POLLREMOVE`, and `POLLRDHUP` | GNU glibc extensions. Optional selection follows the actual feature flags. |
| `ppoll` | Active where Clang finds the declaration in the selected Linux headers. GNU glibc uses the checked `pollfd` prefix, `const struct timespec *` and `const sigset_t *`. Each pointer is independently nullable. The shared Linux signal-set provider exposes `sigemptyset` for initialization. |

The bundled `signal.h` provider supplies the same Linux `SignalSet` to
`sigemptyset` and `ppoll`. Mask and signal-set operations outside that shared
dependency are covered in the [signal inventory](#bundled-signalh-scalar-signals).

## Bundled `<signal.h>` scalar signals

The first installed slice covers the 39 scalar constants already in the
corpus, `sig_atomic_t`, and `raise`, `kill`, and `killpg`. The Darwin and glibc
SDK profiles use `int` for `sig_atomic_t`. The installed fixtures compare each
constant with the selected header, catch a signal from `raise` in the fixture
process, and exercise `kill` and `killpg` after checking the fixture owns its
process group. The [LLVM libc signal index](https://libc.llvm.org/headers/signal.html)
tracks the wider header surface.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `SIGABRT`, `SIGFPE`, `SIGILL`, `SIGINT`, `SIGSEGV`, `SIGTERM`, and the other 20 constants common to the audited profiles | Required integer constants. The fixtures compare each value against native C under the same C mode and flags. |
| `SIGPOLL`, `SIGEMT`, `SIGINFO`, `SIGWINCH`, `SIG_BLOCK`, `SIG_UNBLOCK`, `SIG_SETMASK`, and the six `CLD_*` names | Optional integer declarations follow the selected header. Darwin exposes `SIGPOLL` in the audited POSIX/X/Open profiles and `SIGEMT`, `SIGINFO`, and `SIGWINCH` in its audited extension and default ISO profiles. Glibc gates the mask selectors and child codes on different POSIX feature levels. |
| `raise`, `kill`, `killpg`, and the PID type | `raise` is available in all audited profiles. `kill` and `killpg` follow Clang's function availability. Darwin uses `pid_t`. Glibc uses the header's `__pid_t`, including early POSIX profiles that declare `kill` without publishing `pid_t`. |
| `sigset_t` and the basic set operations | `SignalSet` is a native scalar alias on Darwin and the same complete opaque Linux record used by `ppoll`. `sigemptyset`, `sigfillset`, `sigaddset`, and `sigdelset` use writable loans. `sigismember` borrows a const pointer. |
| `sigpending`, `sigprocmask`, and `pthread_sigmask` | Caller-owned `SignalSet` results and independently nullable shared input/mutable previous-mask loans use the existing [#686](https://github.com/wove-lang/wove/issues/686) contract. Ordinary native-value helper loans are supported by landed [#2079](https://github.com/wove-lang/wove/pull/2079). Native controls compare status/errno, complete logical pending/previous/current sets, independent null shapes and thread isolation. The fixture restores original masks/actions and joins its worker on normal and early exits. Native status, errno, ignored `how` for a null input, and calling-thread mask semantics are preserved. `sigprocmask` is for single-threaded processes; `pthread_sigmask` returns a native error number. |
| `sigwait` and `sigsuspend` | Shared canonical `SignalSet` inputs and required exclusive integer wait output retain raw native results. Controlled pending SIGUSR1/SIGUSR2 fixtures compare direct C acceptance, handler delivery, errno, unchanged input and mask restoration. Normal, partial-install and pending early exits restore owned state; no Wove callback surface is added. |
| `SIG_DFL`, `SIG_IGN`, `SIG_ERR`, `SIG_HOLD`, `signal` and callback-bearing `sigaction` members | Follow-up for native disposition sentinels and callback lifetime at signal delivery. |
| `sigaltstack`, `stack_t`, `SS_*`, `SIGSTKSZ`, and `MINSIGSTKSZ` | The stack address may remain live until disabled or thread exit. Some native stack-size expressions depend on the selected libc configuration. |
| `sigqueue`, `sigwaitinfo`, `sigtimedwait`, `sigevent`, `sigval`, `SIGEV_*`, `SIGRTMIN`, and `SIGRTMAX` | Retain the union, runtime-valued macro and notification requirements recorded in the provider. |
| `pthread_kill` | Accept the canonical live `pthread.Thread` and preserve the native integer error-number result. Signal zero sends no signal; the fixture compares it with a native current-thread call. No thread lifetime or callback ownership is acquired. |
| `SIGIO`, `SIGIOT`, `SIGSYS`, and Darwin `CLD_NOOP` | Optional scalar declarations added by [#1239](https://github.com/wove-lang/wove/issues/1239), with per-member bundled/project native-value and hidden-profile fixtures. Glibc supplies the three `SIG*` aliases, while Darwin gates `SIGIO`, `SIGIOT`, and `CLD_NOOP` by feature profile. No callback or retained-storage feature is involved. |

Clang verifies the five set prototypes in C11, C17, and C23. The audited
macOS 27.2 SDK exposes them in the default, POSIX, X/Open, and Darwin
extension profiles and hides them under `_ANSI_SOURCE`. Glibc exposes them
in the POSIX, X/Open, and GNU extension profiles and hides them in the ISO
profile. The installed compiler checks both bundled and project bridges
with these flags and exercises initialization, membership, filling, and
deletion against the real set.


The signal-mask group retains ordinary Wove helper boundaries and both bridge
origins. POSIX/X/Open/extension profiles cover native calls in C11/C17/C23;
Darwin also admits its default ISO context. Strict glibc ISO leaves the POSIX
set type hidden, so the corresponding actual native build must retain Clang's
original diagnostic and publish no executable. Independent null slots do not
relax loan exclusivity or the required `sigpending` output. Native callbacks,
retained signal-stack storage and thread-handle ownership remain separate.
[Pending sets](https://man7.org/linux/man-pages/man2/sigpending.2.html) ·
[Process mask rules](https://man7.org/linux/man-pages/man2/sigprocmask.2.html) ·
[Calling-thread masks](https://man7.org/linux/man-pages/man3/pthread_sigmask.3.html)

## Bundled `<sys/times.h>` CPU accounting

The macOS 27.2 SDK and Debian glibc 2.41 declare `times` as
`clock_t times(struct tms *)`. On the audited arm64 and x86-64 targets,
`clock_t` is an eight-byte unsigned long on Darwin and a signed long
on glibc. The native record is 32 bytes with the four `clock_t` fields
at offsets 0, 8, 16, and 24. All declarations are visible in the tested
C11, C17, and C23 profiles with Apple Clang 21 and LLVM Clang 22.
[LLVM libc header checklist](https://libc.llvm.org/headers/index.html#all-headers)

| Native members | Bridge contract |
| --- | --- |
| `clock_t` | Canonical `time.ClockTicks` is imported privately by sys/times and keeps the native typedef, including its signedness. The error sentinel has the native value of `(clock_t)-1`. |
| `struct tms`, `tms_utime`, `tms_stime`, `tms_cutime`, and `tms_cstime` | The caller owns the complete native record. Each field uses the same native tick type. The fixture seeds four distinct values above 32 bits in C and verifies each Wove projection separately. |
| `times` | C fills the four CPU time fields through a mutable loan and returns the raw native value. The bundled and project fixtures compare the result with direct C calls, confirm that C overwrote the seeded sentinel in all four fields, and pass the native error sentinel through the same scalar ABI. |

## Bundled `<sys/resource.h>` usage accounting

The macOS 27.2 SDK and Debian glibc 2.41 supply a complete 144-byte,
eight-byte-aligned `struct rusage` on the audited arm64 and x86-64 targets.
The two `struct timeval` members are at offsets 0 and 16. In each, seconds
are signed `long` at offset 0. Microseconds are signed `int` on Darwin
and signed `long` on glibc, both at offset 8. The Wove view keeps the
entire C allocation so a later wait bridge can lend the same record.
[LLVM libc header checklist](https://libc.llvm.org/headers/index.html#all-headers)

| Native members | Coverage or outstanding contract |
| --- | --- |
| `getrusage`, `struct rusage`, `struct timeval`, `ru_utime`, `ru_stime`, `tv_sec`, `tv_usec` | The caller lends the entire native record for one call and receives C's original status. The fixture compares valid and invalid statuses against direct C calls, checks each time projection with distinct seeded values, and compares the live values with direct C field reads. The glibc binding uses the header's `__rusage_who_t` to match its GNU enum and standard-profile `int` prototypes. Darwin uses `int`. |
| Darwin `RUSAGE_INFO_V0` through `RUSAGE_INFO_V6`, `RUSAGE_INFO_CURRENT`, `RU_PROC_RUNS_RESLIDE`, and the native versioned records | The matching `proc_pid_rusage_v0` through `proc_pid_rusage_v6` bridges in `<libproc.h>` pass the fixed native flavor with an exclusive loan of its complete record. `proc_pid_rusage_current` follows the SDK’s `rusage_info_current` typedef and flavor macro. The native header controls availability. Every version exposes `ri_uuid` as an exact `uint8_t[16]` field. V6 fields that appeared in later SDKs are checked when used. Each call preserves the original status and `errno`. |
| `RUSAGE_SELF`, `RUSAGE_CHILDREN`, `RUSAGE_THREAD`, and `RUSAGE_LWP` | The first two are available everywhere in the audited matrix. The thread selector and its alias are available with GNU glibc features, and both use ordinary optional constants. |
| `ru_maxrss`, `ru_ixrss`, `ru_idrss`, `ru_isrss`, `ru_minflt`, `ru_majflt`, `ru_nswap`, `ru_inblock`, `ru_oublock`, `ru_msgsnd`, `ru_msgrcv`, `ru_nsignals`, `ru_nvcsw`, `ru_nivcsw` | All fourteen fields use the signed C `long` type through `ResourceCount` and the shared `c-ext-optional` field contract. Glibc exposes them across the audited profiles. Darwin exposes them in its full feature profile and Clang diagnoses selection in restricted profiles. [Field contract #691](https://github.com/wove-lang/wove/issues/691) |
| Darwin `ru_opaque`, `ru_first`, and `ru_last` | The restricted record's implementation-defined `ru_opaque[14]` storage remains part of the complete allocation. The SDK uses `ru_first` and `ru_last` as internal range markers. |
| `getpriority`, `setpriority`, `id_t`, `PRIO_PROCESS`, `PRIO_PGRP`, and `PRIO_USER` | Both calls use native unsigned 32-bit `id_t`. Darwin takes an `int` selector. glibc's `__priority_which_t` selects its GNU enum or standard-profile `int`. The bridge preserves the native result and `errno`. Clear `errno` before reading priority to distinguish a valid `-1` from failure. [Darwin priority reference](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/setpriority.2.html) · [glibc declarations](https://codebrowser.dev/glibc/glibc/resource/sys/resource.h.html) |
| `PRIO_MIN`, `PRIO_MAX`, `PRIO_DARWIN_THREAD`, `PRIO_DARWIN_PROCESS`, `PRIO_DARWIN_BG`, and `PRIO_DARWIN_NONUI` | glibc exposes the two bounds in all audited profiles. Darwin's full profile exposes both bounds and the four Darwin values, including the deprecated `PRIO_DARWIN_NONUI` constant. The shared optional constant contract checks the effective header. |
| `getrlimit`, `setrlimit`, `rlim_t`, and `struct rlimit` | The caller lends the complete native record mutably for a read or immutably for a write. Both calls preserve native status and `errno`. Darwin takes `int`, and glibc uses `__rlimit_resource_t` for its GNU enum and standard-profile `int`. The ordinary glibc calls retain the header's large-file redirection. [Darwin limit reference](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/getrlimit.2.html) · [glibc declarations](https://codebrowser.dev/glibc/glibc/resource/sys/resource.h.html) |
| `RLIMIT_AS`, `RLIMIT_CORE`, `RLIMIT_CPU`, `RLIMIT_DATA`, `RLIMIT_FSIZE`, `RLIMIT_NOFILE`, and `RLIMIT_STACK` | Each uses the native resource selector and the value from the active header. `RLIMIT_AS` and `RLIMIT_NOFILE` have different values on Darwin and glibc. |
| `RLIM_INFINITY`, `RLIM_SAVED_CUR`, and `RLIM_SAVED_MAX` | All are available in the audited profiles. The saved values alias the native infinity sentinel, `2^63-1` on Darwin and `2^64-1` on glibc. Wove keeps them in the native unsigned `rlim_t` type. |
| `RLIMIT_RSS`, `RLIMIT_MEMLOCK`, and `RLIMIT_NPROC` | All use the exact `LimitKind` selector and the shared availability check. Darwin's full profile exposes the names and aliases `RLIMIT_RSS` to `RLIMIT_AS`. glibc exposes all three across the audited profiles and gives `RLIMIT_RSS` its own value. |
| `RLIMIT_OFILE`, `RLIMIT_LOCKS`, `RLIMIT_SIGPENDING`, `RLIMIT_MSGQUEUE`, `RLIMIT_NICE`, `RLIMIT_RTPRIO`, and `RLIMIT_RTTIME` | glibc exposes these additional selectors in all audited profiles. `RLIMIT_OFILE` aliases `RLIMIT_NOFILE`. The SDK supplies each value. [glibc resource definitions](https://codebrowser.dev/glibc/glibc/sysdeps/unix/sysv/linux/bits/resource.h.html) |
| `RLIM_NLIMITS` and `RLIMIT_NLIMITS` | Darwin's full profile exposes `RLIM_NLIMITS` as an `int` count of 9. Both glibc names are `int` counts of 16 across the audited profiles. Wove exposes the counts as `i32`. |
| Native implementation spellings | Darwin's `_RLIMIT_POSIX_FLAG` is a libc implementation flag. glibc's `__RLIMIT_*` and `__RLIM_NLIMITS` back the public macros. |
| `prlimit` | GNU glibc supplies the exact resource selector and independently nullable shared input and mutable output records. |
| `rlim64_t`, `struct rlimit64`, `RLIM64_INFINITY`, `getrlimit64`, and `setrlimit64` | The explicit identities appear in glibc with `_LARGEFILE64_SOURCE` or `_GNU_SOURCE`. `_FILE_OFFSET_BITS=64` alone redirects ordinary names and leaves the explicit names hidden. The complete record uses native `rlim64_t` for both fields, and the explicit infinity sentinel is `2^64-1`. The audited headers define no other `RLIM64_*` sentinels. [glibc resource definitions](https://codebrowser.dev/glibc/glibc/sysdeps/unix/sysv/linux/bits/resource.h.html) |
| `prlimit64` | The GNU profile exposes the explicit process call. Wove binds each nullable record independently through the same shared and mutable reference contracts as ordinary `prlimit`. [glibc resource definitions](https://codebrowser.dev/glibc/glibc/sysdeps/unix/sysv/linux/bits/resource.h.html#217) |
| Darwin `rusage_info_v6.ri_reserved` and the underlying `rusage_info_t` carrier | Complete native records retain the SDK-defined reserved array, whose length varies between SDKs. `rusage_info_t *` is the exact ABI storage pointer for the call-scoped record loan. |
| Darwin `getiopolicy_np`, `setiopolicy_np`, and public `IOPOL_*` | The full macOS 27.2 SDK profile exposes both calls and all 50 public integer type, scope, and policy constants. The bindings use exact C `int` operands and preserve status and `errno`. The live SDK retains the normal/important, application/standard, and content-protection type aliases. The live fixture changes only its own process's disk policy and runs with earlier SDKs that expose the disk calls. The separate exhaustive fixture selects the current inventory when the header exposes it. The private names belong to `resource_private.h`. [Darwin resource declarations](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/sys/resource.h) · [Darwin I/O policy reference](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/setiopolicy_np.3.html) |
| Darwin `RLIMIT_*_MONITOR`, `RLIMIT_THREAD_CPULIMITS`, `RLIMIT_FOOTPRINT_INTERVAL`, `WAKEMON_*`, `CPUMON_MAKE_FATAL`, `FOOTPRINT_INTERVAL_RESET`, and `struct proc_rlimit_control_wakeupmon` | Full-profile resource monitor extensions. The audited SDK publishes the monitor data and the `proc_rlimit_control` syscall number. |

## Bundled `<sys/time.h>` wall time and interval timers

The macOS 27.2 SDK and Debian glibc 2.41 expose `gettimeofday`,
`getitimer`, `setitimer`, and all three `ITIMER_*` values in every
audited C11, C17, and C23 profile on arm64 and x86-64. The native
`Timeval` uses `time_t` and `suseconds_t`. The latter resolves to
signed `int` on Darwin and signed `long` on glibc. The `timeval`
record is 16 bytes and `itimerval` is 32 bytes, both aligned to eight
bytes. Resource accounting and wait usage consume the same `Timeval`
declaration through ordinary bridge imports.
[LLVM libc time checklist](https://libc.llvm.org/headers/sys/time.html)

| Native members | Coverage or outstanding contract |
| --- | --- |
| `gettimeofday`, `struct timeval`, `time_t`, and `suseconds_t` | The caller supplies a mutable `Timeval` loan. The binding supplies a fixed typed `void *` null and preserves the C status. The project and bundled fixtures check a seeded full-width value, live field writes, and the raw status against C. |
| `struct timezone` and the nonnull timezone operand | Darwin extension and glibc miscellaneous profiles expose the legacy record. The native formal remains `void *` in every tested profile. The bundled `gettimeofday_timezone` binding lends a complete mutable `Timezone` in place through `c-ext-void-ptr`. A native oracle checks the C prototype, status, and both output records on Darwin and glibc. [Compiler support #694](https://github.com/wove-lang/wove/issues/694) |
| `struct itimerval`, `ITIMER_REAL`, `ITIMER_VIRTUAL`, `ITIMER_PROF`, `getitimer`, and `setitimer` | The selector uses the native `int` on Darwin and glibc's `__itimer_which_t` across GNU and standard profiles. Both records contain canonical `Timeval` members. The fixture reads all three timers and verifies a process-local update, the saved previous setting, and restoration before expiration. The nullable previous-setting operand discards that output. A separate fixture disarms and restores its process timer through explicit null and compares an invalid-selector status/errno against C. [Nullable record contract #686](https://github.com/wove-lang/wove/issues/686) |
| `select`, `pselect`, `fd_set`, and `FD_*` | Bundled through the separate `<sys/select.h>` provider. Opaque caller-owned sets use native `FD_ZERO`, `FD_SET`, `FD_CLR`, and shared `FD_ISSET`; valid indexes must be nonnegative and below `FD_SETSIZE`, and the descriptor bound must not exceed that storage capacity when any set pointer is nonnull. All four `select` pointers and five `pselect` pointers use existing nullable loans; time and signal records keep their canonical providers. Native ready-set/timeout mutation, status/errno and temporary calling-thread mask restoration are preserved. Darwin `FD_COPY` uses a shared source and disjoint mutable target plus native-only public `<strings.h>` inclusion; strict profiles retain Clang’s unavailable `FD_COPY` or `bcopy` diagnostic. Closed [#686](https://github.com/wove-lang/wove/issues/686) is not a remaining language prerequisite. |
| `adjtime` and `settimeofday` | Bundled through nullable shared and mutable native record loans. Each pointer and null combination compiles and links in the exposed profiles; these fixtures have no runtime invocations. Strict profiles exercise Clang's original unavailable-call diagnostics. Raw privilege, status and legacy timezone semantics remain native. [Nullable record contract #686](https://github.com/wove-lang/wove/issues/686) |
| `utimes`, `futimes`, and `lutimes` | Bundled through call-scoped shared arrays of canonical `Timeval` records, requiring at least two elements or explicit null for native current time. Landed [#2094](https://github.com/wove-lang/wove/pull/2094) supports ordinary shared and mutable native-record array helpers. Paired native controls compare raw status/errno, explicit timestamps at filesystem precision, current-time bounds, invalid microseconds, missing paths, invalid descriptors, input preservation, and link-versus-target effects. Owned resources are cleaned on normal and early exits; hidden profiles retain Clang diagnostics. |
| GNU `futimesat` | Deferred: its directory-relative path and null-path forms require separate focused contracts and tests. |
| `timeradd`, `timersub`, `timerclear`, `timerisset`, `TIMEVAL_TO_TIMESPEC`, and `TIMESPEC_TO_TIMEVAL` | Bundled with exact shared inputs and disjoint mutable outputs. Native C oracles cover carry/borrow normalization, full-width and negative seconds, clearing/truth, conversion and truncation. `TIMESPEC_TO_TIMEVAL` preserves the native timeval-first argument order. Hidden profiles retain Clang diagnostics; the conversion macros require GNU glibc or the exposed Darwin profiles. |
| `timercmp` and Darwin `timevalcmp` | Comparator macros take a C operator token and remain separate from the fixed-arity arithmetic operations. |
| Darwin `struct timeval64`, `struct clockinfo`, and `DST_*` | These are extension-profile members for separate coverage. The portable wall-time binding uses the native `struct timeval` and a typed null timezone. |

## Bundled `<sys/statvfs.h>` filesystem capacity

Both Clang frontends expose `statvfs`, `fstatvfs`, the eleven portable
fields, and the two standard flags on the macOS 27.2 SDK and Debian glibc
2.41 across C11, C17, and C23 on arm64 and x86-64. The public count
typedefs `fsblkcnt_t` and `fsfilcnt_t` are unsigned 32-bit types on
Darwin and unsigned 64-bit types on glibc LP64. The remaining portable
fields are native `unsigned long`. The C record occupies 64 bytes on
Darwin and 112 bytes on glibc LP64 including its reserved tail.
[LLVM libc statvfs checklist](https://libc.llvm.org/headers/sys/statvfs.html)

| Native members | Coverage or outstanding contract |
| --- | --- |
| `statvfs`, `fstatvfs`, `struct statvfs`, `fsblkcnt_t`, `fsfilcnt_t` | Both functions lend a complete mutable native record and return C's status. The path uses a call-scoped C string. Paired bundled and project fixtures compare real directory path and descriptor results to direct C calls, check missing-path and invalid-descriptor status, and verify every portable count and field against the initialized native record. |
| `ST_RDONLY`, `ST_NOSUID` | Both headers expose these native integer constants in every audited profile. |
| `ST_NODEV`, `ST_NOEXEC`, `ST_SYNCHRONOUS`, `ST_MANDLOCK`, `ST_WRITE`, `ST_APPEND`, `ST_IMMUTABLE`, `ST_NOATIME`, `ST_NODIRATIME`, `ST_RELATIME`, `ST_NOSYMFOLLOW` | The selected glibc GNU profile exposes these as C `int` constants. Each follows ordinary optional constant selection. |
| `statvfs64`, `fstatvfs64`, `struct statvfs64` | Glibc exposes the distinct record and calls with GNU or explicit large-file features. The view uses `__fsblkcnt64_t` and `__fsfilcnt64_t` as declared in the record. Ordinary calls continue to use the header's file-offset redirection. |
| glibc `f_type` | The current glibc headers declare an `unsigned int` field. The glibc 2.36 record uses that slot as reserved storage. Both Wove views preserve the entire native allocation. The field remains unprojected pending member/profile coverage; the existing native field contract leaves unavailable-member diagnostics with Clang. [glibc 2.36 declaration](https://github.com/bminor/glibc/blob/glibc-2.36/sysdeps/unix/sysv/linux/bits/statvfs.h) · [Native field contract #691](https://github.com/wove-lang/wove/issues/691) |

## Bundled message formatting

The macOS SDK 27.2 and Debian glibc 2.41 expose `fmtmsg` and 25 public
`MM_*` macros on arm64 and x86-64 in C11, C17, and C23. The function uses
native `long` classification, `int` severity and result, and four
`const char *` strings. The GNU `addseverity` declaration is visible on
glibc with the Wove feature defines. It is absent in the strict default
glibc profiles and the audited Darwin profiles.

| Members | Coverage or outstanding contract |
| --- | --- |
| Classification flags, severities, and returned status codes | The installed fixture compares all 20 `int` selections to their C header values. Darwin and glibc differ for `MM_APPL` (16, 8), `MM_UTIL` (32, 16), `MM_OPSYS` (64, 32), `MM_RECOVER` (4096, 64), `MM_NRECOV` (8192, 128), `MM_NOCON` (2, 4), and `MM_NOTOK` (3, −1). |
| `MM_NULLMC`, `MM_NULLSEV`, `MM_NULLLBL`, `MM_NULLTXT`, `MM_NULLACT`, `MM_NULLTAG` | `MM_NULLMC` is native `long` zero and `MM_NULLSEV` is `int` zero. Pass literal `null` for any of the four optional strings. `fmtmsg_text` fixes the label, severity, action, and tag omissions for text-only calls. [Nullable C strings #584](https://github.com/wove-lang/wove/issues/584) |
| `fmtmsg` | The complete-string and text-only calls print controlled output to stderr and return `MM_OK`. Explicit nulls for label, action, and tag produce the same text-only output and status as the fixed header operands. The fixture also checks the all-null, no-destination call and `MM_NOMSG` with stderr closed. |
| `addseverity` | When glibc exposes the GNU declaration, register or replace a severity with a direct NUL-free string literal backed by immutable executable storage. The binding returns the native status. A later `fmtmsg` reads the original bytes under glibc's registry lock. The `addseverity_remove` alias passes a fixed native null. The fixture covers later output, replacement, a rejected standard severity, and removal. [glibc implementation](https://codebrowser.dev/glibc/glibc/stdlib/fmtmsg.c.html#303) · [Retained severity storage #585](https://github.com/wove-lang/wove/issues/585) |

## Bundled filename matching

macOS SDK 27.2 and Debian glibc 2.41 declare `int fnmatch(const char *, const char *, int)`
on arm64 and x86-64 in C11, C17, and C23. The bridge passes checked, call-scoped
C strings for both byte views and preserves the original integer result.
[LLVM libc header inventory](https://libc.llvm.org/headers/fnmatch.html)

| Members | Coverage and availability |
| --- | --- |
| `fnmatch` and `FNM_NOMATCH` | Match and no-match cases compare the native status with direct C. An empty byte view supplies an empty C string. An embedded NUL is rejected at the argument span before entering C. |
| `FNM_PATHNAME`, `FNM_NOESCAPE`, `FNM_PERIOD` | The fixture compares each native value and tests slash matching, backslash escapes, and leading periods. Darwin uses pathname 2 and no-escape 1. glibc uses pathname 1 and no-escape 2. Both use period 4. |
| `FNM_LEADING_DIR`, `FNM_CASEFOLD`, `FNM_FILE_NAME` | These optional macros are visible with the Wove feature defines. Darwin's strict POSIX.1-2008 and ANSI profiles and glibc's strict POSIX.1-2008 profile hide them. The fixture checks a leading directory, case folding, and the pathname alias. |
| `FNM_IGNORECASE`, `FNM_EXTMATCH` | Darwin exposes the case-fold alias in its extended profile. glibc exposes the extended-pattern flag under the same conditions as its other GNU flags. Each selection has its own behavior case. |
| `FNM_NOSYS` | Darwin reserves this historical status and exposes it unconditionally. glibc exposes it when `_XOPEN_SOURCE` is defined and documents that its implementation never returns it. The fixture compares the selected native value. |

## Bundled file tree walk declarations

macOS SDK 27.2 and Debian glibc 2.41 expose the walk declarations and flags
below on arm64 and x86-64 in C11, C17, and C23.
[LLVM libc header inventory](https://libc.llvm.org/headers/ftw.html)

| Members | Coverage and availability |
| --- | --- |
| `FTW_F`, `FTW_D`, `FTW_DNR`, `FTW_NS` | Four native visit classifications are available in every audited profile. Darwin's `FTW_NS` is 4 and glibc's is 3. |
| `FTW_SL`, `FTW_DP`, `FTW_SLN`, `FTW_PHYS`, `FTW_MOUNT`, `FTW_CHDIR`, `FTW_DEPTH` | The live header controls optional selection. Darwin exposes them in all audited profiles. glibc requires extended X/Open for this group, with `FTW_SL` also exposed by its miscellaneous profile. Darwin and glibc differ in `FTW_SL` (5, 4), `FTW_DP` (3, 5), `FTW_CHDIR` (8, 4), and `FTW_DEPTH` (4, 8). |
| `FTW_ACTIONRETVAL`, `FTW_CONTINUE`, `FTW_STOP`, `FTW_SKIP_SUBTREE`, `FTW_SKIP_SIBLINGS` | These guarded GNU constants preserve the native flag and callback actions. |
| `struct FTW` | The live header controls optional selection of `Ftw`, with native `int base` and `int level`. The SDKs agree on offsets 0 and 4, size 8, and alignment 4. Darwin exposes the record in all audited profiles. glibc requires extended X/Open. [Optional native record selection #596](https://github.com/wove-lang/wove/issues/596) |
| `ftw`, `nftw` | The native prototypes lend the original path and native records for one callback invocation. A null status or an `FTW_NS` visit yields an absent Wove status. Early results and GNU `FTW_ACTIONRETVAL` values pass through. glibc also needs extended X/Open to select `nftw`. [Synchronous callbacks #597](https://github.com/wove-lang/wove/issues/597) |
| `ftw64`, `nftw64` | The SDK must expose the glibc large-file declarations. `nftw64` also needs extended X/Open. Import the callback's `Stat64` type from `<sys/stat.h>`. It exposes ten stable native fields and retains the original C record layout. The `st_atim`, `st_mtim`, and `st_ctim` fields and the scalar seconds and nanoseconds forms need native feature checks for X/Open 2008. Explicit 64-bit file offsets can redirect the ordinary glibc names to these symbols. |

## Audited `<glob.h>` members

The live audit covered both Clangs, Darwin and glibc on arm64 and x86-64, C11, C17, C23, and ten feature profiles. The SDK supplies eleven base flags/statuses and twelve optional spellings across the two systems. Values differ across platforms, including the sign of the error results. [LLVM glob.h checklist](https://libc.llvm.org/headers/glob.html)

| Member | Availability and contract |
| --- | --- |
| `GLOB_ABEND`, `GLOB_ALTDIRFUNC`, `GLOB_BRACE`, `GLOB_MAGCHAR`, `GLOB_NOMAGIC`, `GLOB_TILDE` | The native feature profile controls these shared extensions. `GLOB_ALTDIRFUNC` requires a complete alternate directory callback table. |
| `GLOB_LIMIT`, `GLOB_MAXPATH`, `GLOB_QUOTE` | Exposed by the audited Darwin header. The native SDK supplies the alias and flags. |
| `GLOB_ONLYDIR`, `GLOB_PERIOD`, `GLOB_TILDE_CHECK`, `glob_pattern_p` | Exposed by selected glibc profiles. The classifier has the exact native `int(const char *, int)` prototype. |
| `glob_t`, `glob64_t`, `globfree`, `globfree64` | `Glob` and the optional glibc `Glob64` own any paths left after a native call. The view lends the original `gl_pathc` strings past `gl_offs`. Tests use the SDK's actual size, alignment, and pointer table. Darwin `glob_t` occupies 88 bytes with `gl_pathv` at offset 32. Both glibc result types occupy 72 bytes with the table at offset 8. |
| `glob`, `glob64` | Initialize a fresh owner. The separate append entry points use the same native symbols with a mutable loan of the active owner. The error callback is either a synchronous borrowed path and native `int` or a null pointer. |
| `gl_flags`, Darwin `gl_matchc` | Reading these native scalar fields requires storage-owner field projections. Darwin `GLOB_LIMIT` uses the SDK default path limit when `gl_matchc` starts at zero. |
| `glob_b`, `gl_errfunc`, `gl_errblk` | Darwin configures the union while it invokes the error handler. When Blocks are enabled, `glob_b` uses a noescape block and needs a Blocks ABI contract. |
| `gl_closedir`, `gl_readdir`, `gl_opendir`, `gl_lstat`, `gl_stat` | These fields require checked alternate directory callbacks. Record tags and pointer qualifiers depend on the selected SDK and feature profile. |

## Audited `<grp.h>` members

The audit covered Apple Clang and LLVM Clang, arm64 and x86-64 Darwin
and glibc, C11, C17, C23, and ten feature profiles. Both installed SDKs
give `struct group` size 32 and alignment 8. Its native `char *` fields
`gr_name` and `gr_passwd` are at offsets 0 and 8, its unsigned 32-bit
`gr_gid` at 16, and its `char **gr_mem` at 24.
[LLVM header index](https://libc.llvm.org/headers/index.html)

| Member | Availability and contract |
| --- | --- |
| `struct group`, `size_t` | `Group` preserves the unsigned 32-bit `gr_gid` projection and exposes bounded name, password, and member views on caller-backed results. `Size` is native `size_t`. The fixtures check the native offsets and the projections from Wove and C. |
| `setgrent`, `endgrent` | Both take no arguments and return `void`. Darwin exposes them in all audited profiles. glibc requires X/Open or miscellaneous extensions. |
| `setgroupent`, `group_from_gid` | Darwin selects each declaration from the live header. `setgroupent` preserves the native result, including the cold and populated cache cases. `group_from_gid` snapshots the name or decimal fallback before another lookup can replace it, and preserves the null result when fallback is disabled. [Darwin lookup implementation](https://github.com/apple-oss-distributions/Libinfo/blob/main/lookup.subproj/libinfo.c) |
| `NSS_BUFLEN_GROUP`, `initgroups`, `setgroups` | glibc miscellaneous/GNU profiles expose the integer macro and the native operations. `initgroups` receives a checked C string and native `gid_t`. `setgroups` receives the native `size_t` and a checked array of native `gid_t` elements. |
| Darwin `getgrgid`, `getgrnam`, `getgrent`, `getgruuid` | Wove preserves lookup failure and copies all fields of a present thread-local record. The UUID argument is a writable view of exactly 16 bytes. The installed fixture keeps results alive across further lookups, enumeration resets, and worker calls. |
| glibc `getgrgid`, `getgrnam`, `getgrent`, `fgetgrent` | Each returns a nullable pointer to its own process-static result and releases its internal lock before returning. The backing buffer can grow or be replaced. `fgetgrent` shares its result across streams. A complete snapshot needs an application mutex shared by every caller of the corresponding static storage and held through the last read. These four declarations remain disabled. Their `_r` variants use caller-provided record and byte storage and report native status. `getgrent_r` shares the enumeration cursor with `getgrent`, `setgrent`, and `endgrent`. [glibc synchronization rules](https://sourceware.org/glibc/manual/2.41/html_node/Conditionally-Safe-Features.html) · [ID and name lookup source](https://codebrowser.dev/glibc/glibc/nss/getXXbyYY.c.html#168) · [Enumeration source](https://codebrowser.dev/glibc/glibc/nss/getXXent.c.html#94) · [Stream lookup source](https://codebrowser.dev/glibc/glibc/nss/fgetgrent.c.html#81) · [#636](https://github.com/wove-lang/wove/issues/636) |
| `getgrgid_r`, `getgrnam_r` | Darwin's ID lookup accepts the public native `Gid` typedef. On glibc the checked `u32` parameter matches the native prototype and also works in strict POSIX.1-1992, where the header omits the public `gid_t` spelling. Callers with a glibc `Gid` can convert it to `u32`. The public optional selector remains available in supported profiles. Name and ID fixtures cover status, absent records, `ERANGE`, and continued protection of the live buffer loan. [POSIX.1-1992 ID lookup](https://github.com/wove-lang/wove/issues/665) |
| Darwin `getgruuid_r` | Darwin extension profiles expose the native UUID lookup. It takes a 16-byte UUID and uses the same checked record and byte storage contract. |
| glibc `getgrent_r`, `fgetgrent_r`, `putgrent` | glibc GNU profiles expose all three. In the audited default-source profile `fgetgrent_r` is also visible. The reentrant readers lend their caller-backed records. `putgrent` writes the complete checked record to the borrowed native stream. [Caller-backed record support](https://github.com/wove-lang/wove/pull/661) |
| `gid_t` | Optional `Gid` selects the exact typedef from `<grp.h>`. Darwin exposes it across the audited profiles. glibc exposes it in POSIX.1-2001 and later, X/Open, or extension profiles. ISO and POSIX.1-1992 glibc report the original unavailable selector. The fixture checks conversion of a value above signed 32-bit range. [Optional scalar typedefs](https://github.com/wove-lang/wove/pull/652) |
| Darwin `_PATH_GROUP` | The optional immutable byte view reads `"/etc/group"` from the SDK string literal in extension profiles. Strict POSIX selection reports the original unavailable selector. The installed fixture checks the exact length and every byte. [Native string macros](https://github.com/wove-lang/wove/pull/655) |
| glibc `getgrouplist` | Miscellaneous and GNU profiles expose `int (const char *, gid_t, gid_t *, int *)`. The incoming `int` bounds a writable native `Gid` array. Wove preserves the native return value and updates the caller's count for a retry. The fixture checks zero and insufficient capacity, then verifies the count and group IDs from the successful retry. [In-out array counts](https://github.com/wove-lang/wove/pull/654) |
| Darwin `setgrfile` | Some profiles declare the function. A reference fails to link against the audited SDK on arm64 and x86-64. |

Darwin's UUID forms use its transitive `uuid_t` type. The glibc stream
forms use the transitive `FILE` type in the profiles that expose them.
[Darwin group database reference](https://github.com/apple-oss-distributions/Libinfo/blob/main/lookup.subproj/getgrent.3)
[glibc group lookup reference](https://sourceware.org/glibc/manual/2.41/html_node/Lookup-Group.html)

## Bundled `<string.h>` checked strings

The first installed slice uses the native `size_t` and the ordinary
`c-ext-cstr` contract for length and comparison calls. It retains the
already-written `strerror` owned snapshot. The five prototypes agree across
the audited Darwin and glibc C11, C17, and C23 SDK profiles. The
[LLVM libc string index](https://libc.llvm.org/headers/string.html) tracks
the rest of the native surface.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `strlen` and `size_t` | The result is the byte count before the NUL. Installed fixtures cover empty, ASCII, and multibyte input with the same ABI in bundled and project bridges. |
| `strcmp`, `strncmp`, `strcoll` | The two source views use the normal checked C-string conversion. `strncmp` uses native `size_t` and tests zero and a shared prefix. Both origins verify comparison signs. The `strcoll` fixture selects the C locale. |
| `strverscmp` | Linux-only optional GNU declaration with two shared checked C-string views and the raw native signed result. Native digit-run length and leading-zero rules remain native behavior. Fixtures cover both directions, equal/shared input, long digit runs, unchanged input bytes, errno, and C/C.UTF-8 private locale contexts against a separate volatile C reference. Static NUL failures do not retain heap or locale owners across the fatal guard. |
| `strerror` | Copy the borrowed native message into an optional owner. The fixture checks a retained error string against an independent C copy after a different `strerror` call. |
| `memcmp` | Shared binary byte views use the existing `c-ext-bytes` contract for both native `size_t` extents. Embedded NUL and high-bit bytes retain unsigned-byte comparison semantics; callers receive the native signed result, with only its sign specified. Bounds are checked against both views before the native call. |
| Linux `explicit_bzero` | Optional native void-return erasure uses the existing canonical string `Size`, checked exclusive byte extent and void-pointer adaptation. The synchronous loan ends on return. Native feature visibility and non-elision semantics remain authoritative; other copies and registers are outside the guarantee. The C consumer observes zero/partial/full erasure, untouched tail/guards, errno and post-call reuse. Output observations alone do not prove optimization resistance. |
| `strnlen` | The selected header/profile must expose the optional declaration. The normal `c-ext-cstr` adapter rejects embedded NUL, copies the supplied NUL-free bytes, and appends a terminator. Bounds may be shorter than, equal to, or longer than the logical input, including the native maximum, without exposing unterminated caller storage. Counts and results keep the native `size_t` identity. |
| `memcpy`, `memmove`, `memset`, and other writing memory operations | A separate binary-buffer slice covers destination extents, overlap, and writes. |
| `strchr`, `strrchr`, `strstr`, `strpbrk` | Shared checked terminated inputs return ordinary optional byte offsets through `c-ext-return-offset`: NULL is None, base is Some(0), and the appended terminator is Some(input.len). No pointer or source loan escapes. Both origins and all native C/profile contexts compare presence, offsets and errno to independent C calls, including empty inputs, zero-character searches and source-owner cleanup. |
| Tokenizers | Retained mutable input and cross-call state remain a separate contract. |
| `strerror_r` | Darwin exposes the XSI `int (int, char *, size_t)` form in its available profiles. Glibc exposes that form or the GNU `char *(int, char *, size_t)` form under different flags. The GNU pointer may refer to the supplied buffer or to library storage. The two ABI and lifetime contracts remain separate follow-up work. |
| Other scalar queries, locale-explicit comparisons, allocation, and destination-writing calls | Require per-member coverage in subsequent string slices. |

The binary comparisons share the existing string fixture's native build for
each provider origin and C/profile context. That executable also checks both
out-of-bounds operands with source spans. The bounded length fixture queries
the real declaration in the same context and retains its unavailable-selector
diagnostic. These use the existing grouped header target and shard ownership.

## Native string duplication and command processing

The bounded [member batch #1638](https://github.com/wove-lang/wove/issues/1638)
uses existing checked-text, nullable-input and allocation-snapshot contracts.

| Member | Native contract and coverage |
| --- | --- |
| `<string.h>` `strdup`, `strndup` | Copy each present malloc-compatible result immediately to an independent optional owned byte array, then release the original once with `free`. The provider imports its real `<stdlib.h>` dependency. `strndup` uses the existing string `Size` identity and bounds bytes before the first NUL; a zero bound can produce a present empty snapshot, and truncation can split UTF-8. Allocation failure stays null. The audited GNU ISO profiles expose both declarations in C23 and hide them in C11/C17; POSIX, X/Open and extension profiles expose them. The selected Darwin profiles expose both. Both provider origins compare native snapshots and retain outputs across calls and input mutation; a separate controlled native-call recipe counts releases and injects null/ENOMEM without claiming actual allocator exhaustion. |
| `<stdlib.h>` `system` | Checked nullable command text passes to the native command processor. Null queries availability; non-null calls return the original raw `int` status. The caller coordinates libc's process and signal effects. Both origins compare availability and fixed empty/exit commands with independent C calls, without interpreting a platform's status encoding. This public binding introduces no shell fallback inside the compiler. |

The grouped header fixtures retain ordinary native availability errors, null
input rejection, fixed-array embedded-NUL guards, native `SIZE_MAX` limits,
multiple output owners and early-return cleanup under O3 ASan/UBSan. SDK object
checks do not establish cross-target runtime behavior; GNU executions belong
to the header CI matrix.

Destination-returning memory writers still need generic result extents and
parameter provenance. Interior-pointer string searches cannot return loans
into temporary checked-C-string backing; tokenizers also retain mutable state.
Wide memory aliases and restartable `mbstate_t` conversion contracts remain
separate. `clock` and `CLOCKS_PER_SEC` use canonical `time.ClockTicks`
(`clock_t`), also privately imported by sys/times. `time.Clock` remains
`clockid_t`; neither identity is substituted or duplicated.

## Native scheduling parameters and message-queue attributes

The shared `sched.h` slice includes complete native `Parameters`
(`struct sched_param`) with its standard `sched_priority` field on Darwin and
Linux. The Linux process entry points are `sched_getparam`, `sched_setparam`, `sched_setscheduler` and
`sched_rr_get_interval`. The interval uses the canonical `time.Stamp`
representation. Query fixtures compare current native priority/interval records
against C; setter failure fixtures use an invalid process identifier, preserving
raw status and `errno` without changing another process's scheduling policy.
The inspected Darwin header does not declare this function family, so these
process functions retain Linux cfg guards. Affinity sets remain separate.
[LLVM scheduling checklist](https://libc.llvm.org/headers/sched.html) ·
[GNU native scheduling reference](https://sourceware.org/glibc/manual/latest/html_node/Basic-Scheduling-Functions.html)

`pthread_getschedparam` writes independent exclusive policy and canonical
`sched.Parameters` outputs for a valid live `pthread.Thread`.
`pthread_setschedparam` borrows that same record as shared input for the
synchronous native call. Both preserve native integer error-number results,
errno behavior and privilege rules without extending thread lifetime.
The current-thread fixture compares policy, priority and native status, reapplies
only the existing settings, and verifies state after reapplication and an
invalid-policy request. It uses no realtime policy changes, expired identifiers
or timing thresholds. Both provider origins retain canonical identity,
shared-input/exclusive-output permissions and disjoint output storage.
[Native pthread scheduling contract](https://man7.org/linux/man-pages/man3/pthread_setschedparam.3.html)

Linux `mq_setattr` accepts a shared native `Attributes` record and an optional,
disjoint mutable previous-attributes loan. The fixture toggles `O_NONBLOCK` on
its own queue descriptor, checks that the other supplied fields are ignored,
compares previous and queried attributes, restores flags with a null previous
output, and closes/unlinks the queue. An invalid descriptor compares raw status
and `errno` against C. The queue handle keeps its existing caller-managed lifetime;
creation, timed transfers and retained notifications remain separate.
[Native queue-attribute reference](https://man7.org/linux/man-pages/man3/mq_setattr.3.html)

The Linux `mq_send` / `mq_receive` declarations reuse canonical `unistd.Size`
(`size_t`) and `unistd.SignedSize` (`ssize_t`). The existing `c-ext-bytes`
adapter checks the exact captured native count against the actual shared or
writable byte view before native entry, including high-bit counts. Libc owns
the queue's `mq_msgsize` and `EMSGSIZE` behavior. Receive writes a separate
exclusive `u32` priority slot; neither loan is retained and Queue remains
caller-managed. The Linux-only fixture extends the existing isolated queue
setup and runner with priority/payload, zero/short/full messages, nonblocking
empty/full errors, exact native failure comparisons, owner boundary canaries,
post-call reuse and close/unlink on normal and early paths. Native execution
requires a real Linux target; Darwin omission and seed-only CI are not runtime
qualification. Timed operations, queue creation and notifications remain separate.
[Native receive contract](https://man7.org/linux/man-pages/man3/mq_receive.3.html) ·
[Native send contract](https://man7.org/linux/man-pages/man3/mq_send.3.html)


## Bundled `<pthread.h>` scalar queries

The current-thread follow-up preserves native target signatures:
Darwin `pthread_setname_np` accepts checked name bytes, while Linux also accepts
the canonical live `Thread`. Both use a call-scoped C-string loan and return the
native integer result without retaining input storage. Native naming limits and
errno remain library behavior; the controlled fixture saves and restores its
original current-thread name on normal and early paths.

Darwin `pthread_get_stacksize_np` returns canonical `unistd.Size` without a
default-size or stack-memory claim. `pthread_threadid_np` writes a fixed-width
`u64` through an exclusive loan; copying its numeric value confers no ownership
or post-exit identity guarantee. Linux `pthread_setschedprio` retains its native
priority-only request and privilege/error semantics. Its fixture reapplies only
the captured current priority, compares invalid-priority results, and verifies
unchanged policy and priority through native calls.

Both bridge origins retain the actual native profile visibility. The scalar
fixtures compare values/status/errno with native calls, preserve output
permissions and nominal identities, and use only a live current-thread ID.
No cancellation, retained callback, raw stack pointer, affinity mask or new
thread/attribute lifecycle is exposed.
[Linux naming contract](https://man7.org/linux/man-pages/man3/pthread_setname_np.3.html) ·
[Linux priority contract](https://man7.org/linux/man-pages/man3/pthread_setschedprio.3.html)

`pthread_getcpuclockid`, where the selected native header declares it, accepts
the canonical `pthread.Thread` and writes canonical `time.Clock` through an
exclusive loan. Its native zero or positive error-number result is returned
unchanged; it does not confer thread ownership or keep either identifier alive.
The ordinary pthread availability runner uses only the live current-thread ID
from `pthread_self`, compares status/errno and the clock identity with a native
call, and queries the resulting clock through existing `clock_getres`. The
resolution comparison has no elapsed-time threshold. Missing declarations and
unavailable native execution are not runtime qualification. Thread creation,
joining, callbacks and expired identifiers remain separate.


The bounded [member follow-up #1592](https://github.com/wove-lang/wove/issues/1592)
adds a partial provider for Darwin's `pthread_main_np` and
`pthread_is_threaded_np`. Both preserve native `int` as `i32`.
The first observes the actual calling thread. The second reports historical
thread creation; joining a peer does not make it a live-thread count. Strict
POSIX/XOpen profiles hide both native declarations, and the screened glibc
SDKs contain the header but neither member. Authored bridge declarations remain
trusted; Clang owns native availability and call diagnostics.

The grouped fixture uses a public Wove library entry and C-exported query
function. A separate C consumer calls it on its main thread and on a real
native peer, comparing each raw result to an independent volatile native
reference. Mutex/condition coordination keeps the peer alive through the main
observations. Normal, partial setup, live-peer failure, and early completion
paths join every created peer before destroying its backing. An instrumented
process may already have created a thread before its first query.

The provider also exposes `pthread_getconcurrency` and `pthread_setconcurrency`
as native `i32` functions. This is a process concurrency hint, not a live-thread
count or a scheduling guarantee. Zero delegates policy to the implementation;
set returns its native error number independently of `errno`. The fixture
compares negative, zero and positive requests against C and restores the original
hint. Darwin exposes the pair in all four screened feature profiles; the retained
glibc headers expose it under XOpen and GNU extensions. Hidden glibc calls retain
Clang diagnostics for equivalent project and bundled declarations.
[POSIX concurrency reference](https://pubs.opengroup.org/onlinepubs/9699919799/functions/pthread_setconcurrency.html)

The identity-only [#2297](https://github.com/wove-lang/wove/issues/2297) slice adds
canonical `Thread` for exact native `pthread_t`, `pthread_self` and
`pthread_equal`. The native typedef passes unchanged through ordinary Wove
helpers and imports. Equality calls the native operation and preserves its raw
zero or nonzero `i32` result; it is not normalized to `bool`. Darwin's observed
pointer-valued ID and integer-valued implementations are not replaced with a
builtin integer, pointer cast or byte representation.

Use valid live thread IDs. Copying an ID does not own, retain, join, detach or
extend the lifetime of a thread. IDs can be reused after their native lifetime
ends. No ordering, arithmetic, zero sentinel or cross-process identity contract
is exposed. The native fixture owns a separate live peer, compares both origins
and both equality orders against actual native results, then joins the peer.
Canonical aliases across helper imports and builtin/other-alias/result
boundaries use the ordinary language rules. The existing profile runner covers
C11/C17/C23 and ISO/POSIX/XOpen/extensions, with separate O3/ASan/UBSan contexts.
The original screening proves Darwin's pointer-valued transport; actual glibc
coverage belongs to the existing Linux CI lane rather than a local claim.
[Identity and lifetime](https://man7.org/linux/man-pages/man3/pthread_self.3.html),
[native equality](https://man7.org/linux/man-pages/man3/pthread_equal.3.html).

`pthread_getname_np` copies into a writable view of canonical `unistd.Char`,
with its original `unistd.Size` capacity checked against that view before the
call. Read terminated text only after a successful positive-capacity result.
Native status, errno and short-buffer behavior are preserved. The selected
native header controls visibility; in particular this extension is hidden by
some strict feature profiles. `pthread_kill` belongs to `<signal.h>` and imports
the same canonical `pthread.Thread` identity.

Both fixture origins use only the live current thread. A native fixture saves
and restores its original name while establishing a nonempty test name, so it
can exercise the observed minimum successful capacity and the immediately
shorter buffer without assuming a host name or platform limit. Native controls
compare status, errno and successful terminated bytes; failure-buffer contents
remain unspecified. Prefix/suffix guards, original-width oversize counts,
buffer permissions and post-call reuse retain their ordinary contracts. Normal
and early exits verify original-name restoration, including initially empty
names. The signal-zero test registers no signal handler and sends no signal.

Thread creation, retained callbacks, attributes, cancellation, synchronization
storage, initialization protocols and thread-specific storage remain separate.
The historical ready-batch presence counts above stay attributed to that batch.

## Bundled `<stdint.h>` integer families

The provider exposes exact-width, least-width, and fast signed and unsigned
typedefs for N = 8, 16, 32, and 64, along with their signed minimum and
maximum and unsigned maximum. The pointer-width and maximum-width families
also preserve their distinct native typedefs and limit expressions.
Clang confirmed the typedefs, integer constant expressions, and endpoint
values under C11, C17, and C23 for arm64 and x86-64 on macOS SDK 27.2 and
Debian glibc 2.41. The [LLVM libc stdint index](https://libc.llvm.org/headers/stdint.html)
lists the wider header surface.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `int8_t` and `uint8_t`, `int16_t` and `uint16_t` | Preserve the signed and unsigned C typedefs. All six limit expressions have the promoted type `int`. |
| `int32_t` and `uint32_t` | The signed limits have type `int`. `UINT32_MAX` has type `unsigned int`. |
| `int64_t` and `uint64_t` | The limit expressions use their corresponding typedef's native type. Darwin uses `long long` and `unsigned long long`. Glibc uses `long` and `unsigned long` on the audited targets. The shared bridge preserves each spelling through the exact-width typedef. |
| `int_leastN_t` and `uint_leastN_t` | The audited SDKs use the same widths as their exact-width typedefs. Limits have the same types and values as the corresponding exact-width limits. |
| `int_fast8_t`, `uint_fast8_t`, `int_fast64_t`, and `uint_fast64_t` | Both SDKs use widths 8 and 64. The fast-8 limits promote to `int`. The fast-64 limits preserve the signed and unsigned native typedefs. |
| `int_fast16_t`, `uint_fast16_t`, `int_fast32_t`, and `uint_fast32_t` | Darwin uses 16 and 32 bits and the corresponding exact-width limit types. Glibc uses native 64-bit `long` and `unsigned long` in both families. The Linux branch declares the limits with the fast typedefs and preserves the full 64-bit endpoints. |
| `intptr_t` and `uintptr_t` | The typedefs and their three limit expressions use native `long` and `unsigned long` across the audited SDKs. The fixture checks all three 64-bit endpoints through the pointer-width types. |
| `intmax_t` and `uintmax_t` | The matching limits also use native `long` and `unsigned long`. The bridge and fixture keep the maximum-width types distinct from the pointer-width family. |
| `PTRDIFF_MIN`, `PTRDIFF_MAX`, `SIZE_MAX`, `SIG_ATOMIC_MIN`, and `SIG_ATOMIC_MAX` | The differences use native `long`, the size limit uses `unsigned long`, and the signal atomic limits use `int`. The C header exposes the expressions without a separate header dependency. |
| `WCHAR_MIN` and `WCHAR_MAX` | The expressions are `unsigned int` on arm64 glibc and `int` on x86-64 glibc and both Darwin targets. The fixture checks the zero or negative minimum and the matching maximum. |
| `WINT_MIN` and `WINT_MAX` | Both glibc targets expose `unsigned int`. Both Darwin targets expose `int`. The fixture verifies the exact native type and the full range. |
| C23 width macros | All 33 use native `int` and `c-ext-optional`, so Clang resolves availability under the effective C flags. On the audited glibc SDK, C23 exposes all widths. C11 and C17 expose them with GNU extensions or `_ISOC23_SOURCE`, `_ISOC2X_SOURCE`, or `__STDC_WANT_IEC_60559_BFP_EXT__`. Both glibc targets report 64 for signed and unsigned fast-16 and fast-32. The audited Darwin SDK exposes none of the widths. |
| `__STDC_VERSION_STDINT_H__` | Absent from the audited Darwin and glibc SDKs, including their C23 profiles. |
| `INTN_C`, `UINTN_C`, `INTMAX_C`, and `UINTMAX_C` | Each constructor uses a `c-ext-macro-integer-literal` formal to check the input range and pass a single unsuffixed C integer token. Clang checks the expansion against `int` for the signed and unsigned 8- and 16-bit results and `INT32_C`, `unsigned int` for `UINT32_C`, and the corresponding native typedef for the 64-bit and maximum-width results. |

The installed fixture uses both the bundled and project-authored declarations.
It passes every boundary value through a parameter of the corresponding
native type. A C oracle checks the header's expression types and compares
the values. The width fixture checks every imported value when the audited
width family is present and the selector diagnostic when it is absent.
Both bridge origins exercise zero and the largest accepted operand for
every constructor, including decimal, hexadecimal, and binary spellings.

## Bundled `<inttypes.h>` operations and formats

All six functions in the [LLVM libc inttypes catalog](https://libc.llvm.org/headers/inttypes.html)
are declared in the audited macOS SDK 27.2 and Debian glibc 2.41 headers
under C11, C17, and C23 on arm64 and x86-64. Clang checked both
arithmetic prototypes and the exact native result layout in 264 profiles.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `imaxabs` | The argument and result reuse the exact `intmax_t` identity from `<stdint.h>`. The installed fixture checks zero, both signs, and both largest representable magnitudes. The native contract requires a representable magnitude. |
| `imaxdiv_t` | Wove exposes `quot` and `rem` as the defining `IntMax` type. Both C fields have native `intmax_t` type. The record is naturally aligned and the two fields have offsets zero and `sizeof(intmax_t)`. The fixture reads both fields and passes the record to C to compare it with a native result. |
| `imaxdiv` | Uses the exact `imaxdiv_t` by-value result and `intmax_t` operands. Both bridge origins check all operand signs, zero numerator, and representable 64-bit limits. The denominator must be nonzero and the quotient must be representable. [Generic native result support](https://github.com/wove-lang/wove/pull/733) |
| `strtoimax`, `strtoumax` | The bridge uses checked `c-ext-cstr` input and `c-ext-cstr-offset` to report the byte position before releasing the input. Results reuse the defining `IntMax` and `UIntMax` types from `<stdint.h>`. Both provider origins check no conversion, partial and full consumption, and `ERANGE`. A direct C call checks the binary-prefix behavior selected by each profile. Clang checks the prototypes and selects the glibc `__isoc23_*` redirects in the C23 and earlier GNU profiles. [Generic end-offset support](https://github.com/wove-lang/wove/pull/744) |
| `wcstoimax`, `wcstoumax` | Both calls reuse `WChar` from `<stddef.h>` and `IntMax` or `UIntMax` from `<stdint.h>`. The shared terminated-array contract passes `const wchar_t *` and an optional `wchar_t **`, returning the position in elements before releasing the input. Both provider origins compare no, partial, and full conversions, range errors, null destinations, `errno`, and C23 binary prefixes against the native header. Clang selects the active glibc redirect. [Generic terminated-array support](https://github.com/wove-lang/wove/pull/766) |
| `PRId`, `PRIi`, `PRIo`, `PRIu`, `PRIx`, `PRIX` | All 84 traditional printing macros use the existing C string constant contract. One native literal expansion backs each immutable byte view. The installed fixtures compare the bytes and length of every exact, least, fast, pointer, and maximum-width selector with the active C header. |
| `SCNd`, `SCNi`, `SCNo`, `SCNu`, `SCNx` | All 70 traditional scanning macros use the same immutable byte views as the printing formats. The native literal oracle verifies bytes and lengths for every exact, least, fast, pointer, and maximum-width selector. |
| `PRIb`, `PRIB`, `SCNb` | The 28 binary printing and 14 binary scanning macros use ordinary optional C string constants. Clang determines availability from the header and effective flags. The audited glibc SDK exposes all 42 in C23 and the earlier-mode GNU profiles. They are absent on the audited Darwin SDK and in the other earlier-mode glibc profiles. The shared oracle checks the literal bytes and lengths when the binary formats are available. |
| `__STDC_VERSION_INTTYPES_H__` | Absent in all audited Darwin and glibc profiles. |

## Bundled `<stddef.h>` coverage

Clang's direct header inventory covers C11, C17, and C23 with ISO, POSIX,
X/Open, extensions, and Annex K settings on Darwin and glibc arm64 and
x86_64. Both bridge origins use the same native typedef and macro forms.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `size_t`, `ptrdiff_t`, and `wchar_t` | `Size`, `PtrDiff`, and `WChar` preserve exact C typedefs. The fixtures round-trip the native unsigned maxima and the signed pointer-difference minimum. `wchar_t` is `unsigned int` on glibc arm64 and `int` on the other audited targets. |
| `rsize_t` | The optional `RSize` uses the exact native typedef. The audited Clang headers expose it when `__STDC_WANT_LIB_EXT1__=1`. The fixtures check the largest representable value with the opt-in flag and the selector span without it. |
| glibc `max_align_t` | `MaxAlign` uses an optional complete native record view with an empty field list. The C typedef supplies its size and alignment. The installed fixture checks the size of the Wove allocation's emitted type and its address alignment against the C typedef. |
| Darwin `max_align_t` | The same public `MaxAlign` name uses `c-ext-long-double` to retain the native typedef spelling and exact ABI. The installed fixture passes a value that needs the full target precision through a C return and parameter for both provider origins. [Compiler prerequisite #783](https://github.com/wove-lang/wove/issues/783) |
| `unreachable()` | The zero-argument void macro is emitted directly. The fixture calls it on a path unreachable for the test executable. The audited C23 headers define it. Clang diagnoses a call in earlier modes without the macro. |
| `NULL` | The bridge uses `c-ext-null-value` to pass the header's original macro in fixed `c-ext-nullable` slots. The audited C11, C17, and C23 headers expand it to `((void*)0)`. [Compiler support #801](https://github.com/wove-lang/wove/issues/801) |
| `nullptr_t` | `Nullptr` uses `c-ext-nullptr-t` and `c-ext-optional`. The selected C23 header supplies the exact type of `nullptr`. Earlier audited modes report that the typedef is unavailable. [Compiler support #784](https://github.com/wove-lang/wove/issues/784) |
| `offsetof` | The macro accepts a native record type and one directly declared field. Clang validates the native designator and exact `size_t` result. Nested fields and array element designators need a general checked member path operand. [Compiler support #785](https://github.com/wove-lang/wove/issues/785) |
| `__STDC_VERSION_STDDEF_H__` | Absent in the audited profiles. |

## Bundled `<stdlib.h>` coverage

Both drivers load the renamed [stdlib.h.wove](stdlib.h.wove) provider.
The installed fixture uses the same checks for bundled and project bridges
in C11, C17, and C23.

| Native members | Coverage or outstanding contract |
| --- | --- |
| `NULL` | The shared `c-ext-null-value` contract passes the original macro to a fixed nullable slot. The fixture imports `NULL` from both `<stdlib.h>` and `<stddef.h>` under separate aliases and calls the native `mblen` reset with each. The allocating `realpath` bridge retains its existing literal-only `c-ext-null` contract. |
| `MB_CUR_MAX` | Each read evaluates the exact native expression through `c-ext-macro`. The audited glibc headers return `size_t`, using the defining `Size` alias from `<stddef.h>`. Darwin expands to an `int` lvalue or an `int`-returning call, so its binding uses `i32`. The fixture compares with C in the startup locale, after setting a multibyte locale, and after restoring the `C` locale in the same isolated process. |
| `abort`, `_Exit`, `quick_exit`, and `at_quick_exit` | All four declarations are available in the audited Darwin and glibc C11, C17, and C23 profiles. Darwin hides `_Exit` when `_ANSI_SOURCE` is set. The optional bridge selection follows the active header. Clang checks exact prototypes. The installed fixtures compare the subprocess signal or exit status with native C and check which callbacks run and in what order. `atexit` and `at_quick_exit` use the shared retained callback contract. |
| `labs` and `llabs` | Operands and results use the defining stdlib `Long` and `LongLong` types. As with `abs`, the magnitude must be representable in the native result type. Both provider origins compare zero, both signs, values outside the `int` range and the largest representable magnitude with C. Clang rejects exchanged native types through the shared `c-ext-prototype` check. |
| `div`, `ldiv`, `lldiv` | C returns the complete `div_t`, `ldiv_t`, or `lldiv_t` result by value. The `quot` and `rem` fields use native `int`, `long`, or `long long`, reusing the integer parser types for the wider forms. The denominator must be nonzero and the quotient must fit the result field. The quotient truncates toward zero and the remainder has the numerator’s sign when nonzero. Both origins verify the signatures, field types, complete layouts and direct C results, including values outside the `int` range. |
| `rand`, `srand`, `rand_r`, and `RAND_MAX` | `rand` and `srand` share the process-wide native generator. Glibc synchronizes individual calls. Portable callers coordinate the shared state across threads and serialize dependent sequences. `rand_r` updates one initialized caller-owned `unsigned int` through an exclusive call loan. Strict ISO glibc and Darwin `_ANSI_SOURCE` hide `rand_r`. Both installed providers compare native results, seed updates, independent seeds, and the shared stream with direct C. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/ISO-Random.html) · [Darwin libc](https://github.com/apple-oss-distributions/Libc/blob/main/stdlib/FreeBSD/rand.c) |
| `random`, `srandom`, and `srandomdev` | The native result is `long` in 0 through 2147483647. `srandom` takes an `unsigned int` and `srandomdev` uses system entropy to reseed the same active generator. Glibc shares state with `rand` and `srand`. Darwin keeps the two generators separate. Coordinate access to shared state when a sequence must be repeatable. The audited glibc ISO and POSIX profiles and Darwin `_ANSI_SOURCE` hide `random` and `srandom`. The audited Darwin ISO and extension profiles expose `srandomdev`. Both installed providers compare seeded and interleaved calls with direct C. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/BSD-Random.html) · [Darwin BSD generator](https://github.com/apple-oss-distributions/Libc/blob/main/stdlib/FreeBSD/random.c) · [Darwin ISO generator](https://github.com/apple-oss-distributions/Libc/blob/main/stdlib/FreeBSD/rand.c) |
| `initstate` and `setstate` | The native generator can retain a caller-supplied state buffer across calls and return a pointer to prior state. These declarations require a retained buffer and a contract for the returned state pointer. |
| `arc4random`, `arc4random_uniform`, and `arc4random_buf` | The active C header supplies the native `uint32_t` scalar prototypes and the buffer's `void *` and `size_t` formals. The buffer loan accepts zero, a prefix, or the full mutable view. Wove checks the requested byte extent before the call. Darwin exposes them in the audited ISO and extension profiles unless `_ANSI_SOURCE` is set. Glibc exposes them in the extension profile. Installed fixtures exercise positive non-power-of-two and full-width bounds, and preserve the native zero result for bounds zero and one. [Darwin libc manual](https://github.com/apple-oss-distributions/Libc/blob/main/gen/FreeBSD/arc4random.3) · [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/High-Quality-Random.html) |
| `drand48`, `lrand48`, `mrand48`, and `srand48` | The three result calls advance one process-wide 48-bit generator. Serialize access when threads share its state. `drand48` returns a C `double` in [0, 1). `lrand48` and `mrand48` return a native `long` with unsigned 31-bit and signed 32-bit ranges, respectively. `srand48` accepts a C `long`, uses its low 32 bits, sets the low 16 state bits to 0x330E, and resets the generator parameters. The audited Darwin profiles expose the calls except under `_ANSI_SOURCE`. Glibc exposes them in the X/Open and extension profiles. The installed fixtures compare reseeded, interleaved calls with direct C. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) · [Darwin libc seeding](https://github.com/apple-oss-distributions/Libc/blob/main/gen/FreeBSD/srand48.c) |
| `erand48`, `nrand48`, and `jrand48` | Lend an initialized mutable view for the call. The checked extent covers the first three native `unsigned short` words, and libc updates those words in place. The result ranges match `drand48`, `lrand48`, and `mrand48` respectively. The state words belong to each caller, and the generator multiplier and addend are process-wide. Coordinate access to native generator parameters when other code seeds or reconfigures them. Glibc designates the non-reentrant forms MT-Unsafe. Both installed providers compare independent interleaved state updates and results with direct C and check guard elements and a short view. The audited Darwin profiles expose the calls except under `_ANSI_SOURCE`. Glibc exposes them in X/Open and extension profiles. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) |
| `lcong48` | The exclusive checked view lends the first seven initialized `unsigned short` words to C. Words 0–2 set the 48-bit state, words 3–5 set the 48-bit multiplier, and word 6 sets the addend. The three-word values are ordered least significant word first. The native function reads the input and changes parameters used by the process-state and caller-state generators. `srand48` restores the default multiplier and addend. The installed fixtures compare custom and reset draws with direct C and check the input and guard words. The audited Darwin profiles expose the call except under `_ANSI_SOURCE`. Glibc exposes it in X/Open and extension profiles. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) |
| `seed48` | The mutable view supplies three initialized `unsigned short` words in least-significant-first order. The shared array snapshot copies the previous three words into a fixed Wove value before libc can reuse its storage. `seed48` restores the default multiplier and addend. Serialize state access across the call and its copy. Darwin exposes this declaration outside `_ANSI_SOURCE`. Glibc exposes it in X/Open and extension profiles. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) |
| `srand48_r`, `drand48_r`, `lrand48_r`, and `mrand48_r` | Glibc exposes these declarations and the complete opaque `struct drand48_data` under its default or GNU feature definitions. Allocate each state zero-initialized or seed it before drawing. Keep the caller-owned state alive for each call and lend it exclusively. Draws write into a separate mutable `double` or native `long` slot on success, and the bridge preserves the original `int` status. Each state has independent generator parameters. The installed fixtures compare interleaved state and process-wide results with direct C. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) |
| `erand48_r`, `nrand48_r`, and `jrand48_r` | Each call exclusively lends three initialized native `unsigned short` words, the caller-owned opaque generator, and a separate result slot. The call updates all three words using the generator's parameters. On success it writes a C `double` or native `long` and returns the original `int` status. Both installed providers compare interleaved states, all updated words, and each result with direct C. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) |
| `seed48_r` and `lcong48_r` | Both return the original `int` status and lend the caller-owned opaque generator exclusively. `seed48_r` reads the first three initialized words and restores the default multiplier and addend. `lcong48_r` reads seven initialized words for the new state, multiplier, and addend. Multiword integers are least significant word first. The active glibc header exposes all five reentrant array functions with its default or GNU feature definitions. Installed fixtures check guards, short views, custom parameters, and independent reseeding. [Glibc manual](https://sourceware.org/glibc/manual/latest/html_node/SVID-Random.html) |
| `atoi`, `atol`, `atoll`, and `atof` | Checked C-string input and exact native `int`, `long`, `long long`, and `double` results. The converted value must fit its native result type. These functions return the value alone, without a conversion position or separate error status. The active C header supplies the native calls and any inline redirection. Both provider origins compare whole and prefix inputs with direct C. |
| `strtol`, `strtoll`, `strtoul`, `strtoull` | The bridge declares the exact native `long`, `long long`, `unsigned long`, and `unsigned long long` result types. The position forms use `c-ext-cstr-offset`. The `_value` selectors pass a fixed native `char **` null. Bases are 0 or 2 through 36 under the native contract. Both provider origins compare results, positions, and `errno` with C. Glibc selects its own `__isoc23_*` redirects and binary-prefix behavior from the active header profile. |
| `strtof` and `strtod` | The `f32` and `f64` bindings retain the exact C `float` and `double` results. Each has a checked byte-position form and a `_value` selector that supplies a fixed native `char **` null. Bundled and project fixtures compare the results, positions, and `errno` with C, including precision boundaries and a range error limited to `float`. |
| `strtold` | The result uses the exact `LongDouble` identity shared with `<math.h>`. The `strtold` selector reports a checked byte position within the original view, including its end, through `c-ext-cstr-offset`. The `strtold_value` selector supplies a fixed native `char **` null. Both use the original C function and preserve its native result and `errno`. Wove trusts the authored bridge; Clang reports native call incompatibilities while compiling the emitted C. Installed bundled and project fixtures compare complete and partial conversion, no conversion, and range errors with C. |
| `strtof32_value` and `strtof64_value` | GNU/Linux value-only selectors call `strtof32` and `strtof64` with checked C-string input and a fixed native `char **` null. Their results use the canonical `Float32` and `Float64` identities selected privately from `<math.h>`, allowing direct forwarding into the corresponding neighbor operations without exporting more types or converting builtin floats. |
| `strtof32x_value` | GNU/Linux value-only parsing uses the canonical `Float32x` identity selected privately from `<math.h>`, checked C-string input and a fixed native `char **` null. Builtin `f64`, `Float64` and separately declared `_Float32x` aliases remain distinct. |
| `strtof64x_value` | GNU/Linux value-only parsing privately selects canonical `Float64x` from `<math.h>`. Checked C-string input and a fixed native `char **` null preserve the selected native result and errno/fenv without a positional parser or implicit conversion. |
| `strtof128_value` | GNU/Linux value-only parsing privately selects canonical `Float128` from `<math.h>`. Checked C-string input and a fixed native `char **` null preserve the exact native result and errno/fenv without exposing an end position or converting through builtin `f128`. |

### Ordinary floating value formatting

GNU/Linux `strfromf`, `strfromd` and `strfroml` (#1523) format exact C
`float`, `double` and canonical math `LongDouble` arguments. These calls
are not variadic and do not promote the `float` argument. Their output is
an exclusive mutable byte view with a checked native `Size` capacity.
The format uses the existing checked C-string contract, which rejects
embedded NUL before entering libc. Wove does not parse the format.

The caller must supply the native restricted format: percent, optional
precision without an asterisk, then one `a`, `A`, `e`, `E`, `f`, `F`, `g`
or `G` conversion. Flags, width, length modifiers and additional text are
outside that contract. Invalid native formats have undefined behavior and
are never executed by the fixtures. Capacity includes the terminator;
zero writes nothing. Positive capacities retain at most capacity minus one
characters followed by NUL. The original signed `int` result reports the
full hypothetical character count excluding NUL, or a negative error.
Complete output requires a nonnegative result smaller than capacity.

The assessed glibc 2.41 SDKs expose the trio in C23 under all seven screened
profiles, and in C11/C17 with GNU or BFP extensions. The Darwin SDK exposes
none. No feature or language-standard override is added. The existing
shared runner's native availability selection exercises the actual exposed
functions in each original stdlib context. Bundled and equivalent user
bridges share their contracts, canonical types, flags and scheduling.

A grouped native oracle compares complete guarded buffers, original signed
counts, errno, exception flags and rounding. Six capacities include empty
zero-size views, one and two bytes, exact count, full count plus NUL and a
larger bounded buffer. Sixteen typed values/formats include signed zeros,
precision and subnormal boundaries, native finite limits, infinities,
quiet NaNs, decimal rounding and all eight conversion styles. Every native
rounding mode and both clear/pre-seeded sticky-flag states are exercised.
Native calls through independent volatile references preserve the exact
argument type and actual platform behavior.

Every profile owns and restores its full floating environment and errno,
and observes its unchanged numeric locale. Separate GNU-profile runs also
own a private thread locale and independently check trap-state restoration.
Environment-only and locale-active failures plus normal and early exits
exercise cleanup. This distinction avoids inventing GNU locale declarations
in strict C23 profiles. Checked-format NUL rejection, output extent guards,
nominal argument identities and overlapping loans remain explicit controls.
The existing optimized address/undefined sanitizer recipes are reused.

The extended native companions below reuse this formatting protocol.
Decimal, encoding and unavailable platform variants remain unprovided.
SDK syntax/object checks are separate
from supported native Linux runtime evidence; #318 remains open.

[GNU floating output](https://sourceware.org/glibc/manual/2.41/html_node/Printing-of-Floats.html),
[C23 draft, sections 7.24.1.3 and 7.23.6.5](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf).

### Native FloatN and FloatNx value formatting

GNU/Linux `strfromf32`, `strfromf64`, `strfromf32x`, `strfromf64x` and
`strfromf128` (#1556) accept the existing canonical math `Float32`,
`Float64`, `Float32x`, `Float64x` and `Float128` identities, respectively.
Stdlib imports those types privately. Builtin floating operands, other
canonical types and independently authored native aliases remain distinct;
native producers can forward their values through ordinary Wove helpers.

These fixed calls use the ordinary trio's exclusive byte-view/native `Size`
capacity, checked C-string format and native signed `int` result. The same
caller-authored valid-format obligation, zero-capacity behavior, truncation,
NUL termination and full would-have-written count apply. No new type,
conversion, constructor, pragma, format parser or product wrapper is added.

Both pinned glibc SDK targets expose the five companions in GNU profiles
under C11/C17/C23. The other six screened profiles and Darwin lack these
declarations. Declaration-only Wove checks trust the authored bridge;
Clang diagnoses native uses under the actual feature flags and C mode.
No native absence is turned into a Wove declaration audit. `strfromf16` and
`strfromf128x` remain deferred: neither name was present in the screened
contexts, and corresponding canonical Wove types are not provided.

The grouped formatter oracle reuses environment ownership, guarded output,
capacity and count/status comparisons for five actual native argument types.
Each complete client checks 3,840 native result/status pairs plus five early
calls, using independent volatile references, every rounding mode and both
sticky-flag states. The native Float64x/Float128 range corpus preserves
target-specific precision without narrowing through builtin floats. Partial
setup failures, normal and early cleanup retain the existing errno/fenv and
private-locale checks. Both declaration origins use the shared header runner
and unchanged plain/optimized sanitizer recipes; no CI shard is added.
Nominal/alias, helper forwarding, loans, NUL formats and extent failures
remain explicit controls. Native SDK object evidence is recorded separately
from supported Linux link/runtime results. The wider #318 inventory stays open.

### Native Float32 and Float64 value parsing

The two GNU/Linux value-only parsers (#1483) reuse `c-ext-cstr` and the
canonical math types. Callers import `Float32`/`Float64` from `<math.h>`;
the stdlib provider selects those types within its bridge. Ordinary Wove
helpers can return a parsed native value and pass it to `nextupf32`,
`nextdownf32`, `nextupf64` or `nextdownf64`. Builtin floats and separately
declared native aliases remain distinct. These selectors always supply a
null end pointer and report no end position. Other parsing forms and
native floating families remain outside this slice.

The grouped stdlib controls use 31 inputs covering empty, whitespace,
invalid, ordinary and trailing input, signed zeros, hexadecimal precision
boundaries, subnormal and finite limits, infinities, signed NaNs with
payloads, and both signs of overflow/underflow. Each full run compares 496
actual/reference pairs across both widths, four native rounding modes and
clear/pre-seeded sticky flags. Independent volatile call targets invoke the
same native parser with a null end pointer; result bytes, errno, exception
flags and rounding are observed without a builtin-float conversion or an
end-position assertion. A private thread-locale/environment owner checks
restoration after forced setup failure, normal completion and early return.
Separate controls retain embedded-NUL rejection and exact nominal result
types, and observe parsed values forwarded into both neighbor directions.

The selected arm64/amd64 glibc 2.41 SDK headers expose both parsers in the
GNU extensions profile in C11/C17/C23. The other existing feature profiles
hide these native declarations: trusted Wove checks succeed, and Clang owns
the original missing-name diagnostics at native compilation. Darwin
selectors retain Wove source diagnostics. SDK compilation and native Linux
numeric/fenv runtime evidence are recorded separately.

[GNU native floating parsing](https://snapshots.sourceware.org/glibc/trunk/latest/manual/html_node/Parsing-of-Floats.html).

## Bundled math coverage

Both compiler inventories load the checked-in `<math.h>` provider. The
installed fixture exercises these forms through the system header and
library with Clang builtins disabled.

| Contract | Exercised declarations |
| --- | --- |
| Built-in `f32` and `f64` parameters and results | `cos`, `sin`, `sqrt`, `cosf`, `hypot`, and `fma` |
| Writable scalar references | `frexp` and `remquo` with `i32` outputs, and `modff` with an `f32` output |
| Shared scalar references | `getpayload`, `getpayloadf`, and `getpayloadl` borrow pointers to `const double`, `const float`, and `const long double`, respectively. The installed fixtures compare their results with direct C on a quiet NaN and a finite value. |
| Total ordering | `totalorder`, `totalorderf`, `totalorderl`, and the corresponding `totalordermag` forms use const pointers to the exact `double`, `float`, and native `long double` types. The authored signatures require these pointer operands; Clang diagnoses incompatible older by-value declarations when compiling an actual call. Fixtures compare signed zero, finite values, infinities, and quiet NaNs with direct C in both bridge origins. |
| Native integer and fixed C-string contracts | `llround` returns a native `long long`, and `nan` converts a shared byte view |
| Macro calls and header values | `fpclassify`, `isfinite`, `FP_NAN`, `HUGE_VAL`, and `M_PI_2` |
| Target selection | The Linux/macOS POSIX group exposes `j0`. Graph fixtures reject Darwin `__sinpi` under Linux and Linux `drem` under macOS at the requesting name. |

On glibc 2.41, the payload and ordering functions have the expected
pointer prototypes in C11, C17, and C23 with `_GNU_SOURCE`,
`__STDC_WANT_IEC_60559_EXT__`, or `__STDC_WANT_IEC_60559_BFP_EXT__`.
The audited ISO, POSIX, X/Open, and `_DEFAULT_SOURCE` profiles hide all
nine declarations. The macOS 27.2 SDK hides them in all audited profiles.

Glibc changed the ordering families from by-value arguments to const pointers
in version 2.31. The provider authors the current pointer signatures. Wove
checks calls, types and borrows against those trusted declarations; it does
not audit the C prototypes in `check`. Clang owns incompatibilities
when the emitted native calls are compiled. Optional/prototype annotations
do not replace that native compilation boundary.
[Glibc 2.31 release notes](https://sourceware.org/legacy-ml/libc-announce/2020/msg00001.html)

A macOS header audit built and linked wrappers for 151 existing function
declarations. The four Darwin `__sincos`, `__sincosf`, `__sincospi`, and
`__sincospif` declarations state a native `void` result and two exclusive
writable outputs. Installed bundled and project fixtures compare both
outputs with direct SDK calls, including signed zeros, finite fractions,
infinities and quiet NaNs. Wove rejects overlapping mutable outputs and
shared output loans against the authored signatures. The retained x86-64
SDK deployment observations distinguish the ordinary and pi forms at
macOS 10.8/10.9; actual native compilation owns the selected SDK's
availability and prototype diagnostics.

### Native Float32 and Float64 neighbors

The GNU/Linux provider exposes canonical `Float32`/`_Float32` and
`Float64`/`_Float64` with `nextupf32`, `nextdownf32`, `nextupf64` and
`nextdownf64` (#1478). These are native-value interfaces, following the
existing `LongDouble` pattern: values produced by native bridges or records
retain their identities through locals, selectively renamed imports, Wove
helper parameters/results and native calls. Builtin `f32`/`f64` values and
separately declared aliases are distinct; this slice supplies no implicit
conversion or constructor.

The grouped math controls seed 30 native bit patterns per width: both zeros,
subnormals, normal-boundary and finite-limit neighbors, ordinary values,
infinities, and signed quiet/signaling NaNs. They capture result bits, errno,
exception flags and rounding immediately, then compare with independent
volatile native call targets for the same operation. Four native rounding
modes and clear/pre-seeded sticky flags are covered without substituting
`nextafter` error behavior. A private environment owner checks exact-once
restoration and original errno after forced setup failure, normal completion
and early return. The optimized cases retain strict floating-environment
semantics with builtins disabled and address/undefined sanitizers.

The selected glibc 2.41 headers expose the four functions in the existing
GNU extensions profile in C11/C17/C23 on arm64 and amd64. The six other math
profiles hide those function declarations: Wove checks the authored calls,
and Clang reports the original missing names at native compilation. Darwin
selections retain Wove source diagnostics. SDK compilation and actual native
runtime evidence remain separate. The remaining decimal and `_FloatN`/
`_FloatNx` families are outside this bounded four-operation slice.

[GNU floating bit operations](https://snapshots.sourceware.org/glibc/trunk/latest/manual/html_node/FP-Bit-Twiddling.html),
[GNU native floating families](https://sourceware.org/glibc/manual/latest/html_node/Mathematics.html).

### Native Float32x values

The GNU/Linux `Float32x` alias authors the exact `_Float32x` identity for
`nextupf32x`, `nextdownf32x` and the value-only `strtof32x_value` selector
(#1486). The stdlib bridge selects this canonical math type privately.
Parsed values retain that identity through locals, renamed imports and
ordinary Wove helper parameters/results before reaching either neighbor
operation. Builtin `f64`, canonical `Float64` and separately declared native
aliases remain distinct even on a target where representations match.
No builtin conversion, positional parser form or additional floating family
is supplied by this slice.

The existing grouped math recipe is instantiated with actual `_Float32x`
objects and independent volatile `nextupf32x`/`nextdownf32x` call targets.
On the exercised targets it seeds 30 native patterns covering signed zeros,
subnormals, representable boundaries, finite limits, infinities and signed
quiet/signaling NaNs. Each full run compares 480 actual/reference result
and input-bit pairs with immediately captured errno, exception flags and
rounding; early runs check the first two. A private environment owner checks
restoration after partial setup failure, normal completion and early return.
It uses the actual neighbor operations rather than `nextafter` semantics.

The grouped stdlib recipe is separately instantiated with the actual
`strtof32x` no-end call. Its 31 inputs and four rounding modes with clear or
pre-seeded sticky flags give 248 actual/reference comparisons per full run.
Native bytes and errno/fenv are observed without converting to `Float64`.
Parsed values also flow to both neighbor directions, and a private thread
locale plus floating environment are restored on forced setup failure and
normal/early owner exits. Embedded-NUL, exact nominal type, fixed-end-slot
and private stdlib type-selection controls remain explicit.

The selected arm64/amd64 glibc 2.41 headers expose all three functions in
the existing GNU extensions profile across C11/C17/C23. Other existing
profiles keep trusted Wove checks separate from the original native missing
declarations. Both provider origins reuse existing grouped contexts and
optimized sanitizer configurations. SDK compilation and actual native Linux
numeric/fenv/runtime evidence are recorded separately. `_Float64x`,
`_Float128`, decimal types and end-position variants remain outside this
scope; the broader native-family work stays open in #318.

[GNU native floating families](https://snapshots.sourceware.org/glibc/trunk/latest/manual/html_node/Mathematics.html),
[GNU value parsing](https://snapshots.sourceware.org/glibc/trunk/latest/manual/html_node/Parsing-of-Floats.html).

### Native Float64x values

The GNU/Linux `Float64x` alias preserves `_Float64x` for `nextupf64x`,
`nextdownf64x` and value-only `strtof64x_value` (#1489). The stdlib bridge
selects the canonical math type privately. Checked C-string input and a
fixed native `char **` null preserve the existing no-end-position contract.
Ordinary Wove locals, renamed imports and helper parameters/results retain
this exact identity. Builtin `f64`, `Float64`, `Float32x`, `LongDouble` and
separately declared `_Float64x` aliases remain distinct.

Recorded Clang/glibc facts for the exercised SDKs give 16-byte objects and
16-byte alignment on both architectures. Arm64 uses binary128 semantics
with 113-bit precision; amd64 uses x87 extended semantics with 64-bit
precision and 80 meaningful bits. The amd64 ABI's six trailing padding
bytes are indeterminate and excluded from every semantic comparison.
Clang's canonical C spelling is `long double` on both targets; this native
fact does not equate any Wove aliases. Native compilation and actual
runtime observations remain separately attributed.

A shared test-only representation helper seeds 30 native patterns for each
actual format: signed zeros, subnormals, normal and finite-limit neighbors,
infinities and signed quiet/signaling NaNs. It compares meaningful bits,
native classification and sign, and proves that differing amd64 padding is
ignored while a semantic change is detected. The grouped math recipe checks
480 actual/reference result/input comparisons per full run, using the same
native neighbor operation through independent volatile call targets.

The grouped stdlib recipe compares 248 native parser results/status pairs
from 31 inputs across four rounding modes and clear/pre-seeded sticky flags.
The inputs exercise both formats' precision, subnormal and finite boundaries,
as well as ordinary, empty, trailing, infinity, NaN and range cases. Result
comparison excludes padding and observes each target's actual errno/fenv
behavior without assuming equal precision or exception behavior. Parsed
values also flow to both neighbor directions. Owned environment and private
thread-locale cleanup, embedded-NUL rejection, nominal type diagnostics,
private type selection and native profile errors retain both provider origins.

Existing math/stdlib scheduling and optimized sanitizer configurations are
reused. SDK syntax/object compilation remains separate from actual native
Linux runtime evidence. `_Float128` APIs, decimal families, positional
parsers and compiler/type/runtime expansion remain outside this slice;
#318 stays open.

[Arm AAPCS64](https://github.com/ARM-software/abi-aa/blob/main/aapcs64/aapcs64.rst),
[AMD64 psABI](https://gitlab.com/x86-psABIs/x86-64-ABI/-/blob/master/x86-64-ABI/low-level-sys-info.tex).

### Native Float128 values

The GNU/Linux `Float128` alias preserves `_Float128` for `nextupf128`,
`nextdownf128` and value-only `strtof128_value` (#1510). The stdlib bridge
selects the canonical math type privately. Checked C-string input and a
fixed native `char **` null retain the no-end-position contract. Renamed
imports, ordinary locals and Wove helper parameters/results preserve this
identity. Builtin `f128` and `f64`, `Float64`, `Float32x`, `Float64x`,
`LongDouble` and independently declared `_Float128` aliases remain distinct.

Recorded Clang/glibc facts for the assessed arm64 and amd64 SDKs give
16-byte objects, 16-byte alignment and radix two. Clang's canonical C type
is `long double` on arm64 and `__float128` on amd64. These are native facts,
never Wove type equivalence. The test-only binary128 seed data is shared
with the corresponding Float64x format, while the actual native types and
comparison policies remain separate. Float128 compares all sixteen semantic
bytes; the amd64 Float64x helper still excludes its six padding bytes.

The grouped math recipe seeds thirty signed patterns covering zeros,
subnormals, representable boundaries, finite limits, infinities and quiet
and signaling NaNs. It checks 480 result/input pairs per full run against
independent volatile calls to the same native neighbor operation, with
immediate errno, exception and rounding observations. The grouped stdlib
recipe checks 248 native parse results/status pairs from 31 inputs across
four rounding modes and clear/pre-seeded sticky flags, then forwards parsed
values to both neighbors. Both recipes retain owned environment restoration
on setup failure, normal completion and early return. The parser also
restores its private thread locale. Embedded-NUL, fixed-end-slot, nominal
identity and private type-selection controls use both provider origins.

The assessed glibc 2.41 headers expose all three functions only in the
existing GNU extensions profile across C11/C17/C23 on both architectures.
The other six profiles retain original native missing-declaration errors
separately from trusted Wove checks. Darwin selection remains unavailable.
Existing math/stdlib scheduling and optimized sanitizer flags are reused;
SDK syntax/object compilation is separate from actual native Linux runtime
evidence. Float16, Float128x, decimal families, positional parsers and
compiler/type/runtime expansion remain outside this slice. #318 stays open.

[GNU native neighbors](https://sourceware.org/glibc/manual/2.41/html_node/FP-Bit-Twiddling.html),
[GNU value parsing](https://sourceware.org/glibc/manual/2.41/html_node/Parsing-of-Floats.html).

### Native long-double members

The installed fixtures exercise bundled and equivalent project bridges with
builtins disabled in C11, C17, and C23. Inputs include both signed zeros,
finite fractions, values separated from one by `LDBL_EPSILON`, the smallest
normal and subnormal values, native extrema, infinities, and a quiet NaN.
The oracle produces `long double` values directly. No Wove built-in floating
width stands in for the native type. Each received value is checked against
its original corpus index before reuse, so narrowing cannot redefine the
oracle's expected input.

| Members | Verified contract |
| --- | --- |
| `HUGE_VALL` | Exact native `long double` expression, positive infinity and sign. |
| `fpclassifyl`, `isfinitel`, `isinfl`, `isnanl`, `isnormall`, `signbitl` | Native classification and normalized boolean macro results. |
| `isgreaterl`, `isgreaterequall`, `islessl`, `islessequall`, `islessgreaterl`, `isunorderedl` | Every pair of the native test values, including unordered NaN comparisons. |
| `iscanonicall`, `issignalingl`, `issubnormall`, `iszerol`, `iseqsigl` | Optional native macro expansion, comparison with direct C, and unavailable selection at the original import. |
| `frexpl`, `modfl`, `remquol` | Exact native returns and each writable result. The oracle ignores outputs unspecified for exceptional inputs. |
| `canonicalizel` | Native status and canonical output through distinct shared input and exclusive output loans. |
| `setpayloadl`, `setpayloadsigl` | Native status for valid and rejected payloads, and successful quiet/signaling output retained in caller-owned memory. The existing payload fixture checks the result with `getpayloadl` and, when exposed, `issignaling`. |
| `lgammal_r`, `sincosl` | Exact native return and sign output away from poles, or both sine/cosine outputs. |

The existing payload and total-order suites remain the controls for their
shared-pointer contracts. `tests/stage-2/cli/native/math/payload/control.c`
runs the same payload oracle without Wove, so emulator behavior can be
checked independently of generated code.

All writable outputs require mutable loans. Fixtures reject shared output
loans, overlapping `sincosl` outputs, and a canonicalization input that
aliases its mutable output. Optional functions use the same `c-ext-optional`
and `c-ext-prototype` contracts as the equivalent project declarations.

The header audit spans seven profiles in each C mode on the macOS 27.2 SDK
and glibc 2.41. Darwin arm64 has an 8-byte, 53-bit-mantissa `long double`.
Darwin x86-64 and glibc x86-64 use 16-byte storage with a 64-bit mantissa.
Glibc arm64 uses 16-byte storage with a 113-bit mantissa. Cross-target
compilation checks exact prototypes and generated calls. It does not count
as execution on those targets.

The audited Darwin SDK omits all five optional classification macros and
all five optional output functions above in every tested profile. In glibc
C11/C17, the GNU and `__STDC_WANT_IEC_60559_BFP_EXT__` profiles expose the
five macros and `canonicalizel`. C23 exposes those members in all seven
profiles. The GNU profile exposes `sincosl`, and GNU/default-source expose
`lgammal_r`. GNU, `__STDC_WANT_IEC_60559_EXT__`, and
`__STDC_WANT_IEC_60559_BFP_EXT__` expose the payload setters. The pure IEC
and BFP fixture profiles clear implicit GNU/default feature definitions.

Native `FloatEval` and `DoubleEval` typedefs use the same Clang-derived
scalar classification as project bridges. Their separate fixtures cover
typedef chains, selected evaluation modes, qualifiers, locals, results,
and writable outputs. Remaining math work is confined to these contracts:

- The separate `__STDC_VERSION_MATH_H__` markers need feature-macro checks.
- The archived Darwin half declarations need the `math_darwin_half`
  selection and minimum-deployment check before probing individual
  optional symbols. Core `f16` already has a target admission check.

## Native IPv4 and IPv6 values

`netinet/in.h.wove` exposes complete `IPv4` and opaque `IPv6` native records,
not byte slices with assumed sizes. IPv4's `s_addr` retains canonical native
`InAddr`; IPv6 union/byte fields and initializer expressions remain unexposed.
The readonly `in6addr_any` and `in6addr_loopback` bindings read the real libc
objects under that same canonical opaque `IPv6` type. Copies keep the complete
native value; shared call loans point at the original object. Writable globals,
retained references and `IN6ADDR_*` initializer macros remain unexposed. The
generic native-record `let` contract applies identically to user bridges.
The native IPv6 predicate family borrows these complete values and preserves
the header's integer results. `sys/socket.h.wove` supplies canonical `SockLen`.

`arpa/inet.h.wove` adds the full native `inet_aton`, `inet_network` and
`inet_makeaddr` signatures. The classful operations retain their legacy C
semantics and are not substitutes for modern text conversion. The typed
`inet_pton4`/`inet_pton6` and `inet_ntop4`/`inet_ntop6` bindings use existing
fixed native `AF_INET`/`AF_INET6` operands and preserve the original C names
with `c-name`. Both supported address families have exact complete record
storage; callers cannot mismatch a family and the size of its address.
This does not publish an arbitrary-family void-buffer API.

Parsing preserves native status and errno; invalid text does not produce a
readable new address. Formatting accepts a nonnull live mutable native `Char`
view with `SockLen` capacity and copies a successful terminated result into an
owned byte array before the buffer loan ends. Native short-buffer failure
remains absent with errno, and ordinary array bounds, type and loan checks
apply equally to project and bundled declarations. No compiler or seed
extension, native-layout guess, C wrapper or preflight header audit is used.

`inet_ntoa`, `inet_lnaof` and `inet_netof` now use the generic plain native
record value-parameter contract. The exact canonical `IPv4` C value is captured
once and passed unchanged under Clang's aggregate ABI; native owner and loan
rules are not widened. `inet_ntoa` copies the static text before later calls
can reuse it, while `inet_lnaof` and `inet_netof` preserve their legacy classful
host-order results. No pointer substitution or layout reconstruction is used.

[Native parse contract](https://man7.org/linux/man-pages/man3/inet_pton.3.html) ·
[Native format contract](https://man7.org/linux/man-pages/man3/inet_ntop.3.html) ·
[GNU address functions](https://sourceware.org/glibc/manual/latest/html_node/Host-Address-Functions.html)

## Plain native record value parameters

Authored project and bundled bridge parameters may now directly name a complete,
non-owning native record. Their existing canonical record definition supplies
the C spelling, and ordinary captured values supply native call arguments.
Clang handles the aggregate ABI. The reader permits records only in the native
parameter position; native record globals remain outside this extension.
Records cannot serve as integer extent operands. Existing pointer-owner consume
modes, storage owners, owned fields, caller-backed views and loan conflicts keep
their independent checks. The matching IPv4 legacy functions use this same rule.

## Additional native header coverage

| Header | Bundled declarations and verified profiles |
| --- | --- |
| `<utime.h>` | `utime` takes a checked path and a shared `struct utimbuf` or explicit null. Its fields use the defining `Time` alias from `<time.h>`, which also supplies the typedef in glibc profiles where `<utime.h>` omits it. The installed fixture checks explicit timestamps, current-time updates and an absent file on Darwin and glibc. |
| `<ulimit.h>` | `ulimit_getfsize` and `ulimit_setfsize` use the public fixed commands. The setter passes the exact C `long` tail and the getter has no tail. The fixtures compare the process-local file-size limit with `getrlimit` on Darwin and glibc. glibc's double-underscore command enumerators are private. |
| `<byteswap.h>` | The Linux provider exposes `bswap_16`, `bswap_32` and `bswap_64`. The 64-bit declaration uses the defining `UInt64` alias from `<stdint.h>`. The installed fixtures verify all three widths against the glibc macros. The audited Darwin SDK has no `<byteswap.h>`. |
| `<sys/ipc.h>` | `ftok` keeps the native `key_t` result, including the failure sentinel. `Permissions` exposes the public fields of `struct ipc_perm`. The native fixture verifies the fields, portable constants, and real file key on Darwin and glibc. Darwin's `IPC_R`, `IPC_W` and `IPC_M` and glibc's `IPC_INFO` are selection-checked extensions. The sequence, stored key and padding fields are reserved. |
| `<monetary.h>` | `strfmon` and optional `strfmon_l` use a checked byte capacity and a scalar variadic tail. The fixture compares the native count and formatted bytes and checks short capacity. `strfmon_l` lends a present locale from `<locale.h>`. glibc exposes it in the POSIX.1-2008, X/Open 700 and GNU profiles. On Darwin, the fixture enables the SDK's extended locale declarations. Strict profiles without the declaration report the original selection span. |
| `<endian.h>` | Bundled on Linux. `BIG_ENDIAN`, `LITTLE_ENDIAN`, `BYTE_ORDER`, and the glibc extension `PDP_ENDIAN` are optional C integer macros. All twelve host/big/little conversions use the defining `UInt16`, `UInt32`, and `UInt64` types from `<stdint.h>` and the checked optional macro contract. Glibc 2.41 supplies these macros on aarch64 and x86-64 in the GNU and default-source profiles and unrestricted GNU dialects. Strict ISO, POSIX.1-2008, POSIX.1-2024, and X/Open profiles hide them in the tested C11, C17, and C23 modes. The installed fixture compares every member with direct C and verifies unavailable constants and calls at their selectors. The macOS 27.2 SDK has no top-level `<endian.h>`. [LLVM libc checklist](https://libc.llvm.org/headers/endian.html) |

## Bundled `<libgen.h>` pathname components

`basename` and `dirname` use the existing mutable `c-ext-cstr` input and
owned `c-ext-snapshot cstr` result. The bridge copies native input mutations
back and snapshots returned text before either caller or libc storage can be
reused. The optional owner preserves native absence; native `errno` remains
observable. An empty live view follows the native empty-path rule. A raw null
input is not accepted. Callers remain responsible for any native concurrency
requirements; an owned result does not make the underlying call thread-safe.

The header's POSIX `basename` contract is selected, including under GNU feature
flags. This is separate from the GNU `<string.h>` spelling. The fixture compares
both members' results and complete input mutations with direct C under identical
flags, including trailing/repeated slashes, the implementation-defined double
slash, UTF-8 and long paths. Owned results survive input reuse, later native calls
and input scope exit. Bundled and project declarations share type, null and
named-loan controls. C11/C17/C23 profile coverage uses the normal installed
compiler, with a separate O3 ASan/UBSan case. Native execution is local Darwin;
Linux execution belongs to the existing header CI group.

Nonstandard caller-output variants and nullable raw inputs remain outside this
mutable-text slice; each needs its own output extent or nullable conversion
contract and behavior cases. No native returned pointer escapes into Wove.
[LLVM libgen checklist](https://libc.llvm.org/headers/libgen.html) ·
[Native pathname-component semantics](https://man7.org/linux/man-pages/man3/dirname.3.html)

## Scalar wide-character interfaces

The initial `<wctype.h>` slice exposes twelve classifiers (`iswalnum`,
`iswalpha`, `iswblank`, `iswcntrl`, `iswdigit`, `iswgraph`, `iswlower`,
`iswprint`, `iswpunct`, `iswspace`, `iswupper` and `iswxdigit`) and
`towlower`/`towupper`. The `<wchar.h>` slice exposes `btowc`/`wctob`,
the eight scalar stream operations, four bounded queries and five
terminated-input scalar queries listed below.
Both use the canonical `Wint` native `wint_t` alias and typed `WEOF` from
`<wctype.h>`. Classifiers preserve the native C `int`, including nonzero
values other than one. No wide string representation is implied.

The public input contract requires a value representable as `wchar_t` or
`WEOF`. Operations follow `LC_CTYPE`; byte conversion uses the initial
shift state and retains no caller buffer or state object. See
[C23 sections 7.31 and 7.32](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf),
the [GNU conversion contract](https://sourceware.org/glibc/manual/latest/html_node/Converting-a-Character.html)
and the [LLVM wctype](https://libc.llvm.org/headers/wctype.html)/
[wchar](https://libc.llvm.org/headers/wchar.html) checklists.

The preparatory ABI audit found all sixteen prototypes and the typed
`WEOF` in 96 combinations of Apple Clang 21/LLVM Clang 22, macOS SDK 27.2/
glibc 2.41, arm64/x86-64, C11/C17/C23 and the four header feature profiles.
`wint_t` is signed `int` on Darwin and unsigned `int` on both glibc targets,
always four bytes. The native typedef preserves this difference. The
remaining descriptor, wide-string, state and varargs interfaces
are deliberately outside this slice; their concrete contracts remain
listed below and in each provider. Neither header has full coverage.

### Display widths and Darwin scalar categories

`wcwidth` and `wcswidth` (#1563) use the existing canonical `WChar` and
`Size` identities and preserve native signed `int` results. A NUL character
has width zero; a nonprinting character produces negative one. Widths depend
on `LC_CTYPE` and are compared with the native implementation rather than a
common Unicode width table. `wcswidth` borrows a counted initialized native
wide-character view through `c-ext-array`, stopping at the first NUL or
nonprinting value. The entire requested prefix must fit even when scanning
stops earlier. A zero count uses valid backing in the fixtures; this does
not invent a native allowance for a null pointer. There is no retained
pointer, mutable output, terminator staging or returned alias.

The seven Darwin scalar additions are `iswascii`, `iswhexnumber`,
`iswideogram`, `iswnumber`, `iswphonogram`, `iswrune` and `iswspecial`.
They take canonical `Wint`, accept WEOF or a wide character valid under the
current locale and retain the original zero/nonzero native integer mask.
They do not construct classification/translation descriptors. The selected
locale must remain stable through each scalar call.

The assessed macOS SDK exposes both width functions and all seven predicates
on both architectures in C11/C17/C23 under the four original profiles.
The two glibc SDK targets expose the widths under X/Open/GNU settings and
omit them in ISO/POSIX-only contexts; the Darwin predicates are absent.
Declaration-only Wove checks trust the authored optional width declarations;
Clang handles actual native uses under the effective flags. No new feature
override or bridge-verification mechanism is introduced.

The existing wchar-buffer and wctype groups share one native private-locale
oracle. It owns C/UTF-8 locales, preserves errno and the prior locale binding,
and checks partial setup, normal and early cleanup. Independent native calls
compare scalar widths, full bounded input reconstructed separately, NUL
stopping, nonprinting failures and exact category masks. Actual read-only
input remains unchanged. Nominal element/count/result types, later-write
loans and native-width extent guards remain explicit controls. Bundled and
equivalent project declarations use the same canonical identities and
ordinary plain/optimized sanitizer recipes. SDK object and host evidence
remain distinct from supported Linux runtime execution.

[Native width contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/wcswidth.3.html),
[Darwin scalar categories and input domain](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/iswalnum.3.html).

### Native C thread identity queries

The GNU/Linux `<threads.h>` provider adds `Thrd` for exact native `thrd_t`,
`thrd_current` and `thrd_equal` (#1563). This uses existing native value-alias
lowering, not a builtin integer replacement or a new compiler type. IDs pass
through ordinary Wove helpers; equality calls the actual native operation
and preserves its signed zero/nonzero result. Native ID queries retain no
caller storage and create, destroy, join or detach no thread.

Use valid native identifiers for the intended threads. A copied ID confers
no ownership or lifetime extension. An identifier may be reused after its
original thread has exited and has either been detached or joined. The
scoped test oracle owns a separate C peer and keeps it alive through all
comparisons, then stops and joins it before freeing its backing. Mutex-only
failure, live-peer partial failure, normal and early returns all preserve
errno and verify exactly-once peer joins and storage cleanup. This adds no
Wove callback-retention, thread-management, TSS or synchronization contract.

Both pinned glibc architectures expose these queries in every original
profile under C11/C17/C23. Their `thrd_t` native representation is
`__thrd_t`/`unsigned long`, observed as a required native type fact rather
than a bridge compatibility proof. The Darwin SDK lacks `<threads.h>`.
Native SDK objects do not establish Linux link/runtime coverage; the
ordinary grouped thread recipes supply that evidence after integration.

[C thread identity API](https://sourceware.org/glibc/manual/2.41/html_node/ISO-C-Thread-Management.html),
[C11 thread IDs and reuse, §7.26.5](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf#page=401).

### Whole-string multibyte conversions

`<stdlib.h>` exposes `mbstowcs` and `wcstombs` through existing typed-array
bounds and authored nullable-output contracts. They reuse canonical `WChar`
and `Size` from `<stddef.h>` and `Char` from `<stdio.h>`. `mbstowcs` checks a
shared byte string and counts destination elements; `wcstombs` stages a typed
wide terminator and counts destination bytes. The caller owns output storage.
Both preserve raw native `Size` results, error sentinels and `errno`; output
truncation does not promise a terminating zero or an owned snapshot.

POSIX NULL output sizing ignores the supplied capacity and stores nothing.
Present views still receive the ordinary pre-call capacity and permission
checks. Callers coordinate `LC_CTYPE` changes; these whole-string interfaces
start in the initial conversion state without changing the separate legacy
single-character conversion states. This does not add restartable state,
source cursor, reset API, conditional-null or returned-alias contracts.
[POSIX mbstowcs](https://man7.org/linux/man-pages/man3/mbstowcs.3p.html) and
[wcstombs](https://man7.org/linux/man-pages/man3/wcstombs.3p.html).

The installed bundled/project fixture uses only explicit Darwin C17 POSIX
recipes, with ASan/UBSan, exact/truncated outputs, original native results and
errno, NULL/non-NULL zero capacities, bounds/termination failures and nominal
permission/type rejections. It restores an owned locale snapshot and errno
on normal/early cleanup. Darwin C-locale byte 0xff succeeds natively; the
invalid-byte error is tested separately in an available owned UTF-8 locale.
This native evidence does not establish other targets' runtime support or
an ISO-C-wide NULL sizing guarantee.

### Wide stream scalar operations

The reverse LLVM header inventory found these eight declarations ready for
the existing scalar and borrowed-stream ABI. They reuse `File` from
`<stdio.h>`, `WChar` (`wchar_t`) from `<stddef.h>` and `Wint` (`wint_t`)
from `<wctype.h>`. No new bridge pragma or bundled-header special case is
involved. In particular, `fputwc`, `putwc` and `putwchar` take `WChar`,
not `Wint`: the audited glibc ABI distinguishes their signedness even
though Darwin uses signed `int` for both.

| Member | Native contract and individual fixture evidence |
| --- | --- |
| `fwide` | `int(FILE *, int)`. A fresh stream reports zero; positive mode establishes wide orientation, negative mode cannot reverse it, and `rewind` preserves it. A stream oriented by byte output remains byte-oriented. Only the result's sign is meaningful. |
| `fgetwc` | `wint_t(FILE *)`. Reads the expected character, an embedded NUL, a pushed character and the exact `WEOF` at end of file. |
| `getwc` | `wint_t(FILE *)`. Reads the next character in source order and preserves pushback, `WEOF` and EOF-indicator behavior. |
| `getwchar` | `wint_t(void)`. An isolated process reads its manifest-supplied stdin byte, then `WEOF`, then a character pushed back on stdin. |
| `fputwc` | `wint_t(wchar_t, FILE *)`. Writes characters and NUL to a temporary stream; direct C checks every character. Read-only output returns `WEOF` and sets the stream error indicator. |
| `putwc` | `wint_t(wchar_t, FILE *)`. Writes a second character to the same stream, checked by direct C; read-only output also preserves `WEOF` and the error indicator. |
| `putwchar` | `wint_t(wchar_t)`. The isolated process writes one character to stdout; the manifest compares the exact output byte and the Wove test checks its native result. |
| `ungetwc` | `wint_t(wint_t, FILE *)`. One-character pushback preserves the following data and clears EOF. Passing `WEOF` fails without clearing the EOF indicator. |

These are C95 interfaces and require no OS or C-mode guard in the audited
matrix. Exact prototypes were checked with Apple Clang 21 and LLVM Clang 22,
macOS SDK 27.2 and glibc 2.41 on arm64 and x86-64, in C11/C17/C23 and the
four shared feature profiles (96 configurations). The installed compiler
and equivalent project provider run the same per-member fixture outside
the checkout. The tests also observe descriptor reuse after lexical
cleanup and explicit `fclose`, reject a moved stream and a `Wint` supplied
where `WChar` is required, and retain the missing-handle trap.

The caller must obey C's stream orientation, locale and update-stream
sequencing rules; the bridge does not retain a stream loan or character
storage. The bounded scalar-result slice below uses the original typed
buffer views, and the terminated-input queries stage their own typed zeros.
The fputws binding below uses the same adaptation for stream output.
Remaining wide search/writer interfaces need returned-alias or writable
extent/termination checks. The pointer-returning wmem* calls need
returned-alias validation. Stateful
conversion (`mbr*`, `mbs*`, `wcr*`, `wcsrtombs`) needs `mbstate_t` plus exact
nullable buffer/state rules. Wide formatted I/O needs wide formats,
format-directed outputs and `va_list`; none is implied by scalar stream
support. These omissions remain beside the provider's disabled inventory.

### Terminated wide-string output

`fputws` uses canonical `WChar` and `File` with the existing
`c-ext-terminated-array` input adaptation. The shared view excludes its C
terminator and rejects every zero element, including a caller-supplied
terminal zero. The bridge copies the initialized elements, appends one typed
terminator, keeps that copy and the File loan live through the native call,
and releases the copy after capturing the unmodified C `int` result.
It writes neither the terminator nor an implicit newline. Success is
nonnegative; write or encoding failure returns `EOF`.

The caller supplies an unoriented or wide-oriented stream and obeys native
update-mode sequencing. The fixture checks fresh and explicitly wide
temporary streams, empty owners and fixed arrays, every subrange of a
bookended fixed input, scoped views, and source reuse after the call. Its
independent stack-terminated C oracle compares raw results and every output
character through EOF. It deliberately positions between input and output,
and separately exercises the input-EOF exception. No byte I/O is applied to
the wide streams. A read-only stream gives deterministic write failure;
an installed UTF-8 locale additionally covers non-ASCII output and an
the native handling of a surrogate, including replacement or an encoding
error. Raw returns, output, `errno`, and stream indicators match libc.
Lexical and explicit File cleanup and normal/early-return scratch cleanup
are checked independently. Isolated unbuffered stdout remains empty for
rejected initial, middle and terminal zeros; exact-type, live-loan, moved
File and missing-handle diagnostics remain checked at the original operands.

This C95 declaration needs no additional target or C-mode guard in the
audited Darwin and glibc headers. The bundled and project providers use the
same declaration and contracts. This activation does not enable `fgetws`,
returned aliases, writable wide outputs or retained conversion state.
[C23 stream and fputws rules, §§7.23.2, 7.23.5.3 and 7.31.3.4](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf)

### Explicit-locale scalar operations

The explicit-locale scalar slice adds the twelve `isw*_l` classifiers and
`towlower_l`/`towupper_l` in glibc `<wctype.h>` and Darwin `<xlocale.h>`, plus
Darwin-only `btowc_l`/`wctob_l`. They reuse canonical `Wint`, typed `WEOF` and
the managed `Locale` from `<locale.h>`. A present shared locale loan lasts
through the native call; scalar results keep no loan. Keep the locale live
and unmutated and supply inputs valid for its `LC_CTYPE` category or `WEOF`.
Byte conversions retain the initial-shift-state and EOF rules above. No
null/current-locale or `LC_GLOBAL_LOCALE` owner extension is exposed.

The public Darwin dependencies are `<wctype.h>`, `<wchar.h>` and
`<xlocale.h>`; no private SDK control macro is needed. The audited glibc
2.41 headers expose the fourteen calls under POSIX.1-2008, X/Open 700, GNU
and default-source profiles, and hide them under strict ISO, POSIX.1-2001
and X/Open 600. Those glibc headers supply neither `btowc_l` nor `wctob_l`.
Optional selection follows Clang under the effective feature settings.
See [Apple locale classifiers](https://github.com/apple-oss-distributions/Libc/blob/main/locale/iswalnum_l.3),
[Apple byte conversion](https://github.com/apple-oss-distributions/Libc/blob/main/locale/FreeBSD/btowc.3),
[public xlocale](https://github.com/apple-oss-distributions/Libc/blob/main/locale/xlocale.3)
and [glibc implementations](https://github.com/bminor/glibc/blob/glibc-2.41/wctype/wcfuncs_l.c).
Descriptor variants and the other wide-header families remain open.

`wctype_t` must be screened separately from `wctrans_t`. In the focused
C17 arm64 checks below, it is an unsigned integer on both SDKs, while
`wctrans_t` is an integer on Darwin and a pointer on glibc. Integer ABI
support does not prove a descriptor is independent of locale storage:
glibc's [`wctype_l` implementation](https://github.com/bminor/glibc/blob/glibc-2.41/wctype/wctype_l.c)
returns a locale table address cast to `wctype_t`. The
[descriptor contract](https://man7.org/linux/man-pages/man3/wctype.3p.html)
also restricts use by `LC_CTYPE`; changing the current category can
invalidate an ordinary `wctype` descriptor. A locale loan during the
producer call alone does not retain that association in the returned
integer. That historical screen predates the generic borrowed-descriptor result and
paired-owner contracts. The explicit-locale Class and Transform sections below record their
bounded activation; global-locale invalidation stays separate.

### Bounded wide-buffer scalar operations

Four additional `<wchar.h>` calls use the existing `c-ext-array` contract with
canonical `WChar` and `Size` from `<stddef.h>`. Counts are `size_t` element
counts, not byte counts. The bridge checks the full requested prefix of
every argument before calling C, even when an earlier NUL would let the
native function stop reading sooner. Native counts above the Wove view
limit are rejected before narrowing. Shared prefixes may overlap.

| Member | Native contract and individual evidence |
| --- | --- |
| `wmemcmp` | `int(const wchar_t *, const wchar_t *, size_t)`. Compares all requested elements, including NUL and values that are not characters. Tests compare exact libc results and numeric wide-element ordering, signed extrema, overlapping/shared ranges, whole fixed arrays and owner-backed views. |
| `wcsncmp` | The same pointer/count/result types. Stops at NUL or the first difference within the requested prefix. Tests distinguish it from `wmemcmp` with a difference after NUL and preserve exact libc comparison results. |
| `wcsnlen` | `size_t(const wchar_t *, size_t)`. Returns the first NUL index or the count for a nonterminated prefix. Tests cover every prefix of terminated and nonterminated data, high character values and boundary/empty ranges. |
| `wcsncasecmp` | The comparison signature above, using the native `LC_CTYPE` policy. Tests cover mixed-case ASCII, a difference after the first wide element, NUL stopping and the exact libc result. |

Apple Clang 21 and LLVM Clang 22 checked each prototype on macOS SDK 27.2
and glibc 2.41, arm64 and x86-64, in C11/C17/C23 and all four shared feature
profiles (384 member/configuration checks). `wmemcmp` and `wcsncmp` are
visible in all 96 contexts. The audited Darwin headers expose `wcsnlen`
and `wcsncasecmp` in every profile; glibc exposes them under POSIX.1-2008,
X/Open 700 and GNU settings and hides them in strict ISO profiles. Both use
ordinary `c-ext-optional`, preserving unavailable-selector diagnostics under
the actual selected Clang settings.

The installed bundled and project-provider fixtures use the same native
oracle. All four calls cover once-only source-order evaluation and owner
reuse after a call. Bounds failures preserve the original argument span,
including a short second input, an oversized native count and an early NUL
inside an otherwise insufficient view. Exact-element and later-argument
write-loan violations are rejected before C. Empty fixed/owned `WChar`
views and their terminal subranges retain aligned non-null typed backing;
the tests check this requirement before any zero-count native call.

These bindings neither allocate a terminated copy nor acquire a native
owner. Ordinary Wove owners still follow lexical and early-return cleanup.
`wmemchr` instead returns a nullable interior pointer; `wmemcpy`, `wmemmove`
and `wmemset` return aliases of a writable destination. Argument `c-ext-array`
checks alone do not describe those result extents or retained parameter
provenance, so those declarations stay disabled pending that generic
bridge contract. Existing `c-ext-terminated-array` already stages shared native
integer inputs for `wcstoimax`/`wcstoumax`; mutable outputs, aliases into
temporary backing, conversion state and locale-bound descriptors remain
separate. [LLVM wchar checklist](https://libc.llvm.org/headers/wchar.html) ·
[GNU length contract](https://sourceware.org/glibc/manual/latest/html_node/String-Length.html) ·
[C23 wide-string contract, §7.31.4](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf)

### Terminated wide-input scalar operations

`wcslen`, `wcscmp`, `wcscoll`, `wcsspn` and `wcscspn` use the existing
`c-ext-terminated-array` argument contract and the same canonical `WChar` and
`Size` identities. A Wove input view excludes its native terminator.
Every element must be nonzero: an embedded zero, including an explicit
terminal zero supplied by the caller, traps at that input's original span.
The generic bridge validates the view, copies its elements into aligned
call-scoped storage, appends one typed zero and releases the copy after
capturing the scalar result. Two-input calls prepare and release two
independent copies; shared source views may overlap. No pointer into this
temporary storage is returned or retained.

| Member | Native contract and individual fixture |
| --- | --- |
| `wcslen` | `size_t(const wchar_t *)`. The staged result equals the visible Wove element count, including empty and boundary subranges. |
| `wcscmp` | `int(const wchar_t *, const wchar_t *)`. Native wide-element ordering, equal strings and different prefix lengths; comparison signs are checked against libc on independent stack strings. The binding preserves the raw native `int`. |
| `wcscoll` | The same comparison prototype, interpreted under the caller's `LC_COLLATE` setting. Tests use C collation and an installed UTF-8 locale when available, with the real libc oracle under the same locale. |
| `wcsspn` | `size_t(const wchar_t *, const wchar_t *)`. Initial membership counts cover an empty input/set, duplicate set members and a first nonmember after a matching prefix. |
| `wcscspn` | The same size-result prototype. Initial nonmembership counts cover an empty input/set, immediate rejection and a later first rejected element. |

The installed bundled and project-provider fixtures lend original views to
a separate bounded C oracle which makes its own stack terminators. The
Wove calls use unterminated fixed/owned storage, scoped views and overlapping
subranges; equal nonempty inputs require the native comparison to reach
both staged terminators. Every operation checks once-only source-order
evaluation and source reuse after returning. First/second embedded-zero
failures include explicit caller terminators, while exact-element and
later-write loan errors are rejected before C. The ownership ledger covers
normal and early return, including both scratch allocations in two-input
calls. Fatal input rejection follows the runtime's existing trap policy.

These are ordinary ISO wide-string declarations and need no feature-profile
selection pragma. Apple Clang 21 and LLVM Clang 22 checked all five exact
prototypes on macOS SDK 27.2 and glibc 2.41, arm64/x86-64, C11/C17/C23 and
the four shared feature profiles: all 480 member/configuration checks were
available. The checked-in per-member SDK witness and native fixtures use
the selected target and C mode. The primitive is already used by the
`inttypes.h` wide conversions; this batch adds no compiler string type,
copy-back behavior or lifecycle exception.

Search functions (`wcschr`, `wcsrchr`, `wcspbrk`, `wcsstr`) now return ordinary
optional native-element offsets through the generic `c-ext-return-offset`
contract. They retain canonical `stddef.WChar`, native element units and
explicit NULL/base/terminator distinctions without exporting a scratch loan.
Both origins use independent native search oracles across the shared C/profile
matrix and strict sanitized C17/extensions contexts. Byte searches have the
same contract in byte units. Counted memory searches and mutable destination
aliases remain separate; this slice adds no retained pointer transport.
Wide-string writers need writable extent/termination and result checks;
`fgetws` additionally returns a nullable destination alias. `fputws` can
reuse the existing input adaptation but still needs its separate
wide-stream orientation and write-failure fixture audit. Conversion state,
formatted I/O and locale-bound descriptors remain separate contracts.
[C23 wide-string functions, §7.31.4](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3096.pdf).

## Audited fresh `<wordexp.h>` slice

The audit checks both callable prototypes, the three public field types,
record size/alignment/offsets and native flags/statuses across 96 actual SDK
configurations: Apple Clang and LLVM 22, Darwin/glibc on arm64 and x86-64,
C11/C17/C23 and the four shared feature profiles. The audited record occupies
24 bytes with alignment 8 and field offsets 0/8/16. Native values differ:
Darwin has `WRDE_DOOFFS=2` and `WRDE_NOSPACE=4`; glibc has 1 for each.
The provider retains native names instead of encoding those values.

`WordExpansion` owns the native `wordexp_t` storage. Its counted string-vector
view uses `we_wordv`, `we_wordc` and `we_offs`; returned strings retain their
owner loan. The fresh `wordexp` binding fixes its native flags operand to
`WRDE_DOOFFS`. The caller supplies the input and inactive owner, with the
reserved offset initialized by `native:alloc`. This guarantees the documented
offset interpretation without accepting append/reuse flags. Native shell
expansion behavior still applies. The six flag constants and five standard
error statuses retain their header values. The additional `WRDE_NOSYS` is
feature-dependent: glibc exposes its enum under X/Open settings, while the
audited Darwin SDK exposes a macro in all four profiles. It uses an ordinary
native integer constant binding, which accepts either spelling. Selecting it
where the header hides it preserves Clang's original diagnostic. The existing
`c-ext-optional` integer contract checks macro definitions and is unsuitable for
this enum; this slice adds no availability checker. The generic optional-enum
follow-up is tracked separately in #1191.

Exactly status zero and `WRDE_NOSPACE` activate the existing owner under
the generic initializer contract from #1170. Both complete and partial
results support ordinary scope cleanup or an explicit consuming `wordfree`.
Other fresh failures remain inactive. An active destination is rejected
before libc entry. The provider adds no runtime or header-specific checks.
The tests use real libc alongside a deterministic test-only partial-result
mirror; mirror coverage does not claim to force libc allocation failure.

The unrestricted flags signature, append/reuse transitions and additional
fresh combinations remain in documentation-only `disabled` groups. They
need a contract for active allocation replacement/extension, original
offset preservation and outstanding word loans. This is a scoped provider,
not complete header coverage. See #1186, the [GNU calling and cleanup
contract](https://sourceware.org/glibc/manual/2.25/html_node/Calling-Wordexp.html),
[GNU flag contract](https://sourceware.org/glibc/manual/2.27/html_node/Flags-for-Wordexp.html),
[Apple public contract](https://github.com/apple-oss-distributions/Libc/blob/main/gen/FreeBSD/wordexp.3)
and the [licensed POSIX text](https://man7.org/linux/man-pages/man3/wordexp.3p.html).

## Bounded merged-compiler reconciliation

[Issue #1196](https://github.com/wove-lang/wove/issues/1196) rechecks four
inventory families at merged source `9bd3831a342749417c0864f9bdd759d77c0d3535`.
This is documentation evidence, not provider activation. The checked-in
bindings and Wove fixtures are unchanged, including their disabled notes.
The archive counts above still describe the archive.

A fresh seed-built compiler (`wovec 0.0.261130.0355-9bd3831`) ran the small
private project providers outside the checkout on arm64 macOS 27.0.1 with
Apple Clang 21.0.0 and macOS SDK 27.2, in C17 with strict warnings.
Four additional C17 checks used LLVM Clang 22.1.8 with that arm64 SDK and
the existing aarch64 glibc 2.41 sysroot. They covered Darwin deployment
26 versus 15 and glibc GNU versus POSIX.1-2008 visibility. Existing signal
SDK inventory was reused. No full SDK matrix or broad suite was rerun;
the glibc checks compiled headers and did not execute Linux code.

| Family | Current exposure and bounded evidence | Next step |
| --- | --- | --- |
| Nullable `wait3` / `wait4` usage | Both functions are bundled, but their usage slots require a live `ResourceUsage`. A project provider adding `c-ext-nullable usage` reaped real children with null usage, null status, both null, and a present usage loan. Removing the opt-in retained E24 for null usage. | Ready for the opt-in and focused provider fixtures with existing contracts. Keep feature-profile availability checks. |
| Signal scalar aliases | The four aliases above remain unexposed. A project provider selected all four through `c-ext-optional` and compared their values with native C on Darwin. Retained glibc evidence supplies `SIGIO`, `SIGIOT`, and `SIGSYS`, but not `CLD_NOOP`. | Ready for optional scalar declarations and per-member profile/value fixtures. This does not enable signal callbacks, stacks, or union payloads. |
| Ordinary spawn file actions | The extension names remain unexposed. A project provider initialized owned action storage, added Darwin `addchdir`, changed its source byte buffer, and spawned a child in the original directory. Separate `addfchdir` / `addinherit_np` actions worked with the descriptor kept open through spawning. Explicit destruction succeeded; later use retained E39. The C17 header checks accepted glibc `addchdir_np`, `addfchdir_np`, and `addclosefrom_np` in GNU mode and rejected them in the POSIX-only profile. Darwin's unsuffixed chdir calls require deployment 26; the `_np` spellings are deprecated aliases there. | Ready for individual activation and controlled child/cleanup/error fixtures using owned `Actions`, exclusive loans, and checked call-scoped strings. Preserve native descriptor validity through the later spawn and select the actual SDK spelling/deployment. Scheduling and Darwin architecture/port extensions need separate screening. |
| Integer `wctype_t` descriptors | The earlier ABI-only screen admitted a local-locale escape and did not execute it. The later explicit-locale Class slice uses the existing generic descriptor contracts and rejects that escape; Linux and Darwin `wctype_l`/`iswctype_l` are covered below. | Ordinary `wctype`/`iswctype` still need global LC_CTYPE invalidation. Darwin and user bridges import the canonical Class using the generic resolution landed in #1803. The original positive ABI test was not lifecycle proof. |
| `wctrans_t` descriptors | Canonical explicit-locale Transform preserves exact native `wctrans_t` through the generic borrowed-descriptor contract. The earlier focused headers reported C `int` on Darwin and `const int32_t *` on glibc; neither becomes a builtin surrogate. | Ambient `wctrans`/`towctrans` still need LC_CTYPE invalidation. Wide buffers/stateful conversion remain separate. |

The ready activation list after the source migration is therefore nullable
wait usage, the four signal aliases, and the ordinary spawn actions in
profiles that expose them. The two descriptor families retain the concrete
type/lifetime requirements above. No new library-specific compiler checks
are proposed.

The spawn lifetime evidence includes the native implementations:
[glibc chdir copies the path](https://github.com/bminor/glibc/blob/glibc-2.41/posix/spawn_faction_addchdir.c),
[glibc fchdir stores the descriptor](https://github.com/bminor/glibc/blob/glibc-2.41/posix/spawn_faction_addfchdir.c),
[glibc closefrom stores the lower bound](https://github.com/bminor/glibc/blob/glibc-2.41/posix/spawn_faction_addclosefrom.c),
and [Darwin copies the path and records descriptor actions](https://github.com/apple-oss-distributions/xnu/blob/main/libsyscall/wrappers/spawn/posix_spawn.c).
Call-scoped path conversion fits these copies. Descriptor actions still
refer to native descriptors when the child is spawned; the probe kept
them valid for that interval. These observations do not establish contracts
for retained exception-port configurations or native output arrays.

The subsequent [activation batch #1239](https://github.com/wove-lang/wove/issues/1239)
uses these existing contracts. The provider is now `spawn.h.wove`, with its
embedded, disk-loaded, and graph-fixture paths updated together. It exposes
the exact optional `addchdir`, `addfchdir`, `addchdir_np`, `addfchdir_np`,
`addclosefrom_np`, and `addinherit_np` native names. The unsuffixed Darwin
directory actions require macOS 26; the older `_np` directory aliases are
deprecated there. Explicit deprecated-alias tests select Clang's ordinary
warning control. The selected header still decides feature visibility, and
Clang retains deployment diagnostics for actual calls.

Installed bundled/project fixtures compare child behavior with and without
each action, mutate the original chdir path after registration, retain parent
descriptors through spawn, and reject reuse after explicit Actions destruction.
The descriptor cases cover invalid action arguments and closing an fchdir or
inherit descriptor before spawning. The closefrom argument is a numeric lower
bound, not an owned descriptor. Failed child-directory lookup still permits
normal Actions destruction, and checked strings retain their embedded-NUL guard.
The same fixtures supply bounded native Linux runtime controls for its
extension actions; cross-target header checks are not runtime proof.

## Native constant caller-buffer extents

`ctermid` uses the selected `<stdio.h>` `L_ctermid` capacity and
`if_indextoname` uses `<net/if.h>` `IF_NAMESIZE`. Both accept caller-owned
native `Char` storage and copy the returned NUL-terminated text before the
borrow ends. A null result remains absent; a present empty string remains
present, including the native `ctermid` failure representation. These forms
retain caller-buffer bounds. `ctermid` also accepts explicit null and copies
the native static result; `if_indextoname` requires a caller buffer.

The generic `(c-ext-array buffer COUNT)` contract resolves a non-parameter
atom through the same selected canonical integer constant machinery as native
inline fields. Local constants and imported/renamed constants retain their
original C spelling. Count parameters take precedence. Existing native integer
extent checks reject negative, oversized or insufficient bounds before the
native call, without narrowing or changing its arguments. Shared and writable
loans retain their ordinary element and lifetime rules. Clang remains the
native declaration and expression authority.

`tmpnam` has the analogous `L_tmpnam` capacity but remains deliberately unbound:
it is obsolescent, and its result does not reserve the generated pathname.
This limitation is no longer a missing constant-extent or snapshot contract.

## Type-generic unsigned bit operations

The Linux-selected `stdbit.h` provider declares the fourteen C23 generic
operations alongside its existing typed functions. Count, position and bit-width
operations return the provider's canonical native `UInt`, not a Wove builtin
integer. `stdc_has_single_bit` returns `bool`; `stdc_bit_floor` and
`stdc_bit_ceil` return the exact input type. For example,
`(call (specialize stdc_bit_floor u64) 7u64)` returns `u64`.

Instantiate these functions with unsigned integer values accepted by the native
header. The result of `stdc_bit_ceil` must be representable in that input type.
Clang owns native declarations and macro semantics. The bridge adds no integer
implementation, width-specific wrapper, automatic dialect or header preflight.
Ordinary Wove argument evaluation occurs once before the macro adapter uses the
captured value; no pointer, owner or retained-storage contract is introduced.

The existing Linux header workflow includes C23 bundled/project parity cases
against the real typed native operations. The generic fixture covers builtin
and native unsigned values, canonical result-type flow, zero and highest-power
boundaries, single evaluation and sanitizer execution. Typed-operation fixtures
retain their original standards and profiles. Darwin selection controls retain
the Linux-only boundary: the local toolchain has no `stdbit.h`, and no substitute
header or runtime is supplied. Admission/model checks are not Linux runtime
evidence; actual available-header execution belongs to the master Linux gate.

## Checked integer operations

The focused `stdckdint.h` provider exposes `ckd_add`, `ckd_sub` and `ckd_mul`
through native type parameters, plus the header version and its native `Long`
alias. The result place and the two operands have independent types:
`(call (specialize ckd_add i8 i64 u32) (&mut result) -1i64 2u32)`.
The caller supplies an initialized writable result. The native operation writes
its converted result and returns the header's overflow Boolean, including when
conversion overflows.

Clang owns eligible integer types, native availability and arithmetic semantics.
The bridge does not add width-specific wrappers, arithmetic emulation, a C dialect,
header compatibility checks or extra discovery. Its bundled and project forms
share the same type and loan rules. An invalid native Boolean output remains a
native diagnostic after Wove admission.

The fixture compares real native calls for mixed signed/unsigned operands,
narrowing overflow, wide cancellation, subtraction, multiplication and a native
alias result. The local Darwin run covers both origins under C11/C17/C23 and
ISO/POSIX/XOpen/extensions flags, including ASan/UBSan. Linux contexts are declared
for CI; local Darwin evidence is not a Linux runtime claim. See
`tests/stage-2/cli/native/stdckdint/README.md`.

## Remaining contracts from this screening

| Header | Native contract that needs more work |
| --- | --- |
| `<wordexp.h>` | The fresh fixed-`WRDE_DOOFFS` binding manages complete and `WRDE_NOSPACE` partial results. Arbitrary flags, append/reuse and additional combinations remain disabled pending their offset and ownership-transition contracts. |
| `<wctype.h>` integer `wctype_t` descriptors | Linux and Darwin explicit-locale Class descriptors retain provenance through existing generic contracts. Cross-header imports preserve the canonical declaration and owner. Global-locale invalidation stays separate; see the focused Class section below. |
| `<wctype.h>` `wctrans_t` descriptors | Explicit-locale Transform preserves native representation and the producing Locale association/lifetime. Ambient/global-locale transformation descriptors still need invalidation tracking. |
| `<wchar.h>` and `<uchar.h>` | Wide text and stateful conversion need wide string representation and exact nullable buffer and state contracts. Wide formatted I/O also uses `va_list`. |
| `<utmpx.h>` | The libc-returned records have storage lifetimes tied to iteration or subsequent calls. |
| `<threads.h>` and `<sys/uio.h>` | `thrd_create` and `tss_create` retain C callbacks. `readv` needs a native record vector containing nested mutable buffer loans. |
| `<sys/un.h>` and `<sys/mman.h>` | `SUN_LEN` needs a terminating NUL within the fixed `sun_path` field and is an optional function-like macro. `mmap` uses a non-null failure sentinel and `munmap` needs the retained mapping length. |
| `<stdbit.h>` | Typed and type-generic C23 operations are declared with native `UInt`, Boolean and same-input-type results; see the focused unsigned-bit section above. The local Darwin toolchain has no `stdbit.h`; no replacement implementation is supplied. |

[LLVM libc header checklist](https://libc.llvm.org/headers/index.html#all-headers)

## Archived disabled material

These portions originated as comments in the archive. This catalog retains
their omitted names and useful ownership, lifetime and platform constraints;
redundant code-shaped sketches in provider notes defer here. They are not active
signatures or a current backlog count. The provider source and focused coverage
sections identify the contracts already exposed; presence alone is not evidence
that an entire header is complete.

| Header and archived declaration or family | Current scope or remaining boundary |
| --- | --- |
| `assert.h` `static_assert` | See [Bundled assert coverage](#bundled-assert-coverage). |
| `dirent.h` `readdir_r`, `readdir64_r`, scan and comparator families, Darwin Blocks variants and Darwin `getdirentries` | Represent runtime-sized native storage and nullable aliases, owned result vectors, native-record callbacks and indirect borrows, and C Blocks. Gate the raw Darwin interface on its inode ABI. |
| `fcntl.h` optional flags and native records/commands | The shared and target-specific flag catalogs, selected optional flags, scalar and record commands, and Linux seal operations are enabled under their existing contracts. Remaining notes concern private/retired or absent commands, retained range arrays/pages, and signature records whose pointer field can encode an image offset. Reserved flags are not usable additions. See [Bundled fcntl coverage](#bundled-fcntl-coverage). |
| `math.h` `FP_CONTRACT`, `FENV_ROUND`, decimal and `_FloatN` or `_FloatNx` families, Darwin compatibility names and `struct exception` | Translation directives are not scalar declarations. Existing native evaluation/long-double aliases, the four native Float32/Float64 nextup/down operations (#1478), the native Float32x (#1486), Float64x (#1489) and Float128 (#1510) neighbor/value-parsing families, and the glibc compatibility functions are enabled; Darwin compatibility names remain deprecated. Unprovided decimal and `_FloatN`/`_FloatNx` families need their exact selected type identities, valid native-value usage and behavior coverage assessed individually, rather than a blanket compiler prerequisite. `struct exception` contains a raw character pointer, and `complex.h` has its own ABI. |
| `signal.h` `SIG_DFL`, `SIG_IGN`, `SIG_ERR`, `SIG_HOLD`, `signal`, `bsd_signal`, and `sigset` | Native function-pointer sentinels and registration/replacement lifetimes must remain valid through asynchronous signal delivery; ordinary synchronous callbacks do not establish that contract. |
| `signal.h` `Action`, `sigaction`, and its `SA_*` flags | Bind the native callback-bearing union and platform-typed flag members. |
| `signal.h` `SS_ONSTACK`, `SS_DISABLE`, `Stack`, `sigaltstack`, `MINSIGSTKSZ`, and `SIGSTKSZ` | Track stack storage retained by the thread until disabled or exited. Read runtime-sized header values where required. |
| `signal.h` `Value`, `Event`, `sigqueue`, `sigwaitinfo`, `sigtimedwait`, and the `SIGEV_*` and `SIGRT*` values | Model union payloads, richer siginfo views, queued or retained callback notifications, and runtime signal bounds. |
| `signal.h` `sighold`, `sigignore`, `siginterrupt`, `sigpause`, `sigrelse`, `sigblock`, `sigsetmask`, and `sigvec` | The deprecated XSI/BSD group remains omitted; callback records, legacy semantics and selected-target coverage are separate decisions. `pthread_kill` is exposed through the canonical live `pthread.Thread` contract described above. |
| `spawn.h` extensions in the disabled note | The ordinary directory, closefrom and inherited-descriptor actions are exposed by #1239 using existing contracts and actual header availability. Screen scheduling separately. Darwin architecture/port APIs still need their native types, output arrays and retained exception-port contracts; those requirements do not apply to ordinary file actions. |
| `stdio.h` `NULL` | Use literal `null` or the canonical `<stddef.h>` `NULL` operand witness for a nullable C formal. This is not a general pointer-valued global; no additional stdio declaration is exposed. |
| `stdio.h` `tmpnam` | Native constant caller-buffer extents and owned result snapshots are supported. This obsolescent name generator remains unbound; generating a name does not reserve a file. Prefer `tmpfile`, `mkstemp`, or `mkdtemp`. |
| `stdio.h` `setbuf`, `setvbuf`, and caller-backed `fmemopen` | Track caller buffer loans retained by the native stream until close. Ordinary checked call-scoped extents do not supply this generic retained-loan contract. |
| `stdio.h` `open_memstream` and `getline` | Dynamic memory streams retain pointer/size output-slot addresses through future flush/close and transfer a separate allocation to the caller. Reusable line input needs reallocating in/out buffer ownership, failure cleanup and counted byte access; existing empty pointer-slot initialization is not reusable replacement. |
| `stdio.h` `sprintf`, `fscanf`, `scanf`, and `sscanf` | Bound the unbounded output of `sprintf` and model format-directed writable tail arguments for the scanning functions. |
| `stdio.h` `vfprintf`, `vprintf`, `vsprintf`, `vsnprintf`, `vfscanf`, `vscanf`, and `vsscanf` | Represent native `va_list` storage and `va_copy` or `va_end` lifetime rules alongside the format contracts. |
| `sys/stat.h` timestamp aliases and host extensions | The Linux view projects `st_atim`/`st_mtim`/`st_ctim`; Darwin projects `st_*timespec`. Alternate C aliases overlap that storage, and Clang owns profile-dependent projections. Host extensions retain separate ownership, record and member-coverage requirements. |
| `sys/wait.h` `WCORE_DUMPED` | Absent from the audited headers. Nullable `wait3` / `wait4` usage is activated by #1239 using closed #686; it is not a remaining compiler contract. |
| `unistd.h` `execl`, `execle`, and `execlp` | Marshal each variable-length text operand to a call-scoped C string and supply a typed terminating null. `execle` also needs the environment vector after that null. The open scalar tail supplies neither pointer contract. |
| Remaining `unistd.h` text and returned-alias families, `optarg`, and `getopt` | Counted native `Char` storage now covers `confstr`, `gethostname`, `getlogin_r`, `readlink{,at}`, `getcwd` and `ttyname_r`; `getcwd`, `getlogin` and `ttyname` use independent owned string snapshots. `ctermid` is declared in `<stdio.h>` with canonical `L_ctermid` capacity and nullable input; see its terminal-buffer coverage above. `crypt` and `encrypt` retain separate termination, extent, alias or byte-count requirements. Track the retained or reordered argv vector and the lifetime of its borrowed text. Wove `(returns T (from parameter))` applies to ordinary Wove functions. Native returned aliases also need a bridge lifetime contract. |
| `unistd.h` remaining selector catalogs, `vfork`, and deprecated or removed APIs listed in the final note | The inspected pathconf, sysconf, POSIX/XOpen and `_CS_PATH` catalogs are enabled with native scalar types; their concrete SDK omissions are recorded below. Model the shared-address-space control flow of `vfork` before enabling it or any separately supported extension. |

Each corpus file can be checked and round-tripped with the existing Stage 2
source probe. This checks Wove structure and metadata layout independently
of bridge activation. [Stage 2 source probe](../README.md)

## Fixed langinfo queries

The `langinfo.h.wove` provider keeps `nl_item` as `Item` and C `char` as
`NativeChar`. The audited union has 95 object-like Item selectors, exposed
independently from any result contract. GNU `NL_LOCALE_NAME` is a separate
function-like Item constructor. No unrestricted Item-to-C-string binding
is exposed.

Fixed `nl_langinfo_NAME` and `nl_langinfo_NAME_l` aliases cover 77 text
selectors plus Darwin ERA/ALT_DIGITS with `c-ext-snapshot cstr`, including present empty strings, and 14
GNU one-char selectors with `c-ext-snapshot array` and `([] NativeChar 1)`.
Their fixed operand uses the exact native spelling `(c-type "nl_item")`.
Current-locale queries belong to `<langinfo.h>`. Explicit-locale queries
belong there on glibc and to `<xlocale.h>` on Darwin. Both use the same
ordinary contracts as the equivalent project bridge.

A shared Locale loan remains active through copying, before `freelocale`.
Callers must keep native locale storage stable for the complete call and
copy, and serialize conflicting locale mutation and native queries. The
Darwin `CRNCYSTR` implementation has a process-shared reallocating scratch
buffer even for distinct Locale objects. Its query and copy need
process-wide synchronization with conflicting currency queries. Neither a
thread-local stability promise nor an automatic lock is asserted.
`LC_GLOBAL_LOCALE` is not an owned/freeable Locale.

The 102-context SDK audit covers Darwin 27.2 and glibc 2.41 in C11, C17 and
C23. All share 55 ordinary selectors. Darwin additionally publishes
`YESSTR`, `NOSTR` and `D_MD_ORDER` in full profiles, while strict POSIX,
X/Open and ANSI hide them. Glibc GNU exposes 94 object selectors and the
`NL_LOCALE_NAME` macro; the other audited profiles expose 55. Its
`nl_langinfo_l` declaration requires POSIX.1-2008/X/Open/default/GNU
visibility. Darwin supplies that declaration through explicit
`<xlocale.h>` inclusion.

Selected fixed operands retain their declared Wove slots. Clang processes the emitted calls when a native build
succeeds or `build` publishes an artifact. Function availability remains a
separate observation. Native errors retain the original Clang diagnostics
and the defining operand span. The batch reuses the ordinary serial C
preamble and its selected include order. See [#1111](https://github.com/wove-lang/wove/issues/1111).
Fixtures check every hidden operand's diagnostic and preserve prior artifacts
in both modes. Missing functions retain their ordinary selection diagnostics.

| Deliberately omitted full getter | Required generic contract |
| --- | --- |
| GNU `ERA`, `ALT_DIGITS` | The public interface provides no exact packed entry count or readable extent. Keep complete getters disabled; private locale writer storage cannot supply a public bound. [#1109](https://github.com/wove-lang/wove/issues/1109) |

The Item constants remain available for these two selectors. Private
`_NL_*` implementation entries are outside this public surface.

GNU `GROUPING` and `MON_GROUPING` getters, including their explicit-Locale
forms, use the [generic native byte contract](../c/snapshots.md). The public
GNU manual maps both selectors to their `lconv` members and specifies a
last element of 0 or native `CHAR_MAX`. Each getter copies through the
first such byte, inclusive. Zero retains repetition semantics; `CHAR_MAX`
retains stopping semantics. It never reads a byte after that marker or
relies on private glibc writer padding. The copied bytes are unsigned;
`NativeChar` and the target's `CHAR_MAX` retain their separate native facts.
The native header must expose the GNU selectors. The audited Darwin
interface does not supply them, and its `<xlocale.h>` provider does not
activate grouping getters. No platform guard is widened.

The caller must keep locale storage stable and serialize conflicting
locale mutation until copying finishes. Explicit-Locale calls also retain
the shared Locale loan through the copy. This contract supplies no lock.
The glibc implementation audit corroborates the representation but is not
used to grant readability beyond a public terminal marker.
[Public selector mapping and grouping semantics](https://github.com/bminor/glibc/blob/glibc-2.41/manual/locale.texi),
[public result lifetime](https://github.com/bminor/glibc/blob/glibc-2.41/locale/langinfo.h),
[raw locale writer audit](https://github.com/bminor/glibc/blob/glibc-2.41/locale/programs/ld-numeric.c).

[Darwin storage implementation](https://github.com/apple-oss-distributions/Libc/blob/71bbe350ab79eef58113991d817ccc6165061a64/locale/FreeBSD/nl_langinfo.c),
[GNU locale interface](https://sourceware.org/glibc/manual/latest/html_node/The-Elegant-and-Fast-Way.html).

## Darwin ERA and ALT_DIGITS text

Darwin's `nl_langinfo_era` and `nl_langinfo_alt_digits`, and the corresponding
`_l` aliases in `<xlocale.h>`, use the existing `c-ext-snapshot cstr` contract.
The [public Darwin manual](https://github.com/apple-oss-distributions/Libc/blob/0432a948ba54a0d62e6d3dd0b96a0f1e7dfd5fac/locale/FreeBSD/nl_langinfo.3)
describes a string result, and the [audited implementation](https://github.com/apple-oss-distributions/Libc/blob/0432a948ba54a0d62e6d3dd0b96a0f1e7dfd5fac/locale/FreeBSD/nl_langinfo.c)
returns an ordinary empty string for each selector. Preserve that present
empty owner and copy before the effective locale backing or borrowed
Locale can become invalid. Callers coordinate native mutations through
copy completion; the bridge acquires no lock. Bundled and project
providers have identical contracts.

The GNU public manual describes ERA's representation as unspecified and
ALT_DIGITS as representing up to 100 values. It supplies neither an exact
packed count nor a readable byte extent. The [glibc locale writer](https://github.com/bminor/glibc/blob/glibc-2.41/locale/programs/ld-time.c)
stores adjacent strings and the internal alternative-digit reader uses
private counts, while the [built-in C locale](https://github.com/bminor/glibc/blob/glibc-2.41/locale/C-time.c)
can supply an ordinary empty string. These implementation facts do not
authorize reading a public result past its first terminator or assuming
100 readable entries. Complete GNU getters remain disabled. The generic
counted/bounded packed adapter in #1109 is for interfaces with a sufficient
explicit count, readability and stable-copy contract.

## Terminal controls and initialized settings

`termios.h.wove` exposes the thirteen inspected functions, thirteen selected
native constants, and a narrow non-owning settings view. Descriptors remain
caller-owned integers; calls retain no Wove storage. `tcgetsid` reuses `Pid`
from `<unistd.h>` and is optional under the ordinary selected-header
availability check.

| Members | Contract and observed header visibility |
| --- | --- |
| `tcdrain`, `tcflow`, `tcflush`, `tcsendbreak` | Native `int` parameters/results in every audited Darwin and glibc C-mode/profile context. Drain can block until output is transmitted. Break duration and physical signalling are device-specific. |
| `tcgetsid` | Native `pid_t(int)`. Present in all audited Darwin profiles. glibc exposes it in the POSIX 2008, X/Open 700 and GNU profiles, and omits it in strict ISO mode. An unavailable selection retains the original Wove import span. |
| `TCOOFF`, `TCOON`, `TCIOFF`, `TCION` | Native `int` selectors: the audited Darwin values are 1, 2, 3, 4; glibc uses 0, 1, 2, 3. Wove reads the header expressions rather than substituting a common number table. |
| `TCIFLUSH`, `TCOFLUSH`, `TCIOFLUSH` | Native `int` selectors: Darwin uses 1, 2, 3; glibc uses 0, 1, 2. |
| `tcgetattr`, `tcsetattr` | Complete non-owning native `Termios` storage, passed as exact mutable or shared references. A successful getter establishes readable settings; an aggregate of zeroes does not. Applying settings keeps native action/status/errno and device normalization, with readback from another successful getter. |
| `cfgetispeed`, `cfgetospeed`, `cfsetispeed`, `cfsetospeed` | Exact `Speed`/`speed_t` values and initialized local settings. Input zero, unsupported speeds, local mutation and deferred device validation retain native behavior. |
| `cfsetspeed`, `cfmakeraw` | Selected optional functions. In the audited Darwin headers they are visible in ISO/extensions profiles and absent under POSIX/X/Open; glibc exposes them only in the extensions profile. The raw transformation follows each implementation's actual flag changes. |
| `B0`, `B9600`, `TCSANOW`, `TCSADRAIN`, `TCSAFLUSH` | Native constants, with exact `Speed` for baud values and `i32` actions. Darwin's `B9600` is 9600; glibc's is 13. Header expressions supply the values. |
| `NCCS`, `Termios.c_cc` | Selective `NCCS` and the canonical `Cc`/`cc_t` element alias. `([] Cc NCCS)` retains the selected header expression as the extent, with immediate field `.len`, `.get` and `.set`; no common decimal size or byte alias is substituted. |

The focused signature inventory covers Apple Clang and LLVM 22, Darwin
27.2 and retained glibc 2.41 headers, both inspected architectures,
C11/C17/C23 and the four ordinary feature profiles. Syntax and header
availability evidence remain distinct from native runtime execution.

The runtime fixtures use only private PTYs and a forked private session.
They compare each Wove call with a native reference, preserve raw status
and errno without assuming zero errno on success, and check left-to-right
single evaluation. The terminal setup explicitly enables `IXOFF` and sets
the STOP/START characters before observing them. Stop/resume, queued input
flush, output flush where a nonblocking PTY admits a queued byte, and a
peer-drained output queue have bounded behavioral checks. The break check
compares status without measuring a waveform or asserting elapsed time.
Invalid and non-terminal descriptors, invalid selectors, partial setup,
normal scope exit and early return retain resource-cleanup checks. Native
error numbers remain those of the selected descriptor and implementation.

The settings view preserves the complete native `struct termios`, including
its control characters, during copies and calls. Its six exposed scalar
members use exact `TcFlag`/`tcflag_t` and `Speed` aliases. The audited Darwin
aliases are unsigned long; glibc uses unsigned int. `Cc` is the native
unsigned-char alias on both targets. A bundled declaration has the same
nominal and borrow checks as its project-provider equivalent. Ordinary
Wove helpers can forward mutable settings through the support in #1323.
Scalar fields support reads and assignment through mutable settings locals or
existing writable references. The field-write fixtures toggle `c_lflag` using
its exact `TcFlag` alias, preserve the other acquired settings, compare the
original object and native status, and restore both terminals after readback.

The settings fixtures compare raw results, errno, defined native state and
all control characters against a paired native terminal. They acquire
settings before reading, preserve a copied snapshot, check save/apply/readback
and restoration, and keep local speed changes separate from device
application. Private PTY acquisition includes a forced partial-setup failure,
normal scope exit and early return. Cleanup uses `TCSAFLUSH` to discard test
input while restoring the acquired initial settings and verifies every
descriptor close and context release. The retained native Darwin control
shows that `TCSANOW` can introduce the transient `PENDIN` state when restoring
canonical mode; the fixture keeps full-state comparisons rather than masking
that flag. Mandatory and optional calls retain exact type, shared/mutable
place and later-operand loan tests.

The control-character follow-up (#1347) uses the generic native scalar-element
and selected constant-extent support from #1344/#1345. Shared initialized
settings permit indexed reads; mutable settings permit indexed writes with
exact `Cc` values. Selectively renamed `Cc` and `NCCS` retain their identities.
The grouped settings fixtures read every native element, change each slot
through Wove, and compare the complete record with an independent native
reference after every write. Original settings, flags, speeds and other slots
remain checked. Normal and early returns verify restoration and exactly-once
cleanup. Four bounds outcomes use initialized snapshots after terminal cleanup.
Wrong native aliases/results, raw byte substitutions, immutable/shared writes,
later-operand loans and escaping views retain exact Wove diagnostic spans.
Const-qualified native record writes are admitted as declared and rejected by
Clang under the same strict build flags; no bespoke bridge audit is added.
These cases share the existing C11/C17/C23, feature-profile and bundled/project
controls, including optimized address/undefined-sanitizer runs.

This covers the inspected function interface and immediate control-character
storage, not every header declaration. Additional baud rates and flag constants
need individual declarations and evidence. Escaping character-field views,
aggregate replacement, arbitrary ioctl type-token macros and
opt-in `ttydefchars` definition/linkage rules remain separate concerns.

[Darwin terminal control implementation](https://github.com/apple-oss-distributions/Libc/blob/71bbe350ab79eef58113991d817ccc6165061a64/gen/FreeBSD/termios.c),
[Darwin tty flow modes](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/tty.c),
[GNU terminal interface](https://sourceware.org/glibc/manual/latest/html_node/Terminal-Modes.html).

## Terminal constant member batch

The next reverse-checklist screen under [#318](https://github.com/wove-lang/wove/issues/318)
adds 57 terminal constants using the already supported `Speed`/`speed_t`,
`TcFlag`/`tcflag_t` and `i32` representations. The new
`tests/stage-2/cli/native/termios-values/` group lists every member and compares
each with an independent native header expression through bundled and exact-key
project providers. These are member additions to an existing header, not new
provider coverage or a claim that the header is complete.

| Family | Added count | Existing contract and remaining boundary |
| --- | --- | --- |
| Standard baud selectors | 14 | Exact native `Speed`, without substituting decimal bit rates. Nonstandard baud rates remain outside this batch. |
| Input masks | 11 | Exact native `TcFlag`; no new settings mutation or device behavior. |
| Output mask | 1 | `OPOST` only. Delay and implementation-specific output masks remain unexposed. |
| Control masks and character-size selectors | 11 | Exact native `TcFlag`, including zero-valued `CS5` and the `CSIZE` mask. |
| Local masks | 9 | Exact native `TcFlag`, preserving high bits such as Darwin's `NOFLSH`. |
| Control-character indices | 11 | Native integer indices. Indices may alias; values are distinct from `Cc` bytes stored in initialized `c_cc` slots. |

The screen retains the earlier concrete blockers: `wordexp.h` arbitrary
append/reuse flags need ownership transitions; `wctype.h` descriptors need
locale provenance and target-dependent representation; remaining wide text and
`uchar.h` conversions need output/state contracts; `utmpx.h` static returned
records and retained filename selection need storage lifetimes; `threads.h`
creation and TSS callbacks need retained callback/owner protocols. Existing
`utime.h`, `ulimit.h`, scalar wide queries and terminal function slices are
already present. This batch does not reopen those boundaries or add compiler,
loader, runtime, native-driver or bridge-verification behavior.

[LLVM terminal checklist](https://libc.llvm.org/headers/termios.html)


## Remaining terminal output selectors

The follow-up to #1710 adds the remaining 29 macro names from the
[finite LLVM terminal checklist](https://libc.llvm.org/headers/termios.html),
using the existing `TcFlag` identity throughout. Ten selectors (`IXANY`,
`ONLCR`, `OCRNL`, `ONOCR`, `ONLRET`, `OFILL`, `OFDEL`, `VTDLY`, `VT0`,
`VT1`) join the core value fixture. The remaining nineteen newline, carriage
return, horizontal-tab, backspace and form-feed delay masks/selectors have
an independent grouped fixture and explicit native-visibility cases.

Clang-produced JSON facts for the inspected macOS 27.2 SDK expose all 29
in C11/C17/C23 under ISO, POSIX, X/Open and extension profiles. Fresh Debian
glibc 2.41-12+deb13u5 arm64 headers expose the ten core selectors in all
twelve contexts; the nineteen additional delay names appear only in the
X/Open/extension contexts. This is native test-input selection, not bridge
validation. Clang owns actual missing-name errors. No header text is parsed
and no common numeric encoding or libc-specific compiler rule is added.

Installed bundled and exact-key project fixtures compare each available
expression with native C, retaining zero-valued selectors and the exact
unsigned native representation. Each unavailable Linux ISO/POSIX delay has
its own actual-use Clang failure case in C17, through both providers. The combined provider now declares
all 99 checklist macro names, without claiming complete header coverage:
nonstandard baud rates and platform flags, `struct winsize`, and the newer
`tcgetwinsize`/`tcsetwinsize` functions remain omitted. Native availability
and exact record/call contracts for that newer interface require their own
screen; this constant-only change does not add an ioctl adapter or infer
replacement behavior. Existing retained-storage and lifetime omissions in
other headers remain unchanged.

## Reverse-checklist native clock controls

The next bounded reverse screen reaches `<time.h>` after the existing
word-expansion, wide-character, login-record and scalar POSIX slices. It adds
members to the existing `time.h.wove` provider; provider-presence counts do not
change. Every declaration is expressible on the screened master through the
ordinary user-bridge contracts, without a compiler or runtime extension.

| Member | Declared contract and item-level evidence |
| --- | --- |
| `CLOCK_REALTIME`, `CLOCK_PROCESS_CPUTIME_ID`, `CLOCK_THREAD_CPUTIME_ID` | Preserve each native C `int` expression, converting explicitly to canonical `Clock` (`clockid_t`) for calls. Each expression is compared with native C and used for resolution queries. |
| `TIMER_ABSTIME` | Preserve the native flag expression; Linux fixtures compare it with C and use an expired absolute monotonic deadline. The inspected Darwin SDK does not declare it. |
| `clock_getres` | Lend an exclusive canonical `Stamp`, preserving status and errno. Successful output is compared with independent native resolution. Invalid selectors preserve native failure behavior. Linux also admits explicit null through `c-ext-nullable`. |
| `clock_settime` | Lend a shared `Stamp`, preserving status and errno without retaining storage. Tests use only the non-settable `CLOCK_MONOTONIC` clock and compare native failure; no system clock is changed. |
| `clock_getcpuclockid` | Use canonical `Pid` from `<unistd.h>` and a required exclusive `Clock` output. Preserve zero or a positive native error number. The returned identifier grants no process ownership; the Linux fixture compares it with C and reads the successful current-process clock. |
| `clock_nanosleep` | Borrow a shared duration/deadline and optional exclusive remainder. Preserve the native zero/positive-error result. Linux fixtures cover zero relative intervals, expired absolute deadlines and invalid nanoseconds, with present and null remainders. |
| `nanosleep` null remainder | Add the existing nullable-record opt-in while retaining the required shared duration. Tests cover zero duration and invalid nanoseconds through both present and null remainder paths. |

The native Darwin `clock_getres(CLOCK_REALTIME, NULL)` control writes through
null and fails under ASan, including when a C fixture calls libc directly with
no Wove pointer adapter. The ordinary non-Linux declaration therefore requires
nonnull output; a matching project declaration rejects null with the same
Wove diagnostic. A monotonic-only null control had passed and was insufficient
to justify a wider native contract. The original control and crash are retained
as evidence, rather than replaced by a compiler workaround or a hidden shim.
The Linux declaration uses the same general `cfg` and nullable pragmas available
to user bridges. No native header text is parsed and no availability probes are
added to the compiler or these fixtures.

The explicit fixture matrix uses C11/C17/C23 and ISO, POSIX.1-2008, X/Open 700
and extension profiles. Darwin has runtime controls for the common slice and
Clang absence cases for `clock_getcpuclockid`, `clock_nanosleep` and
`TIMER_ABSTIME`. The inspected glibc arm64/amd64 POSIX, X/Open and extension
contexts compile the complete slice; strict ISO omits the POSIX clock types.
Cross-target object compilation is recorded separately from Linux execution.
No elapsed-time threshold or forced interruption is used, and this slice makes
no claim to test signal interruption or privileged successful clock updates.

`clock()`/`CLOCKS_PER_SEC` use canonical `time.ClockTicks` as documented
above; sys/times imports that same identity privately. Calendar record operations and formatting need
their own declared `struct tm` surface and native member evidence; they are
not reclassified here as missing scalar ABI machinery. Static calendar results,
returned text/interior aliases and retained timer notification state keep their
separate lifetime and ownership requirements. The existing wide-state,
word-expansion transition and login-record boundaries remain outside this
clock-only batch.

[LLVM time checklist](https://libc.llvm.org/headers/time.html) ·
[Native resolution and setting](https://man7.org/linux/man-pages/man2/clock_getres.2.html) ·
[Native selected-clock sleeping](https://man7.org/linux/man-pages/man2/clock_nanosleep.2.html)

## Explicit-locale integer classification descriptors

The bounded addition exposes canonical `Class` (`wctype_t`) through
`<wctype.h>` on Linux and Darwin. Linux provides `wctype_l` and `iswctype_l`
through that header; Darwin's `<xlocale.h>` imports the same Class for those
functions. Existing `c-ext-borrowed`, optional-result and paired-owner contracts
apply identically to user bridges. A descriptor retains the originating managed
`Locale` loan; the consumer requires that same owner. Copying, forwarding and
unwrapping keep provenance. The native zero result becomes none. No integer
conversion manufactures a descriptor, and a live descriptor prevents moving
its locale. Property strings use the ordinary checked C-string adapter.
Inputs remain WEOF or wide characters valid for that locale's LC_CTYPE.

Each of the twelve standard classes is consumed over ASCII and WEOF and
compared with an independent native producer/consumer. Unknown property names,
missing locale handles, embedded NUL, absent unwrap, owner mismatch, local-owner
escape, owner move, wrong scalar operands and forged descriptors have separate
controls. Both bundled and project-provider runtime fixtures exercise Darwin's
canonical Class, including producing through one origin and consuming through
the other over the complete class/input matrix. Linux native objects and
runtime CI remain separately attributed. Fixtures retain C11/C17/C23 and
ISO/POSIX/X/Open/extension contexts without interpreting native headers or
querying declaration availability.

The generic resolution fix in [#1803](https://github.com/wove-lang/wove/pull/1803)
resolves the defining Class and Locale dependencies before checking an imported
descriptor. The earlier cross-header E23 control is retained with that compiler
change. Neither the Darwin provider nor its equivalent user bridge redeclares
Class or receives special compiler treatment. Strict ISO and older glibc
profiles that hide locale types remain native failures.

Ordinary `wctype`/`iswctype` keep their process-global LC_CTYPE invalidation gap.
Explicit-locale transformations use the same generic descriptor contracts below.
Ambient `wctrans`/`towctrans` and Darwin `nextwctype` remain separate.
No compiler, runtime, seed or new language machinery is added here.

[LLVM wctype checklist](https://libc.llvm.org/headers/wctype.html) ·
[Native explicit-locale class contract](https://man7.org/linux/man-pages/man3/wctype.3p.html) ·
[Native descriptor consumer](https://man7.org/linux/man-pages/man3/iswctype.3p.html)

## Explicit-locale wide transformations

Canonical `Transform` preserves the exact native `wctrans_t` in `<wctype.h>`.
`wctrans_l` resolves a checked C-string property and returns an optional Transform
from the supplied managed `Locale`. Native zero means absence. `towctrans_l`
requires a present Transform from that same live, unmutated Locale and returns
canonical `Wint`. Inputs remain WEOF or wide characters valid for that locale's
LC_CTYPE. Darwin's `<xlocale.h>` and equivalent project bridges import the same
Transform rather than declaring a lookalike.

Lookup, unwrap, immutable copies and ordinary helper/import forwarding retain
the producing Locale loan. No integer conversion, guessed validity check,
owner-free snapshot or ownership extension is supplied. The bridge contract and
native zero operations are generic; Clang processes the original native carrier
and calls without a header-specific compatibility audit. Pointer representation
alone is not a language gap. The historical integer-only admission prose is
superseded by the current [native descriptor contract](../c/borrowed-descriptors.md).

The existing descriptor header runners compare `tolower` and `toupper` over
ASCII 0..127 plus WEOF against native lookup/conversion, including bundled and
project origins in both directions through separate Wove helpers. Unknown
properties yield none. Missing handles, embedded NUL, absent unwrap, different
owners, owner move/escape, optional/forged descriptors, Class identity confusion,
integer operands/conversions and wrong native-result type have distinct controls.
C11/C17/C23 and effective ISO/POSIX/X/Open/extensions, older and default-source
profiles retain native visibility failures; no foreign source is inspected.
Actual Linux runtime/profile coverage is required independently of the Darwin
native integer proof or an authored pointer-carrier isolation fixture. The
managed C locale may use static native backing; rejected source lifetime uses
are not claims of an observed dynamically freed locale or UAF.

Ambient `wctrans`/`towctrans`, LC_GLOBAL_LOCALE descriptors, invalidation of global
LC_CTYPE and wide buffers/state remain outside this bounded slice. No compiler,
seed, runtime or new ownership mechanism is required.

[Native transformation lookup](https://man7.org/linux/man-pages/man3/wctrans.3p.html) ·
[Native explicit-locale transformation](https://man7.org/linux/man-pages/man3/towctrans.3p.html)

## Consolidated unistd selector and buffer batch

The pathconf, sysconf, POSIX/XOpen feature, and character-buffer families
below share one `unistd.h.wove` provider and one provider-path migration.
Their declarations and native fixtures retain the independently reviewed
contracts from [#1925](https://github.com/wove-lang/wove/pull/1925),
[#1929](https://github.com/wove-lang/wove/pull/1929),
[#1939](https://github.com/wove-lang/wove/pull/1939), and
[#1951](https://github.com/wove-lang/wove/pull/1951).

The SDK inventory statements retain each original audit's target/profile
scope. Retained legacy optional annotations do not request a native
availability audit: unselected trusted declarations are permitted, while
Clang handles actual calls and unavailable native expressions under the
effective build settings for bundled and user bridges alike.

## Path configuration selectors

`unistd.h.wove` adds the eleven remaining pathconf selectors available in the
inspected native SDKs: `_PC_2_SYMLINKS`, `_PC_ALLOC_SIZE_MIN`, `_PC_ASYNC_IO`,
`_PC_FILESIZEBITS`, `_PC_PRIO_IO`, `_PC_REC_INCR_XFER_SIZE`,
`_PC_REC_MAX_XFER_SIZE`, `_PC_REC_MIN_XFER_SIZE`, `_PC_REC_XFER_ALIGN`,
`_PC_SYMLINK_MAX` and `_PC_SYNC_IO`. Their ordinary `i32` declarations consume
the actual C `int` expressions; no shared numeric table replaces host values.
The existing `pathconf` and `fpathconf` functions continue to return canonical
native `Long`, preserving both `-1` and the target's complete C long range.

Clang structured inventories of macOS 27.2 arm64 and glibc
2.41-12+deb13u5 aarch64/x86-64 headers expose all eleven in C11, C17 and C23
under the ISO, POSIX.1-2008, X/Open and extension profiles. The LLVM libc
checklist also lists `_PC_FALLOC`, `_PC_TEXTDOMAIN_MAX` and
`_PC_TIMESTAMP_RESOLUTION`; both inspected SDK families omit these newer
POSIX.1-2024 names, so they remain disabled with that concrete reason.
[LLVM libc unistd checklist](https://libc.llvm.org/headers/unistd.html)

The installed fixture uses both bundled and equivalent project bridges in
C17 POSIX.1-2008. It compares all eleven constants and an existing control
with direct C, then checks exact native long results and errno for path and
descriptor queries, invalid selectors and an invalid descriptor. Setup and
Wove cleanup own one real directory descriptor; native `fcntl` proves it is
closed. Address/undefined behavior sanitizer builds exercise these contracts
without adding a header parser or generated-C representation checks.

## System configuration selectors

`unistd.h.wove` adds 99 `_SC_*` selectors to the eight already provided. The
LLVM libc checklist names 114 selectors: the audited macOS 27.2 arm64 and
glibc 2.41-12+deb13u5 aarch64/x86-64 SDK union exposes 107 as C int values.
The ordinary `i32` declarations consume these native expressions. Existing
`sysconf` retains the canonical C `Long` result, including indeterminate `-1`
and values outside narrower builtin integer ranges.
[LLVM libc unistd checklist](https://libc.llvm.org/headers/unistd.html)

Ninety-one additions are present in all twelve C11/C17/C23 and
ISO/POSIX/X/Open/extension contexts on all inspected targets. Eight additions
use the existing `c-ext-optional` contract: `_SC_NPROCESSORS_CONF` and
`_SC_PHYS_PAGES` vary with the Darwin feature profile; the two
`_SC_THREAD_ROBUST_PRIO_*` and four `_SC_V7_*` ABI selectors are exposed only
by the inspected glibc SDKs. Optional metadata permits unselected members;
using an unavailable selector preserves the native Clang failure. Bundled
and project declarations have the same behavior.

Both inspected SDK families omit `_SC_DEVICE_CONTROL`, `_SC_NSIG`,
`_SC_V8_ILP32_OFF32`, `_SC_V8_ILP32_OFFBIG`, `_SC_V8_LP64_OFF64`,
`_SC_V8_LPBIG_OFFBIG` and `_SC_XOPEN_UUCP`; these names remain disabled for
that concrete SDK availability reason. No placeholder value is substituted.

The grouped fixture uses one C17 extension-profile executable per provider
origin and platform. Native arrays compare the entire available added catalog
plus an existing control. Stable configuration options and limits compare
exact C long results and errno with independent calls, including the native
indeterminate-limit and invalid-selector behavior. CPU topology and physical
page selectors have value checks without assuming that two runtime readings
cannot change. Two Darwin absence cases per origin preserve target-specific
and feature-specific Clang diagnostics. Address/undefined behavior sanitizer
builds use the same public compiler and equivalent project bridge.

## POSIX and X/Open feature constants

`unistd.h.wove` exposes 67 additional POSIX and X/Open feature/version
constants from the LLVM libc unistd checklist using existing scalar, target
and optional contracts. Clang structured declarations and computed values
cover C11, C17 and C23 under ISO, POSIX.1-2008, X/Open and extension profiles
on macOS 27.2 arm64/x86-64 and glibc 2.41-12+deb13u5 aarch64/x86-64 SDKs.
[LLVM libc unistd checklist](https://libc.llvm.org/headers/unistd.html)

| Native expression type | Wove declaration type |
| --- | --- |
| `int` | `i32` |
| `long` | Canonical `Long` already provided by unistd |
| `unsigned char` | `u8` |

Twenty-seven names have different native types on Darwin and glibc.
Ordinary conditional declarations preserve that distinction. For example,
`_POSIX_TIMERS` has type `i32` on the inspected Darwin SDK and `Long` on
glibc. `_POSIX_VDISABLE` retains Darwin's unsigned byte and glibc's integer.
Callers can use explicit integer conversion when combining these target-native
values with other scalar types. Zero, negative and version-coded values are
preserved as header expressions.

Ten names use existing optional metadata: the Darwin-only `_POSIX2_FORT_RUN`,
`_POSIX2_UPE` and `_XOPEN_CRYPT`; glibc's `_POSIX_ASYNC_IO` and the two
`_POSIX_THREAD_ROBUST_PRIO_*` declarations; and the four `_POSIX_V7_*` ABI
constants whose exposure varies with the glibc architecture/profile. Using an
unavailable constant preserves the native Clang failure. Equivalent project
bridges use the same declarations, target selection and effective C settings.

Both inspected SDK families omit `_POSIX2_SYMLINKS`, `_POSIX_DEVICE_CONTROL`,
`_POSIX_FALLOC`, `_POSIX_PRIO_IO`, `_POSIX_SUBPROFILE`, `_POSIX_SYNC_IO`,
`_POSIX_TIMESTAMP_RESOLUTION`, the four `_POSIX_V8_*` ABI constants and
`_XOPEN_UUCP`. These names remain disabled for that concrete SDK availability
reason; activation needs native declarations and type/value evidence.

The grouped fixture uses one C17 extension-profile native process per
provider origin and platform. Independent typed C arrays and `_Generic`
assertions verify every available constant and its native type under address
and undefined behavior sanitizers. Bounded target/profile absence cases
retain Clang diagnostics. The fixture follows native architecture-dependent
availability without per-member process setup or new compiler support.

## Unistd link output and owned text snapshots

`readlink` and `readlinkat` lend a mutable native `Char` view with canonical
`Size` capacity and preserve the canonical signed `SignedSize` byte count,
including native `-1`/errno failures. No NUL is appended. A returned count
equal to capacity may mean truncation; callers must retain the actual
length instead of treating raw output as a C string. Paths use the existing
call-scoped C-string conversion, and the directory descriptor is not consumed.

`getcwd` combines the existing counted `Char` view and owned `cstr` snapshot
contracts. A successful result is copied before caller backing can be reused;
absence preserves native errors and grants no promise about failed buffer
contents. Only the live positive-capacity buffer form is exposed: the
allocating NULL-buffer extension needs a separate nullable/owning contract.

`getlogin` and `ttyname` immediately snapshot borrowed library strings into
independent optional byte owners. Those copied bytes remain valid when subsequent library calls reuse native
storage. Login absence and invalid/non-terminal descriptors
retain native absence/errno semantics. `ttyname_r` uses positive-capacity
caller storage and keeps zero or the native error number; text is read only
on success. None of these declarations establishes a login session or takes
ownership of a supplied descriptor.

Clang structured C17 facts cover macOS 27.2 and glibc 2.41 on arm64 and
x86-64 under ISO and POSIX profiles. All six declarations have the expected
native pointer/count/result shapes under POSIX. The inspected glibc ISO
profile hides `readlink` and `readlinkat`; the other four remain declared.
Darwin's `readlinkat` availability annotation remains native Clang's concern
under the effective deployment settings. These SDK facts do not create an
additional compiler header audit or availability guarantee.

The grouped installed fixture uses one C17 extension-profile executable per
bundled/project origin, with ASan/UBSan full and early-return invocations.
One scoped owner acquires a private symlink directory, one PTY pair and one
non-terminal descriptor for all six functions. The fixture never changes a
controlling terminal, process session or login state. Independent native
function pointers compare raw results and errno, raw link prefixes/no-NUL
behavior, readable successful output and every trailing guard. Native PTY
success is required; legitimate login failure is compared without inventing
login state. Erasing cwd backing and reusing library static results verifies
independent snapshots. Constructor-failure and scope-exit controls verify
owned cleanup and closed descriptors. Focused element-type/extent rejections
use the unchanged header runner; no new parser or test framework is added.

[Linux readlink](https://man7.org/linux/man-pages/man2/readlink.2.html) ·
[Linux getcwd](https://man7.org/linux/man-pages/man3/getcwd.3.html) ·
[POSIX getlogin](https://pubs.opengroup.org/onlinepubs/9699919799/functions/getlogin.html) ·
[Linux ttyname](https://man7.org/linux/man-pages/man3/ttyname.3.html)

## Unistd character-buffer queries

The installed `unistd.h.wove` provider and equivalent project bridge expose
`confstr`, `gethostname`, and `getlogin_r` with mutable native `Char` storage
and canonical `Size` (`size_t`) capacities. The existing `c-ext-array`
contract checks the requested extent against the live view and retains its
exclusive loan through the call. These calls preserve native scalar results
and `errno`; they do not produce a Wove string or a returned alias.

Use a live buffer and positive capacity. `confstr` returns the full required
size including NUL, terminates a truncated positive-capacity result, and
returns zero on an invalid or undefined variable with native `errno` rules.
Its portable NULL-buffer/zero-size sizing query is expressible through
`c-ext-nullable-when-zero` with the same named `Size` formal as `c-ext-array`.
The bundled and project-provider fixtures exercise that query and positive-capacity
exact/truncated calls under explicit POSIX C17 with canonical native `Char` and
`Size`. Present zero capacity remains a native unspecified case, not a sizing
query. `gethostname` preserves native truncation behavior, which need not terminate
a short buffer. `getlogin_r` returns zero or a native error number;
only success supplies a readable terminated name. A missing login session is
a legitimate error, not an empty name.

`confstr` retains its existing public `<unistd.h>` `Char` and `Size` identities
for caller storage and capacity. C-compatible typedefs selected from other
headers do not replace those nominal Wove identities.

The same conditional output contract expresses `wcsxfrm`'s null destination
at count zero while its input keeps the ordinary typed terminated-array
contract. The bundled and project fixtures check null sizing, present zero capacity and
a sufficient output with native result/errno parity in the initial C locale.
The raw native result excludes NUL; output is unspecified if that result is at
least the supplied capacity. `wcsxfrm_l` also needs an
appropriate live locale handle; this condition does not supply or weaken that
obligation. These controls never call libc with an invalid NULL/nonzero pair.

Clang JSON facts covered macOS 27.2 and Debian glibc 2.41 headers on arm64
and x86-64, in C11, C17 and C23 with strict ISO, POSIX, X/Open and extension
profiles. Darwin declares all three in the tested profiles; glibc requires
the tested POSIX/X/Open/extension selection. These are native SDK facts,
not a compiler availability guarantee: Clang processes actual calls and
reports declarations hidden by the selected C settings.

`_CS_PATH` is a native `int` on all audited targets. The sixteen LLVM
checklist V8 selectors are absent in both SDKs: the CFLAGS/LDFLAGS/LIBS
triplets for `_CS_POSIX_V8_ILP32_OFF32`, `_CS_POSIX_V8_ILP32_OFFBIG`,
`_CS_POSIX_V8_LP64_OFF64`, and `_CS_POSIX_V8_LPBIG_OFFBIG`, plus
`_CS_POSIX_V8_THREADS_CFLAGS`, `_CS_POSIX_V8_THREADS_LDFLAGS`,
`_CS_POSIX_V8_WIDTH_RESTRICTED_ENVS`, and `_CS_V8_ENV`.

The grouped native fixture compares all three calls with independently
loaded C function pointers for one-byte and 1024-byte capacities. It checks
required sizes, raw statuses, captured `errno`, defined output, termination
where promised, and the complete suffix outside the supplied capacity.
Invalid configuration selectors preserve the native failure. The login
checks accept the real session's native success or failure without creating
or changing login state. Both bundled and project origins run with ASan and
UBSan; separate controls reject byte views and oversized native extents.

[LLVM libc unistd checklist](https://libc.llvm.org/headers/unistd.html) ·
[POSIX confstr](https://pubs.opengroup.org/onlinepubs/9699919799/functions/confstr.html) ·
[POSIX getlogin](https://pubs.opengroup.org/onlinepubs/9699919799/functions/getlogin.html) ·
[Linux gethostname](https://man7.org/linux/man-pages/man2/gethostname.2.html)

## Signed byte access and remaining text buffers

`unistd.h` now exposes `swab` through the same explicit
`c-ext-bytes-nonpositive` contract available to user bridges. A nonpositive
native `ssize_t` count accesses no bytes, while the original signed count still
reaches the native call. Positive counts must fit both supplied byte views;
Wove's ordinary exclusive-loan rule excludes overlapping input/output. Complete
pairs are swapped, and the unmatched byte for an odd positive count is
unspecified. The grouped native fixture checks both provider origins, ordinary
and native-width signed counts, forwarding/evaluation effects, zero/negative
calls, suffix guards and owner cleanup. [Linux manual](https://man7.org/linux/man-pages/man3/swab.3.html).

`ctermid` belongs to `<stdio.h>` and now uses the selected native `L_ctermid`
caller-buffer contract described above. The historical forced-NULL proof stays
NULL-only; it is not qualification of the caller-buffer form. The current
terminal group qualifies caller storage and the authored nullable input
contract together.

## Descriptor-backed stdio streams

`fdopen` uses canonical `stdio.File`, the existing scalar descriptor convention
and checked call-scoped mode bytes. Native success adopts the exact descriptor
without duplication; ordinary File cleanup closes it. Failure leaves descriptor
cleanup with the caller. This does not add ownership tracking to scalar integers.
Callers must not close or reuse a successfully adopted descriptor independently.

Both provider origins use actual anonymous-file descriptors, native reference
status/errno and a public C consumer. The fixture observes exact adoption,
nontruncating `w+`, stream positioning/read/write, normal/early/explicit cleanup,
failed adoption with caller cleanup and pre-entry mode/view rejection. Native
visibility and existing File lifetime restrictions remain unchanged. Caller-backed
memory streams and buffering retain the separate
[generic lifetime gaps](#archived-disabled-material).

[Native descriptor-stream contract](https://man7.org/linux/man-pages/man3/fopen.3.html).

## Explicit stdio stream locks and unlocked byte I/O

The File-explicit POSIX flockfile, ftrylockfile, funlockfile, getc_unlocked
and putc_unlocked forms use the existing canonical stdio File owner and
call-scoped shared handle loans. The caller owns the stream lock around unlocked
I/O, matches every successful recursive acquisition with an unlock by the same
thread, and releases locks before the File owner ends. The ordinary stream
orientation and update-stream positioning rules remain native obligations.

The existing macro invocation contract captures operands once for headers that
provide function-like macros. No signature or macro-shape audit is added. The
installed bundled/project POSIX C17 fixture checks recursive ownership and
release with a joined nonblocking oracle thread, normal/early owner cleanup,
byte/EOF distinctions and native errno/stream-state parity. Global stdin/stdout
unlocked variants, retained setbuf/setvbuf storage and a new native lock-guard
representation are outside this bounded set.

[POSIX stream locking](https://man7.org/linux/man-pages/man3/flockfile.3p.html) ·
[POSIX unlocked stdio](https://man7.org/linux/man-pages/man3/getc_unlocked.3p.html).

## Runtime-owned standard stream companions

The POSIX getchar_unlocked and putchar_unlocked bindings operate on stdin and
stdout while the current thread owns the corresponding stream lock. Six named
flockfile/ftrylockfile/funlockfile stdin/stdout aliases supply the header's exact
FILE pointer through the existing fixed native function-operand contract. They
create no Wove File owner and expose no new native handle representation.

Callers match every successful recursive acquisition with a release on the same
thread before returning or exiting. Acquire input streams before output streams
when both are needed, release in reverse order, and keep the runtime streams
live without closing or reopening them. Native results, unsigned-byte conversion,
EOF, stream indicators and errno retain their ordinary meanings. These aliases
use the native function interfaces; the two unlocked calls retain the existing
macro-invocation contract and capture Wove character arguments once.

The installed bundled/project fixture uses deterministic stdin and exact stdout,
a joined nonblocking lock observer, normal/early release epilogues and native
EOF/errno comparisons. No C wrapper, stream redirection or compiler exception is
needed. POSIX feature settings remain the caller's responsibility.

[POSIX stream locking](https://man7.org/linux/man-pages/man3/flockfile.3p.html) ·
[POSIX unlocked stdio](https://man7.org/linux/man-pages/man3/getc_unlocked.3p.html).

## Syslog priority and facility companions

`LOG_PRI`, `LOG_FAC` and `LOG_MAKEPRI` use the existing optional integer
macro-call contract. `LOG_PRIMASK`, `LOG_FACMASK` and `LOG_NFACILITIES` retain
the selected header's integer values. Facility numbers returned by `LOG_FAC`
and facility codes accepted by `LOG_MAKEPRI` follow the native header; no
portable shift or shared facility count is invented.

The installed `syslog-priority` group compares all six members with direct C
expressions from both bundled and authored providers in the original four
feature profiles and C11/C17/C23 modes. It checks all eight priorities with
four representative facility codes, negative extraction inputs, and one
evaluation of each macro operand. Separate source cases retain the binary
arity and integer-operand contracts. A POSIX C17 context adds address and
undefined-behavior sanitizers. The existing syslog mask fixture remains
unchanged. No logging message, retained identification string, native name
table, `va_list` or new compiler feature is involved.

Local installed execution is Darwin arm64. Linux native execution remains
owned by the existing Linux header CI; no unconfigured cross-SDK result is
claimed. [GNU syslog composition](https://sourceware.org/glibc/manual/latest/html_node/syslog_003b-vsyslog.html).


## Portable advisory file-lock modes

The existing `<sys/file.h>` operation now has its shared, nonblocking and unlock
companions beside `LOCK_EX`. Both providers use the native `int` descriptor and
operation, retain raw status/errno, and take no ownership. Duplicated descriptors
share the open description; conversion and filesystem semantics remain native.
The focused fixture uses only nonblocking acquisitions, comparing shared and
exclusive contention, duplicate-based unlocking and reacquisition, bad native
inputs and constant values with independent C calls. Normal and early paths
close every owned description, verify a fresh exclusive acquisition, then unlink
only the files created by the fixture. No new compiler contract is required.
Other platform-specific lock modes remain outside this portable family.
Darwin default ISO and extension profiles expose the BSD interface; its strict
POSIX/X/Open profiles retain Clang's hidden-function/flag diagnostics. Linux
execution remains part of the existing native header CI group.


## Signal descriptions and native messages

`string.h` exposes `strsignal` through the existing optional owned text-snapshot
contract. Each result copies native locale-selected bytes before later calls can
reuse libc storage; absence and native errno remain distinct. The focused fixture
compares valid and unrecognized signals against independently copied references,
then retains results across later native calls and an ordinary returning helper.
Darwin coverage uses all four selected feature profiles; the Linux fixture selects
POSIX, X/Open and extension contexts without claiming ISO availability.

`signal.h` exposes `psignal` with checked nullable prefix text and its native
`void` return. `MessageSignal` preserves Darwin's unsigned-int operand and glibc's
signed-int operand through existing target-selected scalar aliases. Both origins
compare the complete native number, raw errno and complete stderr bytes for null,
empty, ASCII and UTF-8 prefixes. Native C calls own the expected formatting and
locale text; the test does not reconstruct it. Captures are exclusively created
inside the fixture project, and normal/early-active-redirection paths restore the
original stderr and release all owned resources. Darwin's four profiles execute;
glibc POSIX.1-2008, X/Open 700 and extension profiles execute the same native
parity and cleanup protocol; strict ISO preserves Clang's missing-declaration diagnostic.
No signals are delivered and no handlers, masks or locale settings are changed.
These are synchronous libc calls with the native caller's concurrency obligations.

[Darwin message contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/psignal.3.html) · [glibc message contract](https://man7.org/linux/man-pages/man3/psignal.3.html) · [description snapshots](https://man7.org/linux/man-pages/man3/strsignal.3.html)

## Signal acceptance and temporary suspension

The existing canonical `SignalSet` now supports `sigwait` and `sigsuspend`
through ordinary shared input loans. The wait result requires exclusive `i32`
storage. Callers must block the signals passed to `sigwait`; acceptance removes
one pending signal and writes its number without invoking a handler. Native
error numbers remain return values. `sigsuspend` borrows a temporary mask and
restores the incoming mask after a handler returns, preserving native status
and errno. Neither call retains the Wove storage.

The bundled and equivalent project fixtures queue each of SIGUSR1 and SIGUSR2
before the Wove operation and compare with the same direct C operation. They
check raw status/errno, selected signal, handler selection, signal consumption,
unchanged inputs and complete logical mask restoration. Shared cleanup refuses
preexisting pending controlled signals, drains only owned pending state, and
restores saved dispositions/masks after normal completion and early partial
installation or pending-signal exits. Existing source checks reject missing
inputs/output, shared output and foreign nominal set identity. C11/C17/C23
feature profiles and the extension sanitizer context keep Clang authoritative;
Linux strict ISO preserves its hidden native set diagnostic.

This activates no callback, alternate-stack, union-payload or notification
contract. See the [native acceptance contract](https://man7.org/linux/man-pages/man3/sigwait.3.html)
and [temporary-mask contract](https://man7.org/linux/man-pages/man2/sigsuspend.2.html).

## Checked `<sys/random.h>` entropy output

The partial `sys/random.h` provider exposes `getentropy` through canonical
`unistd.Size` and the existing checked mutable-byte/count contract. Its borrow
ends with the synchronous call. The native library retains its integer status,
errno, 256-byte limit and other failures; Wove only checks the actual view
extent before entry. A valid 257-byte view therefore reaches the native error
path. No statistical property, nonzero data or changed output is promised by
the bridge, and failure-output contents remain unspecified.

Both fixture origins include the actual declaring header on Darwin and Linux.
They compare native status/errno and outside canaries for zero, ordinary,
maximum and over-limit counts, plus post-call reuse, permission rejection and
original-width count bounds.

The Linux `getrandom` follow-up retains canonical `unistd.Size` and
`unistd.SignedSize`, native flag values, and the same checked writable-byte
adapter. Its result is one native signed byte count or error with errno: no
complete-read loop, automatic retry or getentropy-style size cap is added.
`GRND_NONBLOCK`, `GRND_RANDOM` and optional `GRND_INSECURE` retain native
availability and caller-owned flag/security decisions.

Both origins use nonblocking native controls for zero, small and larger views,
allow valid partial/error outcomes, inspect only successful returned prefixes,
and retain outside canaries and storage reuse. Invalid-flag errors are compared
with native C; no random-byte equality/statistics or deliberate blocking/entropy
depletion is used. Darwin absence is checked separately from actual Linux
execution. This provider still does not claim the entire header.

## Connected socket byte transfers

`sys/socket.h` now exposes `send` and `recv` through the same generic
`c-ext-bytes` contract as native `read` and `write`. `Size` preserves native
`size_t`, while `SignedSize` preserves `ssize_t`, including short results and
minus-one errors. A positive count is checked against the shared input or
exclusive output view before the call. A zero count accesses no bytes; it does
not promise that every socket type treats a zero-length receive as a sizing
query. Neither function retains caller storage or owns the descriptor.

Flags, status, errno and signal effects remain native. Sending is not an
implicit complete-write loop or a delivery guarantee. Receiving defines only
the successful returned prefix, and stream EOF remains zero. `MSG_PEEK`,
`MSG_WAITALL` and optional `MSG_DONTWAIT` retain the selected native integer
expressions. A complete-read request can still return a short result at EOF
or interruption. Nonblocking behavior can come from the owned descriptor's
`O_NONBLOCK` policy or a native per-call flag; no Wove scheduling policy is
introduced.

The installed bundled and equivalent project controls use only disjoint private
Unix stream socket pairs. They compare binary bytes (including NUL and 0xff),
raw counts and errno with direct C calls, keep prefix/suffix guards, preserve
input bytes, exercise an empty nonblocking receive, zero-length operations with
queued data, peek without consumption, a partial read, short `MSG_WAITALL` at
write shutdown, EOF and invalid descriptors. Ordinary and early returns close
all acquired descriptors once; forced setup exit after the first pair checks
partial cleanup. Fatal positive bounds cases hold no descriptors, and source
controls reject shared receive storage and a non-native count type. Existing
C11/C17/C23 and feature-profile matrices remain intact, with an optimized
address/undefined sanitizer context. The constant group separately selects the
three flags through the ordinary native availability/value controls.

This is a connected byte-transfer slice. `bind`, `connect`, `accept`, `sendto`
and `recvfrom` need separately declared address storage and length contracts;
`sendmsg`/`recvmsg` need nested message/vector and ancillary-data loans. Other
message flags have routing, out-of-band, record/datagram or ancillary-specific
behavior outside these stream controls. These are separate interface slices,
not a claim that every one requires a new compiler capability. The provider
retains its native target/availability behavior; Clang diagnoses actual selected
uses under the effective flags. Local execution evidence is Darwin; the existing
Linux header jobs supply Linux runtime evidence after integration.

[POSIX send contract](https://man7.org/linux/man-pages/man3/send.3p.html),
[POSIX receive contract](https://man7.org/linux/man-pages/man3/recv.3p.html),
[Darwin send reference](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/send.2.html),
[Darwin receive reference](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/recv.2.html).

## Checked socket-option storage

`getsockopt` and `setsockopt` borrow byte views through the existing
`c-ext-array` contract. For `u8`, an element count is the native byte count.
The getter takes canonical `SockLen` (`socklen_t`) through a mutable reference:
the caller initializes it to the available capacity, the input bound is checked
before native entry, and the original native slot receives the returned length.
The setter takes a shared prefix and a by-value `SockLen`. Both calls preserve
native status, errno and option semantics; neither retains storage nor owns the
descriptor. A present empty view is not a null sizing-query contract.

Option representations remain native. Integer clients can use an actual C
`int` object, its real `sizeof`, and direct standard `memcpy` calls to pack or
unpack a complete object. Decode only after a successful call and an exact
returned size; truncated results remain bytes. Do not assume integer width,
byte order or that a native enabled flag is normalized to one. The provider
adds no public per-width wrapper or unchecked scalar pointer/length interface.

The existing header runner builds bundled and equivalent project clients as
libraries, then compiles a C consumer with the same standard, feature and
sanitizer flags. Its `main` makes direct reference calls on independent private
Unix stream socket pairs; no C wrapper/helper functions or new probe are added.
The controls compare complete guarded buffers, original and returned native
lengths, raw status/errno, `SO_TYPE`, `SO_ERROR`, and `SO_KEEPALIVE` transitions.
They cover empty/short/complete capacities, single evaluation and source order,
unchanged shared input, failed calls, permission/type rejection, capacity traps
before native entry, live caller descriptors and normal/partial/early cleanup.

Address and message graphs, ancillary data, unions and callbacks remain separate
interfaces; option bytes do not supply those contracts. Native availability and
Clang diagnostics stay unchanged under C11/C17/C23 and the existing feature
profiles. Local runtime evidence is Darwin; the existing merged-master header
jobs provide Linux execution evidence after integration.

[POSIX getsockopt](https://www.man7.org/linux/man-pages/man3/getsockopt.3p.html),
[POSIX setsockopt](https://www.man7.org/linux/man-pages/man3/setsockopt.3p.html),
[Darwin getsockopt/setsockopt](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/getsockopt.2.html).

## Native TCP keepalive identifiers

`netinet/tcp.h` exposes optional `TCP_KEEPALIVE`, `TCP_KEEPIDLE`,
`TCP_KEEPINTVL` and `TCP_KEEPCNT` through its existing `i32` constant surface.
Each keeps the exact native C name and expression. Darwin's `TCP_KEEPALIVE`
and Linux's `TCP_KEEPIDLE` retain separate idle-selector identities; interval
and probe-count identifiers also retain each target's actual values.

The existing optional-member fixture and unchanged native constant oracle run
for both bundled and equivalent project providers in C11/C17/C23 feature
profiles. Shared structured Clang facts select available native macros. On the
measured Darwin SDK, the three Darwin keepalive identifiers are exposed in ISO
and extension profiles and hidden in strict POSIX/X/Open profiles; `TCP_KEEPIDLE`
is absent. Dedicated hidden-member builds preserve Clang's diagnostics. Linux
declarations are design evidence until the existing merged-master header matrix
supplies actual Linux runtime evidence. Original NODELAY/MAXSEG coverage stays
intact.

These are option identifiers. Socket option execution, other TCP option groups,
protocol records/bitfields, callbacks and retained buffers remain separate
interfaces. The slice adds no feature-flag override or public platform alias.

[Linux TCP options](https://man7.org/linux/man-pages/man7/tcp.7.html),
[Darwin keepalive meanings](https://developer.apple.com/documentation/network/tcp/keepalive(idletimeinseconds:count:intervalinseconds:)).

## Native Unix-domain address fields

`sys/un.h` exposes `Address` as the complete native `struct sockaddr_un`,
`Family` as `sa_family_t`, and `Length` as the unsigned-char representation of
the optional native `sun_len` field. `sun_path` uses canonical `stdio.Char`
and `([] Char (c-count))`. Its count comes from the actual inline member at a
checked access; no OS-specific capacity or public count macro is assumed.
Native construction and copies keep the complete object. Immediate indexing
retains the existing bounds, mutability, exact element and lifetime rules.

The ordinary bundled provider registry includes the new module. Equivalent
project and bundled declarations use the existing header shards under the same
C11/C17/C23 and feature contexts. Native consumers check the actual family,
every path byte, copy independence, optional length writes and the last valid
index. Sanitizer contexts and distinct native family/character type rejections
remain in that runner. Linux's absent `sun_len` is referenced only by its
explicit expected-failure build. No socket is created or used by these tests.

`SUN_LEN` remains absent: a shared `Address` does not prove a terminating NUL
within `sun_path`. The BSD macro's length excludes that NUL, while a portable
pathname address length includes it; the provider supplies neither a normalized
length nor a pathname policy. Address-taking socket operations, abstract
namespace handling and retained address lifetimes remain separate work.

[BSD Unix-domain address lengths](https://man.freebsd.org/cgi/man.cgi?manpath=FreeBSD+14.0-RELEASE&query=unix&sektion=4),
[Linux pathname and address-length rules](https://www.man7.org/linux/man-pages/man7/unix.7.html).
