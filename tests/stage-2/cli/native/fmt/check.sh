#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu

python=$1
compiler=$2
fixtures=$(CDPATH= cd "$(dirname "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/wove-installed-fmt.XXXXXX")
trap 'rm -rf -- "$work"' 0
trap 'exit 1' HUP INT TERM

data=$work/fixtures
installed=$work/wovec
mkdir "$data" "$work/cases"
cp "$compiler" "$installed"

# Materialize the exact bytes of the source and expected-output fixtures.
"$python" - "$fixtures/sources.tsv" "$data" <<'PY'
from pathlib import Path
import sys

manifest, destination = map(Path, sys.argv[1:])
# Each row supplies one file's full byte sequence.
for line in manifest.read_text().splitlines():
    if line and not line.startswith("#"):
        name, payload = line.split("\t")
        (destination / name).write_bytes(bytes.fromhex(payload))
PY

cd "$work/cases"
host=$(uname -s)

# Report the identity, mode and modification time without following the final symlink.
metadata() {
	# Use each host's stat format with the same fields.
	if [ "$host" = Darwin ]; then
		stat -f '%d %i %Lp %l %m %z' "$1"
	else
		stat -c '%d %i %a %h %Y %s' "$1"
	fi
}

# Install a dirty input with a known mode and modification time for each case.
stage_source() {
	cp "$1" "$2"
	chmod "$3" "$2"
	touch -t 202001010000 "$2"
}

# Run the installed command without any tools on PATH and compare its complete streams.
run_fmt() {
	expected=$1
	shift
	status=0
	# Keep legacy layout fixtures isolated while preserving rejection argument coordinates.
	if [ "$expected" = success ] || [ "$expected" = empty ]; then
		set -- --no-defaults "$@"
	fi
	PATH="$work/no-tools" CLANG="$work/no-clang" "$installed" format "$@" \
		>"$work/stdout" 2>"$work/stderr" || status=$?
	test ! -s "$work/stdout"
	# Successful raw formatting reports a skipped caller refresh; rejected invocations keep their diagnostic.
	if [ "$expected" = success ] || [ "$expected" = empty ]; then
		test "$status" -eq 0
		# No selected source needs no semantic refresh or notice.
		if [ "$expected" = empty ]; then
			test ! -s "$work/stderr"
		else
			printf '%s\n' 'format: skipped caller refresh; complete checked project unavailable' > "$work/expected"
			cmp "$work/expected" "$work/stderr"
		fi
	else
		test "$status" -eq 1
		awk -F '\t' -v label="$expected" '$1 == label { print $2; found = 1 } END { exit !found }' \
			"$fixtures/diagnostics.tsv" > "$work/expected"
		cmp "$work/expected" "$work/stderr"
	fi
}

# Expand the nesting fixture independently of the renderer.
write_growth() {
	awk -F '\t' -v fmt="$1" '
		function indent(level, i) {
			if (fmt) for (i = 0; i < level; ++i) printf "\t"
		}
		!/^#/ && NF {
			# Canonical serialization flattens authored declaration trivia and expands the primitive literal.
			if (fmt) {
				printf "%s", $2
				for (level = 1; level <= $1; ++level) printf " %s", $3
				printf " (let x (i32 1))"
				for (level = 0; level <= $1; ++level) printf ")"
				printf "\n"
				next
			}
			print $2
			for (level = 1; level <= $1; ++level) {
				indent(level)
				print $3
			}
			indent($1 + 1)
			printf "%s", $4
			for (level = 0; level <= $1; ++level) printf ")"
			if (fmt) printf "\n"
		}
	' "$fixtures/growth.tsv"
}

# Hold the old descriptor open so the expected bytes verify replacement rather than truncation.
stage_source "$data/source.wove" source.wove 641
set -- $(metadata source.wove)
original_device=$1 original_inode=$2
exec 3<source.wove
run_fmt success source.wove
cat <&3 > "$work/old-content"
exec 3<&-
cmp "$data/source.wove" "$work/old-content"
cmp "$data/formatted.wove" source.wove
set -- $(metadata source.wove)
test "$original_device" = "$1"
test "$original_inode" != "$2"
test "$3" = 641

# Validate a supplied profile before touching an already formatted source.
cp "$data/invalid.jsonc" wovec.jsonc
touch -t 202001010000 source.wove
before=$(metadata source.wove)
run_fmt invalid-project source.wove
rm wovec.jsonc
run_fmt success source.wove
test "$(metadata source.wove)" = "$before"
cmp "$data/formatted.wove" source.wove

# An already formatted hard-linked source needs no replacement.
ln source.wove clean-link.wove
before=$(metadata source.wove)
run_fmt success clean-link.wove
test "$(metadata source.wove)" = "$before"
test "$(metadata clean-link.wove)" = "$before"
cmp "$data/formatted.wove" clean-link.wove

# Follow the symbolic link while replacing its target and preserving the target mode.
mkdir targets
stage_source "$data/source.wove" targets/template.wove 751
ln -s targets/template.wove alias.wove
alias_before=$(metadata alias.wove)
run_fmt success alias.wove
test -L alias.wove
test "$(readlink alias.wove)" = targets/template.wove
test "$(metadata alias.wove)" = "$alias_before"
cmp "$data/formatted.wove" targets/template.wove
set -- $(metadata targets/template.wove)
test "$3" = 751

# Refuse a changed hard-linked file through either a hard link or a symbolic link.
stage_source "$data/source.wove" targets/template.wove 641
ln targets/template.wove targets/peer.wove
before=$(metadata targets/template.wove)
run_fmt hard-link targets/peer.wove
run_fmt symbolic-hard-link alias.wove
test "$(metadata targets/template.wove)" = "$before"
test "$(metadata targets/peer.wove)" = "$before"
test "$(metadata alias.wove)" = "$alias_before"
cmp "$data/source.wove" targets/template.wove
cmp "$data/source.wove" targets/peer.wove

# Lexing, structure, and metadata failures preserve the source before any replacement.
for pair in 'unclosed unclosed' 'inactive-metadata inactive' 'invalid-utf8 invalid-utf8'; do
	set -- $pair
	stage_source "$data/$2.wove" invalid.wove 641
	before=$(metadata invalid.wove)
	run_fmt "$1" invalid.wove
	test "$(metadata invalid.wove)" = "$before"
	cmp "$data/$2.wove" invalid.wove
done
run_fmt missing-file missing.wove
run_fmt directory targets

# A write limit allows a partial stage write, then fails it without replacing the source.
write_growth 0 > "$work/deep-raw.wove"
write_growth 1 > "$work/deep-expected.wove"
test "$(wc -c < "$work/deep-expected.wove")" -gt 4096
stage_source "$work/deep-raw.wove" failed-write.wove 641
before=$(metadata failed-write.wove)
(
	trap '' XFSZ
	ulimit -f 1
	run_fmt stage-write failed-write.wove
)
test "$(metadata failed-write.wove)" = "$before"
cmp "$work/deep-raw.wove" failed-write.wove

# The same nesting succeeds when the complete output can be written.
stage_source "$work/deep-raw.wove" deep.wove 641
run_fmt success deep.wove
cmp "$work/deep-expected.wove" deep.wove

# Protect option-like names with the marker and keep the temporary basename independent.
long_name=$(awk -v width="$(getconf NAME_MAX .)" 'BEGIN { printf "-"; for (i = 1; i < width; ++i) printf "x" }')
stage_source "$data/source.wove" "./$long_name" 641
before=$(metadata "./$long_name")
mkdir empty-project
(cd empty-project && run_fmt empty)
run_fmt empty-operand ''
run_fmt unsupported-option --check
run_fmt non-utf8-path "$(printf '\377.wove')"
test "$(metadata "./$long_name")" = "$before"
cmp "$data/source.wove" "./$long_name"
run_fmt success -- "$long_name"
cmp "$data/formatted.wove" "./$long_name"

test -z "$(find . -name '.wovec-fmt.*' -o -name '.wovec-cache')"
printf '%s\n' 'installed format source, diagnostics, and atomic replacement passed'
