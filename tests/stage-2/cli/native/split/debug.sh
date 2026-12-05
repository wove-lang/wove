#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

. "$WOVE_RECIPE_FIXTURES/check.sh"
export WOVE_CLANG_LIBRARY_READ_ONLY=1
receipts="$fixtures/../../../../support/native/debug_receipts.py"

# A genuine foreign frontend may let Clang provide a complete bundle within its own link.
"$compiler" build library.wove --clear-cflags '--cflag=-Iconfigured headers' \
	--define=WOVE_REQUIRED_MACRO=40 '--link=caller helper.c' --debug --cflag=-g --lto=thin >compile.out 2>compile.err
test ! -s compile.out
test ! -s compile.err
test ! -x libforeign
set -- .wovec-cache/debug/libforeign/bin/.wovec-bin.*/sources/program.dSYM
test "$#" = 1
foreign_bundle=$1
test -s "$foreign_bundle/Contents/Resources/DWARF/program"
lldb --batch -o "target symbols add \"$foreign_bundle\"" -o 'image lookup -v -n Answer' libforeign >lldb.out
grep -F 'CompileUnit:' lldb.out >/dev/null
grep -F 'LineEntry:' lldb.out >/dev/null
run42 ./consumer

# Generated-only object links retain local debug objects instead of manufacturing a portable dSYM.
for mode in default thin full; do
	: >"$WOVE_CLANG_LOG"
	set -- "$compiler" build local-library.wove --debug --cflag=-g
	if [ "$mode" != default ]; then set -- "$@" "--lto=$mode"; fi
	"$@" >compile.out 2>compile.err
	test ! -s compile.out
	test ! -s compile.err
	test ! -x liblocal
	# Published link operands and the complete inventory identify this invocation's retained objects and sources.
	objects=$("$python" "$receipts" retained "$WOVE_CLANG_LOG")
	object=$("$python" "$receipts" object "$objects")
	owner=$(dirname "$objects")
	test ! -e "$owner/sources/program.dSYM"
	case "$mode" in thin) test -d "$objects/link-debug.o" ;; full) test -s "$objects/link-debug.o" ;; esac
	lldb --batch -o 'image lookup -v -n Answer' liblocal >lldb.out
	grep -F 'CompileUnit:' lldb.out >/dev/null
	grep -F 'LineEntry:' lldb.out >/dev/null
	! grep -F -- '-print-prog-name=dsymutil' "$WOVE_CLANG_LOG"
	native -std=c11 local-consumer.c ./liblocal "-Wl,-rpath,$PWD" -o local-consumer
	run42 ./local-consumer
done

# A successful serial baseline supplies the exact unit inventory for the compile-side fault below.
: >"$WOVE_CLANG_LOG"
"$compiler" build local-library.wove --debug --cflag=-g --jobs 1 >compile.out 2>compile.err
test ! -s compile.out
test ! -s compile.err
test ! -x liblocal
fault_objects=$("$python" "$receipts" retained "$WOVE_CLANG_LOG")
"$python" "$receipts" object "$fault_objects" >/dev/null
"$python" "$actions" --snapshot "$fixtures/snapshot-local.jsonc" before.json
cp -R "$foreign_bundle" outside.dSYM
cp "$object" outside.dSYM/retained-object
"$python" "$actions" --snapshot "$fixtures/snapshot-outside.jsonc" outside-before.json

# A compile-side replacement must never let per-object cleanup traverse an unowned directory.
"$python" "$receipts" last-compile "$fault_objects" "$fixtures/mutate-compile-directory-symlink.jsonc" >compile-fault.json
mkdir compile-witness
: >"$WOVE_CLANG_LOG"
actual=0
WOVE_CLANG_AFTER_SUCCESS="@$PWD/compile-fault.json" \
	"$compiler" build local-library.wove --debug --cflag=-g --jobs 1 >compile.out 2>compile.err || actual=$?
test "$actual" = 1
test ! -s compile.out
set -- compile-witness/.wovec-bin.*
test "$#" = 1
test -d "$1"
test ! -L "$1"
"$python" "$actions" --json compile.err "$fixtures/compile-fault-failure.jsonc"
"$python" "$actions" --calls "$fixtures/compile-fault-calls.jsonc"
"$python" "$actions" --snapshot "$fixtures/snapshot-local.jsonc" after.json
cmp before.json after.json
"$python" "$actions" --snapshot "$fixtures/snapshot-outside.jsonc" outside-after.json
cmp outside-before.json outside-after.json

# Corrupted retained objects, ownership boundaries and bundles fail before changing prior artifacts.
for scenario in object-missing object-symlink directory-symlink source-occupied bundle-symlink; do
	actual=0
	WOVE_CLANG_AFTER_SUCCESS="@$fixtures/mutate-$scenario.jsonc" \
		"$compiler" build local-library.wove --debug --cflag=-g >compile.out 2>compile.err || actual=$?
	test "$actual" = 1
	test ! -s compile.out
	"$python" "$actions" --json compile.err "$fixtures/symbol-output-failure.jsonc"
	"$python" "$actions" --snapshot "$fixtures/snapshot-local.jsonc" after.json
	cmp before.json after.json
	"$python" "$actions" --snapshot "$fixtures/snapshot-outside.jsonc" outside-after.json
	cmp outside-before.json outside-after.json
	test -z "$(find . -maxdepth 1 -name '.wovec-bin.*' -print)"
done

# Existing shared-library publication rejection retains every prior native and source artifact.
actual=0
"$compiler" build local-library.wove --debug --cflag=-g --cflag=-c >compile.out 2>compile.err || actual=$?
test "$actual" = 1
test ! -s compile.out
"$python" "$actions" --snapshot "$fixtures/snapshot-local.jsonc" after.json
cmp before.json after.json

# A later prepared-entry failure must discard earlier new owners without touching either old image.
mkdir group
cp "$fixtures/group-main.wove" group/first.wove
cp "$fixtures/group-main.wove" group/second.wove
cp "$fixtures/group-project.jsonc" group/wovec.jsonc
cd group
WOVE_CLANG_LOG="$PWD/clang.jsonl"
export WOVE_CLANG_LOG
"$compiler" build --debug >compile.out 2>compile.err
test ! -s compile.out
test ! -s compile.err
"$python" "$actions" --snapshot "$fixtures/snapshot-group.jsonc" before.json
cp "$fixtures/group-invalid.wove" second.wove
: >"$WOVE_CLANG_LOG"
actual=0
"$compiler" build --debug >compile.out 2>compile.err || actual=$?
test "$actual" != 0
test ! -s compile.out
"$python" "$actions" --json compile.err "$fixtures/group-failure.jsonc"
"$python" "$actions" --calls "$fixtures/calls-group.jsonc"
"$python" "$actions" --snapshot "$fixtures/snapshot-group.jsonc" after.json
cmp before.json after.json
run42 ./first
run42 ./second

# An existing reservation grants no ownership, and must never receive relocated private sources.
cd ..
WOVE_CLANG_LOG="$PWD/clang.jsonl"
export WOVE_CLANG_LOG
: >"$WOVE_CLANG_LOG"
actual=0
WOVE_CLANG_AFTER_SUCCESS="@$fixtures/mutate-reservation.jsonc" \
	"$compiler" build local-library.wove --debug --cflag=-g >compile.out 2>compile.err || actual=$?
test "$actual" = 1
test ! -s compile.out
"$python" "$actions" --json compile.err "$fixtures/reservation-failure.jsonc"
"$python" "$actions" --calls "$fixtures/calls-reservation.jsonc"
# Exactly one new unowned empty directory remains; none of our source or object files may enter it.
set -- .wovec-cache/debug/liblocal/bin/.wovec-bin.*
empty=0
for owner do
	if [ -z "$(ls -A "$owner")" ]; then empty=$((empty + 1)); empty_owner=$owner; fi
done
test "$empty" = 1
test ! -L "$empty_owner"
rmdir "$empty_owner"
"$python" "$actions" --snapshot "$fixtures/snapshot-local.jsonc" after.json
cmp before.json after.json
test -z "$(find . -maxdepth 1 -name '.wovec-bin.*' -print)"
