<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Signal native contexts

`pthread_kill` imports canonical `pthread.Thread`. Its native pthread prerequisite
also supplies Darwin's `sigset_t` in strict ANSI mode. The five existing
`*-native-hidden` controls therefore compile selected native bindings and retain
Clang's unavailable-function error, rather than expecting the typedef to be absent.
They cover both provider origins without granting the hidden functions visibility.

`set-native-unavailable.wove` is specific to those Darwin native-call checks,
where `SignalSet` is a scalar. The original `set-unavailable.wove` stays an
import-only admission control for Linux ISO profiles, where `SignalSet` is a
native record. It checks declared Wove imports without constructing a signal
set or claiming the hidden C functions can be called.

`set-isolated-hidden.wove` separately retains the exact E72 representation-failure
contract for a signal-only user bridge without that prerequisite. The native
`sigset_t` error and authored type location remain checked in every C mode.

The live-thread fixture uses only `pthread_self` and signal zero. It compares raw
status and errno with native C without delivering a signal, creating a thread or
registering a Wove callback.
