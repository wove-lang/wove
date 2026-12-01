#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu

make=$1
work=$(mktemp -d "$2/self-host-check.XXXXXX")
version=$(cat "$3")
source_root=$(pwd -P)
python=${4:-python3}
trap 'rm -rf -- "$work"' 0
trap 'exit 1' HUP INT TERM

project="$work/project"
mkdir "$project"
cp -R Makefile stage-1 stage-2 runtime tools wovec.jsonc "$project/"
# Make reads the seed manifest while loading targets, including for an all build.
mkdir -p "$project/tests/stage-1"
cp tests/stage-1/cases.tsv "$project/tests/stage-1/"
# Make also reads the native header group inventory while loading ordinary build targets.
header_groups=tests/stage-2/cli/native/headers/targets.tsv
mkdir -p "$project/$(dirname "$header_groups")"
cp "$header_groups" "$project/$header_groups"
# Keep the native fixture entry beside the archived test inputs.
numbered_entry=tests/stage-2/numbered_units/bridges/check.wove
mkdir -p "$project/$(dirname "$numbered_entry")"
cp "$numbered_entry" "$project/$numbered_entry"

# Keep the independent fixture entries used by the incremental checks.
for entry in tests/stage-2/hashing/fnv1a.wove tests/stage-2/json/utf8.wove tests/support/ast/live.wove; do
	mkdir -p "$project/$(dirname "$entry")"
	cp "$entry" "$project/$entry"
done

output=custom-output
numbered="$output/stage-2/numbered-headers"
native_import=stage-2/clang/values.wove
seed_import=stage-2/source/scan.wove
asset=stage-2/clang/templates/probe_header.tmpl.h
native_unit=stage-2/.wovec-cache/default/wovec/bin/main.c
products="stage-1/wovec.c stage-1/wovec $native_unit stage-2/wovec wovec stage-2/numbered-headers"

# Keep the version and output paths fixed while changing only source input bytes.
build() {
	"$make" -s "BUILD_DIR=$output" "WOVEC_BUILD_VERSION=$version" "$@"
}

# Check live-source adoption and byte parity between the two native generations.
check_live_build() {
	test ! -e "$output/self-host-source"
	cmp "$output/$native_unit" "$output/.wovec-cache/release/wovec/bin/main.c"
}

# Record both artifact bytes and timestamps before a rebuild.
save_products() {
	# Preserve relative product paths in the comparison tree.
	for product in $products; do
		mkdir -p "$work/before/$(dirname "$product")"
		cp -p "$output/$product" "$work/before/$product"
	done
}

# Reject any artifact change during an unchanged rerun.
check_unchanged() {
	# Compare freshness in both directions to detect any timestamp change.
	for product in $products; do
		before="$work/before/$product"
		after="$output/$product"
		cmp "$before" "$after"
		test -z "$(find "$before" -newer "$after")"
		test -z "$(find "$after" -newer "$before")"
	done
}

cd "$project"
build all "$numbered"
test ! -e "$output/stage-2/source_scan"
# Supply the test-only probe and its local helper for later scanner and native fixture checks.
cp "$source_root/tests/stage-2/source_scan.wove" "$source_root/tests/stage-2/source_scan.probe.c" \
	"$source_root/tests/stage-2/binding_blocks.wove" "$source_root/tests/stage-2/emit_source_probe.py" tests/stage-2/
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
    for arguments in (("cc", "--check"), ("bin", "--release")):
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
build all "$numbered"
check_unchanged

# Separate the source edit from the last build even on Make with whole-second times.
sleep 1
printf '\n' >> "$native_import"
build all "$numbered"
check_live_build
# A transitive native edit must rebuild all compiler generations and the numbered fixture.
for product in $products; do
	test -n "$(find "$output/$product" -newer "$work/before/$product")"
done

save_products
sleep 1
printf '\n' >> "$seed_import"
printf '\n' >> "$asset"
build all "$numbered"
check_live_build
# Both the seed generation and the native generations should be fresh from the live inputs.
for product in $products; do
	test -n "$(find "$output/$product" -newer "$work/before/$product")"
done
save_products
build all "$numbered"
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

# The native fixture tracks its transitive source and its template independently.
live=stage-2/ast/live
live_import=stage-2/clang/query.wove
products="$live $live.c $live.c.d"
build "$output/$live"
save_products
# The sidecar can be written after the C output without making the fixture stale.
build -W "$output/$live.c.d" "$output/$live"
check_unchanged
sleep 1
printf '\n' >> "$live_import"
build "$output/$live"
test -n "$(find "$output/$live.c" -newer "$work/before/$live.c")"

# Add an embed in a new directory and require it to appear in the discovered inputs.
new_asset=stage-2/clang/incremental/nested/probe_header.tmpl.h
mkdir -p "$(dirname "$new_asset")"
cp "$asset" "$new_asset"
sleep 1
sed 's|/clang/templates/|/clang/incremental/nested/|g' stage-2/c/probe.wove > "$work/probe"
cp "$work/probe" stage-2/c/probe.wove
build "$output/$live"
grep -Fq "$new_asset" "$output/$live.c.d"

save_products
sleep 1
printf '\n' >> "$new_asset"
build "$output/$live"
! cmp -s "$output/$live.c" "$work/before/$live.c"

# Missing inputs must retain the previous executable and generated pair.
save_products
mv "$live_import" "$work/live-import"
if build "$output/$live" > "$work/live-failure" 2>&1; then
	printf 'live Clang fixture accepted a missing import\n' >&2
	exit 1
fi
grep -q '^tests/support/ast/live.wove error ' "$work/live-failure"
check_unchanged
mv "$work/live-import" "$live_import"

mv "$new_asset" "$work/live-template"
if build "$output/$live" > "$work/live-failure" 2>&1; then
	printf 'live Clang fixture accepted a missing embed\n' >&2
	exit 1
fi
grep -q '^stage-2/c/probe.wove error ' "$work/live-failure"
check_unchanged
mv "$work/live-template" "$new_asset"

# Add a dependency to an existing import without changing Make's source inventory.
scanner="$output/stage-2/source_scan"
scanner_unit="$scanner.c"
scanner_deps="$scanner_unit.d"
scanner_provider='tests/stage-2/new/nested/scanner provider.wove'
scanner_importer=stage-2/source/expectations.wove
absolute=$(pwd -P)

# Insert one import into the scanner's already reachable module in the disposable tree.
add_scanner_import() {
	sed "/(use wove-file \".\\/scan.wove\"/i\\
	(use wove-file \"../../$1\" (only))
" "$scanner_importer" > "$work/scanner-importer"
	cp "$work/scanner-importer" "$scanner_importer"
}

# A missing active path must reach the seed and leave both previous products intact.
check_missing_scanner_import() {
	# The same sidecar must work with an absolute BUILD_DIR.
	if build "BUILD_DIR=$absolute/$output" "$absolute/$scanner_unit" > "$work/scanner-failure" 2>&1; then
		printf 'scanner accepted a missing transitive import\n' >&2
		exit 1
	fi
	grep -q "^$scanner_importer:[0-9]" "$work/scanner-failure"
	cmp "$scanner_unit" "$work/scanner-before"
	cmp "$scanner_deps" "$work/scanner-deps-before"
	test -z "$(find "$scanner_unit" -newer "$work/scanner-before")"
	test -z "$(find "$scanner_deps" -newer "$work/scanner-deps-before")"
}

# A build made before dependency files existed can recreate the sidecar.
mv "$scanner_deps" "$work/old-scanner-deps"
build "$scanner_unit"
cmp "$scanner_deps" "$work/old-scanner-deps"

mkdir -p "$(dirname "$scanner_provider")"
cp stage-2/c/identifiers.wove "$scanner_provider"
sleep 1
# The inserted declarations must shift a probe call's C name without breaking the executable.
old_scanner_alias=$(grep '^#define run_scalar_graph ' "$scanner_unit")
add_scanner_import "$scanner_provider"
build "$scanner"
"$scanner"
new_scanner_alias=$(grep '^#define run_scalar_graph ' "$scanner_unit")
test "$old_scanner_alias" != "$new_scanner_alias"
grep -Fq 'tests/stage-2/new/nested/scanner\ provider.wove' "$scanner_deps"

# Editing the discovered provider must regenerate C through the saved dependency.
cp -p "$scanner_unit" "$work/scanner-before"
sleep 1
cp stage-2/text/boolean.wove "$scanner_provider"
build "$scanner_unit"
test -n "$(find "$scanner_unit" -newer "$work/scanner-before")"
! cmp -s "$scanner_unit" "$work/scanner-before"

# An unchanged scan keeps both products, and a missing import preserves them on failure.
cp -p "$scanner_unit" "$work/scanner-before"
cp -p "$scanner_deps" "$work/scanner-deps-before"
build "$scanner_unit"
mv "$scanner_provider" "$work/scanner-provider"
check_missing_scanner_import

# Deduplicating the linked provider in C must still track both active import paths.
scanner_alias=tests/stage-2/new/nested/alias.wove
mv "$work/scanner-provider" "$scanner_provider"
ln "$scanner_provider" "$scanner_alias"
sleep 1
add_scanner_import "$scanner_alias"
build "$scanner_unit"
grep -Fq "$scanner_alias" "$scanner_deps"
cp -p "$scanner_unit" "$work/scanner-before"
cp -p "$scanner_deps" "$work/scanner-deps-before"
mv "$scanner_alias" "$work/scanner-hardlink"
check_missing_scanner_import

# Generate two utility dependency files and verify an unchanged parallel rebuild.
hash=stage-2/hashing/fnv1a
json=stage-2/json/utf8
hash_products="$hash $hash.c $hash.c.d"
json_products="$json $json.c $json.c.d"
products="$hash_products $json_products"
build "$output/$hash" "$output/$json"
save_products
build "$output/$hash" "$output/$json"
check_unchanged

# Add a transitive hashing import below a directory that Make has never seen.
utility_importer=stage-2/hashing/fnv1a.wove
utility_provider=stage-2/hashing/incremental/nested/provider.wove
mkdir -p "$(dirname "$utility_provider")"
cp stage-2/text/boolean.wove "$utility_provider"
sleep 1
sed '/(let fnv1a_seed/i\
	(use wove-file "./incremental/nested/provider.wove" (only))
' "$utility_importer" > "$work/utility-importer"
cp "$work/utility-importer" "$utility_importer"
build "$output/$hash" "$output/$json"
grep -Fq "$utility_provider" "$output/$hash.c.d"

# Only the hashing products should change when its newly discovered provider changes.
cp -p "$output/$hash.c" "$work/hash-before.c"
sleep 1
cp stage-2/c/identifiers.wove "$utility_provider"
build "$output/$hash" "$output/$json"
! cmp -s "$output/$hash.c" "$work/hash-before.c"
products="$json_products"
check_unchanged

# A missing utility provider must fail before replacing C, dependencies, or the executable.
products="$hash_products $json_products"
save_products
mv "$utility_provider" "$work/utility-provider"
if build "$output/$hash" > "$work/utility-failure" 2>&1; then
	printf 'hashing fixture accepted a missing transitive import\n' >&2
	exit 1
fi
grep -q "^$utility_importer:[0-9]" "$work/utility-failure"
check_unchanged
