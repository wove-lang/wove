#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

. "$WOVE_RECIPE_FIXTURES/check.sh"

# Fail only after a real successful compile or link has exercised the retained owner.
fail_build() {
	: >"$WOVE_CLANG_LOG"
	actual=0
	WOVE_CLANG_AFTER_SUCCESS="@$fixtures/$1" "$compiler" build main.wove --debug \
		--clear-cflags --cflag=-g '--cflag=-Iconfigured headers' \
		--define=WOVE_REQUIRED_MACRO=40 '--link=caller helper.c' -o program \
		>compile.out 2>compile.err || actual=$?
	test "$actual" = "${2:-17}"
	test ! -s compile.out
	"$python" "$actions" --json compile.err "$fixtures/${3:-context-status-failure.jsonc}"
}

# An absent debug namespace must disappear completely after a failed first compilation.
"$python" "$actions" --snapshot "$fixtures/snapshot-parents.jsonc" parents-before.json
fail_build mutate-parents-compile.jsonc 17 parents-compile-failure.jsonc
"$python" "$actions" --calls "$fixtures/calls-parents-compile.jsonc"
"$python" "$actions" --snapshot "$fixtures/snapshot-parents.jsonc" parents-after.json
cmp parents-before.json parents-after.json

# Preexisting parent directories and caller entries retain their original identities and bytes.
mkdir .wovec-cache/debug
printf '%s\n' 'caller-owned debug marker' >.wovec-cache/debug/keep
"$python" "$actions" --snapshot "$fixtures/snapshot-parents.jsonc" parents-before.json
fail_build mutate-parents-compile.jsonc 17 parents-compile-failure.jsonc
"$python" "$actions" --snapshot "$fixtures/snapshot-parents.jsonc" parents-after.json
cmp parents-before.json parents-after.json

# A genuine successful link followed by a failed receipt uses the same bounded rollback.
fail_build mutate-parents-link.jsonc
"$python" "$actions" --calls "$fixtures/calls-parents-link.jsonc"
"$python" "$actions" --snapshot "$fixtures/snapshot-parents.jsonc" parents-after.json
cmp parents-before.json parents-after.json
rm .wovec-cache/debug/keep
rmdir .wovec-cache/debug

# Substitute the debug namespace after the unique real link and verify cleanup preserves the outside tree.
mkdir -p outside/program/bin
printf '%s\n' 'outside sentinel' >outside/keep
"$python" "$actions" --snapshot "$fixtures/snapshot-parents-outside.jsonc" outside-before.json
fail_build mutate-parents-substitution.jsonc 1 parents-publication-failure.jsonc
"$python" "$actions" --snapshot "$fixtures/snapshot-parents-outside.jsonc" outside-after.json
cmp outside-before.json outside-after.json
test -L .wovec-cache/debug
test -d .wovec-cache/debug.parked
test -z "$(find .wovec-cache/debug.parked -mindepth 1 -print)"
test -z "$(find . -maxdepth 1 -name '.wovec-bin.*' -print)"

# Repeated retirement under a small descriptor budget proves close-on-exec capture and idempotent close.
mkdir owner-project
ln -s "$fixtures/../../../../support/native/library.jsonc" owner-project/wovec.jsonc
(cd owner-project && "$compiler" build "$fixtures/parents-owner.wove" --clear-cflags --cflag=-O1 \
	--cflag=-fno-inline-functions -o ../parents-owner)
(ulimit -n 64; run42 ./parents-owner "$PWD/owned/a/b/owner")
test ! -e owned

# Descriptor exhaustion after several exclusive mkdir calls rolls the entire partial prefix back.
deep=$PWD/deep
for component in $(seq 1 80); do deep=$deep/level; done
(ulimit -n 32; run42 ./parents-owner "$deep/owner" failure)
test ! -e deep
