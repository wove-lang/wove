#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu
python=$1
compiler=$2
fixtures=$(cd "$(dirname "$3")" && pwd -P)
workspace=$(mktemp -d)
trap 'rm -rf "$workspace"' EXIT
cd "$workspace"
workspace=$(pwd -P)
target="build with space=debug/program"
output=$(dirname "$target")
cache="$output/.wovec-cache/debug/$(basename "$target")/bin"
tab=$(printf '\t')

# Record Clang's input with the same wrapper used by the native manifests.
cp "$fixtures/../bin/clang-probe.py" "$workspace/clang probe"
chmod +x "$workspace/clang probe"
CLANG="$workspace/clang probe"
WOVE_CLANG_LOG="$workspace/clang.jsonl"
WOVE_CLANG_CAPTURE_UNIT="$workspace/clang-input"
WOVE_REAL_CLANG=$("$python" -c '
import json
import os
import shlex

print(json.dumps([os.environ.get("WOVE_TEST_CLANG", "clang"),
    "-std=c11", *shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))]))
')
export CLANG WOVE_CLANG_LOG WOVE_CLANG_CAPTURE_UNIT WOVE_REAL_CLANG
WOVE_RECIPE_COMPILER=$compiler
export WOVE_RECIPE_COMPILER
actions="$fixtures/../host_actions.py"
receipts="$fixtures/../../../../support/native/debug_receipts.py"

# Compare names, inode identities, and file bytes without directory timestamps.
snapshot() (
	cd "$output"
	find . -exec ls -di {} + | LC_ALL=C sort
	find . -type f -exec cksum {} + | LC_ALL=C sort
)

# Resolve each debugger symbol through the published executable and its retained objects.
check_sources() {
	[ "$(uname -s)" = Darwin ] || return 0
	binary=$1
	sources=$2
	test ! -e "$sources/program.dSYM"
	"$python" "$receipts" sources "$binary" "$sources"
}

retained=
# Run each manifest row against the same output while changing the input fixture.
while IFS="$tab" read -r label input status diagnostic program publication first second tool dependency; do
	case "$label" in ''|'#'*) continue ;; esac
	cp "$fixtures/$input" main.wove
	rm -f "$WOVE_CLANG_CAPTURE_UNIT".*.json
	: >"$WOVE_CLANG_LOG"
	unset WOVE_CLANG_STATUS WOVE_CLANG_DEPENDENCY WOVE_CLANG_LINK_TARGET WOVE_CLANG_STDOUT
	[ "$tool" = - ] || export WOVE_CLANG_STATUS="$tool"
	[ "$dependency" = - ] || export WOVE_CLANG_DEPENDENCY="$dependency"
	set -- "$compiler" build --jobs 1 main.wove --debug -o "$target"
	# Expand a retained-path operand after observing the previous build directory.
	for argument in "$first" "$second"; do
		case "$argument" in
			-) continue ;;
			*'{retained}'*) argument="${argument%%\{retained\}*}$retained${argument#*\{retained\}}" ;;
		esac
		set -- "$@" "$argument"
	done
	# Save the earlier executable before installing a replacement.
	if [ "$publication" = install ] && [ -n "$retained" ]; then
		cp -p "$target" previous-program
		previous=$retained
	fi
	actual=0
	"$@" >compile.out 2>compile.err || actual=$?
	test "$actual" = "$status" || { cat compile.err >&2; exit 1; }
	test ! -s compile.out
	# A failing tool can write its own stderr before the driver's JSON record.
	if [ "$diagnostic" = - ]; then
		test ! -s compile.err
	else
		tail -n 1 compile.err | "$python" -c 'import json, sys; assert json.load(sys.stdin)["code"] == int(sys.argv[1])' "$diagnostic" || { cat compile.err >&2; exit 1; }
	fi
	stage=$("$python" "$receipts" stage "$WOVE_CLANG_LOG")
	test ! -e "$stage"
	# A success installs the captured bytes. A failure preserves the complete snapshot.
	if [ "$publication" = install ]; then
		retained=$("$python" "$receipts" retained "$WOVE_CLANG_LOG")
		"$python" "$receipts" same "$WOVE_CLANG_CAPTURE_UNIT" "$retained"
		snapshot >before
	else
		"$python" "$receipts" different "$WOVE_CLANG_CAPTURE_UNIT" "$retained"
		snapshot >after
		cmp before after
	fi
	actual=0
	"$target" >run.out 2>run.err || actual=$?
	test "$actual" = "$program"
	test ! -s run.out
	test ! -s run.err
	check_sources "$target" "$retained"
done <"$fixtures/$(basename "$3")"

# The replacement has its own source path and the older executable still resolves.
test "$retained" != "$previous"
check_sources previous-program "$previous"

# A complete-looking bundle produced during compilation must fail before linking.
if [ "$(uname -s)" = Darwin ]; then
	: >"$WOVE_CLANG_LOG"
	actual=0
	WOVE_CLANG_STATUS=0 WOVE_CLANG_DEPENDENCY=wove_runtime.h WOVE_CLANG_PRECREATE_BUNDLE=1 \
		"$compiler" build --jobs 1 main.wove --debug -o "$target" >compile.out 2>compile.err || actual=$?
	test "$actual" = 1 || { cat compile.err >&2; exit 1; }
	test ! -s compile.out
	"$python" "$actions" --json compile.err "$fixtures/precreated-bundle-failure.jsonc"
	"$python" "$actions" --calls "$fixtures/precreated-bundle-calls.jsonc"
	! grep -F -- '-print-prog-name=dsymutil' "$WOVE_CLANG_LOG"
	snapshot >after
	cmp before after
	test -z "$(find "$output" -maxdepth 1 -name '.wovec-bin.*' -print)"
fi

# No target observation or release mode may introduce an explicit symbol-tool lookup.
if [ "$(uname -s)" = Darwin ]; then
	# Synthetic target observations exercise the guard only; these are host-built images.
	for selected in linux unknown; do
		case "$selected" in
			linux) WOVE_CLANG_TARGET_OUTPUT=' "clang" "-cc1" "-triple" "x86_64-unknown-linux-gnu"
' ;;
			unknown) WOVE_CLANG_TARGET_OUTPUT='unavailable target observation
' ;;
		esac
		export WOVE_CLANG_TARGET_OUTPUT
		: >"$WOVE_CLANG_LOG"
		"$compiler" build --jobs 1 main.wove --debug -o "guard-$selected" >compile.out 2>compile.err
		test ! -s compile.out
		test ! -s compile.err
		! grep -F -- '-print-prog-name=dsymutil' "$WOVE_CLANG_LOG"
	done
	unset WOVE_CLANG_TARGET_OUTPUT
	: >"$WOVE_CLANG_LOG"
	"$compiler" build --jobs 1 main.wove --release -o guard-release >compile.out 2>compile.err
	test ! -s compile.out
	test ! -s compile.err
	! grep -F -- '-print-prog-name=dsymutil' "$WOVE_CLANG_LOG"
fi

# The generated compilation database survives the later object link.
if [ "$(uname -s)" = Darwin ]; then
	sed "s|caller db.json|$workspace/caller db.json|" "$fixtures/../protection/clang-deps.rsp" >debug-flags.rsp
	: >"$WOVE_CLANG_LOG"
	"$compiler" build --jobs 1 main.wove --debug --cflag=-g --cflag=@"$workspace/debug-flags.rsp" -o database/program >compile.out 2>compile.err
	test ! -s compile.out
	test ! -s compile.err
	database_sources=$("$python" "$receipts" retained "$WOVE_CLANG_LOG")
	"$python" "$receipts" database 'caller db.json' "$database_sources"
	check_sources database/program "$database_sources"
fi

# Both LTO modes retain real linker debug-map objects at their recorded stable paths.
if [ "$(uname -s)" = Darwin ]; then
	for lto in thin full; do
		: >"$WOVE_CLANG_LOG"
		"$compiler" build --jobs 1 main.wove --debug --lto="$lto" -o "lto-$lto/program" >compile.out 2>compile.err
		test ! -s compile.out
		test ! -s compile.err
		lto_sources=$("$python" "$receipts" retained "$WOVE_CLANG_LOG")
		check_sources "lto-$lto/program" "$lto_sources"
		case "$lto" in thin) test -d "$lto_sources/link-debug.o" ;; full) test -s "$lto_sources/link-debug.o" ;; esac
		"$python" "$actions" --values lto.json mode "$lto"
		"$python" "$actions" --calls "$fixtures/lto-calls.jsonc" lto.json
	done
fi
