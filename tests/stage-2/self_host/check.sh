#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu

make=$1
work=$(mktemp -d "$2/self-host-check.XXXXXX")
version=$(cat "$3")
source_root=$(pwd -P)
python=$4
shift 4
trap 'rm -rf -- "$work"' 0
trap 'exit 1' HUP INT TERM

project="$work/project"
mkdir "$project"
cp -R Makefile stage-1 stage-2 runtime tools wovec.jsonc "$project/"
# Stage the same library sources that Make tracks for the compiler.
for input in "$@"; do
	mkdir -p "$project/$(dirname "$input")"
	cp "$input" "$project/$input"
done
# Make reads the seed manifest while loading targets, including for an all build.
mkdir -p "$project/tests/stage-1"
cp tests/stage-1/cases.tsv "$project/tests/stage-1/"
# Make also reads the native header group inventory while loading ordinary build targets.
header_groups=tests/stage-2/cli/native/headers/targets.tsv
mkdir -p "$project/$(dirname "$header_groups")"
cp "$header_groups" "$project/$header_groups"
# Keep the independent fixture entries used by the incremental checks.
for entry in tests/stage-2/hashing/base62.wove tests/stage-2/json/utf8.wove tests/support/ast/live.wove; do
	mkdir -p "$project/$(dirname "$entry")"
	cp "$entry" "$project/$entry"
done

# Stage the complete general-fixture closure before recording unchanged-build timestamps.
cp -R "$source_root/tests/." "$project/tests/"

output=custom-output
fixture="$output/stage-2/hashing/base62"
native_import=stage-2/clang/values.wove
seed_import=stage-2/source/scan.wove
asset=runtime/templates/clang/probe_header.tmpl.h
native_unit=stage-2/.wovec-cache/default/wovec/bin/modules
full_unit=.wovec-cache/release/wovec/bin/modules
self_host_unit=stage-2/.wovec-cache/release/wovec-self-hosted/bin/modules
retained_checks="$source_root/tests/support/native/retained.py"
products="stage-1/wovec.c stage-1/wovec $native_unit stage-2/wovec $full_unit wovec $self_host_unit stage-2/wovec-self-hosted stage-2/hashing/base62"

# Keep the version and output paths fixed while changing only source input bytes.
build() {
	"$make" -s "BUILD_DIR=$output" "WOVEC_BUILD_VERSION=$version" "$@"
}

# Check live-source adoption and byte parity between two complete compiler generations.
check_live_build() {
	test ! -e "$output/self-host-source"
	"$output/wovec" build --release stage-2/wovec.wove -o "$output/stage-2/wovec-self-hosted"
	"$python" "$source_root/tests/support/native/compare.py" "$output/$full_unit/modules.json" "$output/$self_host_unit/modules.json"
}

# Record both artifact bytes and timestamps before a rebuild.
save_products() {
	# Preserve relative product paths in the comparison tree.
	for product in $products; do
		mkdir -p "$work/before/$(dirname "$product")"
		rm -rf "$work/before/$product"
		cp -Rp "$output/$product" "$work/before/$product"
	done
}

# Reject any artifact change during an unchanged rerun.
check_unchanged() {
	# Compare freshness in both directions to detect any timestamp change.
	for product in $products; do
		before="$work/before/$product"
		after="$output/$product"
		"$python" "$retained_checks" same "$before" "$after"
	done
}

cd "$project"
build all "$fixture"
test ! -e "$output/stage-2/source_scan"
check_live_build
# Custom builds must select their own version file while leaving the ordinary default absent.
test ! -e build/version.txt
expected="wovec 0.0.$version"
mv "$output/version.txt" "$work/selected-version"
# Every compiler already owns its version bytes and can run after the selected file is removed.
for compiler in stage-1/wovec stage-2/wovec wovec; do
	test "$("$output/$compiler" --version)" = "$expected"
done
mv "$work/selected-version" "$output/version.txt"

# Direct profile invocations must read live source edits before another Make invocation.
"$python" - "$output/wovec" <<'PYTHON'
import json
import os
from pathlib import Path
import subprocess
import sys

path = Path("stage-2/wovec.wove")
original = path.read_bytes()
stamp = path.stat()
# Removing the live outer delimiter must be diagnosed through both implicit entry commands.
try:
    closing = original.rindex(b")")
    path.write_bytes(original[:closing] + original[closing + 1:])
    for arguments in (("check",), ("build", "--release")):
        result = subprocess.run([sys.argv[1], *arguments], capture_output=True, timeout=60)
        assert result.returncode == 1 and not result.stdout, result
        diagnostic = json.loads(result.stderr)
        assert diagnostic["code"] == 9, diagnostic
        assert diagnostic["location"]["file"] == str(path), diagnostic
# Keep both the source bytes and Make's freshness checks intact for the incremental scenarios.
finally:
    path.write_bytes(original)
    os.utime(path, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
PYTHON

save_products
build all "$fixture"
check_unchanged

# Separate the source edit from the last build even on Make with whole-second times.
sleep 1
printf '\n' >> "$native_import"
build all "$fixture"
check_live_build
# A transitive native edit must rebuild all compiler generations and the standalone fixture.
for product in $products; do
	"$python" "$retained_checks" newer "$output/$product" "$work/before/$product"
done

save_products
sleep 1
printf '\n' >> "$seed_import"
printf '\n' >> "$asset"
build all "$fixture"
check_live_build
# Both the seed generation and the native generations should be fresh from the live inputs.
for product in $products; do
	"$python" "$retained_checks" newer "$output/$product" "$work/before/$product"
done
save_products
build all "$fixture"
check_unchanged

# A new nested module with an old timestamp must reach source checks and invalidate the live compiler inventory.
added=stage-2/incremental/nested/input.wove
sleep 1
mkdir -p "$(dirname "$added")"
cp stage-2/text/boolean.wove "$added"
touch -t 200001010000 "$added"
build -n test-stage-2-source > "$work/source-plan"
sed -n '/check_streams[.]py/,$p' "$work/source-plan" | grep -Fq " $added "
cp -p "$output/stage-1/wovec.c" "$work/inventory-before.c"
build "$output/stage-1/wovec.c"
test -n "$(find "$output/stage-1/wovec.c" -newer "$work/inventory-before.c")"

# Removing the input also invalidates the compiler inventory through its parent directory.
sleep 1
rm "$added"
cp -p "$output/stage-1/wovec.c" "$work/inventory-before.c"
build "$output/stage-1/wovec.c"
test -n "$(find "$output/stage-1/wovec.c" -newer "$work/inventory-before.c")"

# Exercise the changed general-fixture recipes against their actual public outputs.
. "$source_root/tests/stage-2/self_host/fixtures.sh"
