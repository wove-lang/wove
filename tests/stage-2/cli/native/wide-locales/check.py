# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from itertools import product
import json
import os
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from check import manifest_rows
from check_macro_modes import declaration_available
from check_native_header import check_case
from headers.shards import STANDARDS, context_owners, parse_shard

WIDE_CALLS = ("iswalnum_l", "iswalpha_l", "iswblank_l", "iswcntrl_l",
	"iswdigit_l", "iswgraph_l", "iswlower_l", "iswprint_l", "iswpunct_l",
	"iswspace_l", "iswupper_l", "iswxdigit_l", "towlower_l", "towupper_l")
BYTES = ("btowc_l", "wctob_l")


# Keep the expected diagnostic tied to its original selector or moved-owner loan.
def diagnostic(fixtures, source, header, token, code, message, selection=None):
	text = (fixtures / source).read_text().replace("TEST_HEADER", header)
	# Optional selections replace the whole selected spelling before measuring bytes.
	if selection is not None:
		text = text.replace("TEST_SELECTOR", selection)
	start = len(text[:text.index(token)].encode())
	return json.dumps([{"code": code, "message": message,
		"location": {"kind": "source", "file": "main.wove",
			"start": start, "end": start + len(token.encode())}}])


# Exercise embedded and equivalent project bridges with actual host feature visibility.
def main():
	compiler, runtime = (Path(value).resolve() for value in sys.argv[1:3])
	shard, shard_count = parse_shard(sys.argv[3:])
	fixtures = Path(__file__).resolve().parent
	clang = os.environ.get("CLANG", "clang")
	profiles = [(name, json.loads(flags))
		for name, flags in manifest_rows(fixtures.parent / "header-profiles.tsv")]
	clear = profiles[0][1]
	profiles.extend((name, [*clear, flag]) for name, flag in (
		("posix2001", "-D_POSIX_C_SOURCE=200112L"),
		("xopen600", "-D_XOPEN_SOURCE=600"),
		("default-source", "-D_DEFAULT_SOURCE=1")))
	owners = context_owners(profiles, shard_count)
	bundled = "<xlocale.h>" if sys.platform == "darwin" else "<wctype.h>"
	runs = [{"exit": 42}, {"argv": ["missing"], "exit": 1,
		"stderr": {"matches": ["runtime error: missing C handle\\n$"]}}]
	contexts = present = absent = 0
	# Moving the executable outside the checkout proves providers are bundled.
	with TemporaryDirectory(prefix="wove-wide-locales-") as directory:
		stage = Path(directory)
		installed = stage / compiler.name
		shutil.copy2(compiler, installed)
		# Every origin shares each native observation and its complete profile outcomes.
		for standard, (profile, flags) in product(STANDARDS, profiles):
			# Context ownership lets Make schedule independent feature profiles.
			if owners[standard, tuple(flags)] != shard:
				continue
			contexts += 1
			visible = {name for name in (*WIDE_CALLS, *BYTES)
				if declaration_available(clang, standard, str(fixtures / "user.h"), name, tuple(flags))}
			assert visible.intersection(WIDE_CALLS) in (set(), set(WIDE_CALLS)), (profile, visible)
			assert visible.intersection(BYTES) == (set(BYTES) if sys.platform == "darwin" else set()), (profile, visible)
			# Each unavailable member is rejected at the original relocated selection.
			for origin, header in (("bundled", bundled), ("project", "./user.h")):
				base = stage / f"{origin}-{standard}-{profile}"
				# The executable compares all raw classifier and mapping results with C.
				if set(WIDE_CALLS) <= visible:
					check_case(installed, clang, runtime, fixtures, base, header, standard, flags, runs=runs)
					moved = diagnostic(fixtures, "moved.wove", header, "(borrow-shared locale)", 39, "invalid Wove source")
					check_case(installed, clang, runtime, fixtures, base.with_name(base.name + "-moved"), header,
						standard, flags, source="moved.wove", unavailable=moved)
					present += len(WIDE_CALLS)
				# The byte pair is executed only on the native platform that supplies it.
				if set(BYTES) <= visible:
					check_case(installed, clang, runtime, fixtures, base.with_name(base.name + "-bytes"), header,
						standard, flags, source="bytes.wove", runs=runs)
					present += len(BYTES)
				# Linux has no bundled byte declarations; its project optional controls still use Clang.
				members = (*WIDE_CALLS, *BYTES) if origin == "project" else WIDE_CALLS
				for name in members:
					if name in visible:
						continue
					expected = diagnostic(fixtures, "select.wove", header, name, 71,
						"optional C function is unavailable", selection=name)
					check_case(installed, clang, runtime, fixtures, base.with_name(base.name + "-" + name),
						header, standard, flags, source="select.wove", selection=name, unavailable=expected)
					absent += 1
	print(f"wide locales: {contexts} host profiles, {present} executed member selections, "
		f"{absent} unavailable selections (shard {shard + 1}/{shard_count})")


if __name__ == "__main__":
	main()
