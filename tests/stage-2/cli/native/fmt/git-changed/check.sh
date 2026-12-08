#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu
compiler=$WOVE_RECIPE_COMPILER
python=$WOVE_RECIPE_PYTHON
actions=$WOVE_RECIPE_ACTIONS
fixtures=$WOVE_RECIPE_FIXTURES
unset GIT_DIR GIT_COMMON_DIR GIT_WORK_TREE GIT_INDEX_FILE

# Keep every successful command's streams byte-exact and identify failures by argv.
format() {
	# Keep the failing command and its original diagnostic together.
	if ! "$compiler" format "$@" >build/stdout 2>build/stderr; then
		printf 'format failed: %s\n' "$*" >&2
		cat build/stderr >&2
		exit 1
	fi
	test ! -s build/stdout
	test ! -s build/stderr
}

# Make an isolated worktree without inheriting user identity, signing or hook behavior.
init() {
	git -c init.defaultBranch=master init -q
	git config user.name fixture
	git config user.email fixture@example.invalid
	git config core.autocrlf false
	mkdir -p build tests
	cp "$fixtures/profile.jsonc" wovec.jsonc
	printf 'build/\nignored.wove\n' >.gitignore
}

# A root and rename containing LF and non-ASCII bytes must survive Git's NUL protocol.
project='git λ
worktree'
mkdir "$project"
cd "$project"
init
cp "$fixtures/formatted.wove" 'staged space.wove'
unstaged='unstaged λ
name.wove'
cp "$fixtures/formatted.wove" "$unstaged"
cp "$fixtures/formatted.wove" old.wove
cp "$fixtures/formatted.wove" deleted.wove
cp "$fixtures/invalid.wove" unchanged.wove
cp "$fixtures/invalid.wove" tests/tracked.wove
cp "$fixtures/source.wove" not-changed.wove
git add -- .
git -c core.hooksPath=/dev/null -c commit.gpgsign=false commit -qm fixture
cp "$fixtures/source.wove" 'staged space.wove'
git add -- 'staged space.wove'
cp "$fixtures/source.wove" "$unstaged"
renamed='renamed λ
destination.wove'
git mv -- old.wove "$renamed"
cp "$fixtures/source.wove" "$renamed"
rm deleted.wove
fresh='fresh" λ.wove'
cp "$fixtures/source.wove" "$fresh"
cp "$fixtures/invalid.wove" tests/untracked.wove
cp "$fixtures/invalid.wove" ignored.wove
cp "$fixtures/invalid.wove" cli-skip.wove
"$python" "$actions" --snapshot "$fixtures/preserved.jsonc" build/before.json
format --git-changed --skip cli-skip.wove
"$python" "$actions" --snapshot "$fixtures/preserved.jsonc" build/after.json
cmp build/before.json build/after.json
cmp "$fixtures/formatted.wove" 'staged space.wove'
cmp "$fixtures/formatted.wove" "$unstaged"
cmp "$fixtures/formatted.wove" "$renamed"
cmp "$fixtures/formatted.wove" "$fresh"
cmp "$fixtures/source.wove" not-changed.wove
format --git-changed not-changed.wove
cmp "$fixtures/source.wove" not-changed.wove

# Profile opt-in remains effective with no default layout rules; CLI false restores normal selection.
sed 's/"skip"/"gitChanged":true,"skip"/' "$fixtures/profile.jsonc" >wovec.jsonc
format --no-defaults --metadata-lines --skip cli-skip.wove
cmp "$fixtures/metadata-only.wove" 'staged space.wove'
cmp "$fixtures/source.wove" not-changed.wove
format --no-git-changed --no-defaults --metadata-lines --skip cli-skip.wove --skip unchanged.wove --skip ignored.wove
cmp "$fixtures/metadata-only.wove" not-changed.wove

# Starting below the Git root narrows the ordinary inventory instead of importing sibling changes.
mkdir sub
cp "$fixtures/profile.jsonc" sub/wovec.jsonc
cp "$fixtures/source.wove" sub/child.wove
cp 'staged space.wove' build/staged-before.wove
cd sub
mkdir build
format --git-changed
cmp "$fixtures/formatted.wove" child.wove
cd ..
cmp build/staged-before.wove 'staged space.wove'

# A clean worktree succeeds without opening committed invalid Wove files.
git add -A
git -c core.hooksPath=/dev/null -c commit.gpgsign=false commit -qm clean
"$python" "$actions" --snapshot "$fixtures/all-sources.jsonc" build/clean-before.json
format
"$python" "$actions" --snapshot "$fixtures/all-sources.jsonc" build/clean-after.json
cmp build/clean-before.json build/clean-after.json

# Unborn repositories use their untracked files without requiring HEAD or a timestamp.
cd ..
mkdir unborn
cd unborn
init
cp "$fixtures/source.wove" main.wove
cp "$fixtures/invalid.wove" tests/untracked.wove
format --git-changed
cmp "$fixtures/formatted.wove" main.wove
