# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Read compiler-owned target facts from a bounded Clang JSON declaration."""

from functools import cache
import json
import os
import shlex
import subprocess


TARGET_SOURCE = b"""enum wvpr_seed_target {
#if defined(__APPLE__)
wvpr_seed_os = 2,
#else
wvpr_seed_os = 1,
#endif
#if defined(__aarch64__)
wvpr_seed_arch = 1,
#else
wvpr_seed_arch = 2,
#endif
#if defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__)
wvpr_seed_deployment = __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__,
#else
wvpr_seed_deployment = 0,
#endif
wvpr_seed_end = 3
};
"""


# Read the same target and deployment that Clang will use on emitted C.
def compiler_target() -> tuple[str, str, str]:
	program = os.environ.get("WOVE_SEED_CLANG", "clang")
	flags = shlex.split(os.environ.get("WOVE_SEED_CFLAGS", "-std=c11"))
	return clang_target((program, *flags))


# Require one evaluated native integer from this exact enum member's JSON subtree.
def constant_value(node: dict) -> int:
	values = []
	pending = [node]
	# ConstantExpr owns the evaluated result even when its native initializer is compound.
	while pending:
		current = pending.pop()
		if current.get("kind") == "ConstantExpr":
			values.append(int(current["value"]))
		else:
			pending.extend(current.get("inner", ()))
	if len(values) != 1:
		raise ValueError("Clang did not return one target constant")
	return values[0]


# Cache facts under the complete explicit native argv, without executing target code.
@cache
def clang_target(arguments: tuple[str, ...]) -> tuple[str, str, str]:
	capture = subprocess.check_output(
		[*arguments, "-Qunused-arguments", "-fsyntax-only", "-Xclang", "-ast-dump=json",
			"-Xclang", "-ast-dump-filter=wvpr_seed_target", "-x", "c", "-"], input=TARGET_SOURCE,
	)
	tree = json.loads(capture)
	if tree.get("kind") != "EnumDecl" or tree.get("name") != "wvpr_seed_target":
		raise ValueError("Clang did not return the target enum")
	facts = {}
	# Reject missing, duplicate or extra enum members rather than guessing a native target.
	for member in tree.get("inner", ()):
		name = member.get("name")
		if member.get("kind") != "EnumConstantDecl" or name in facts:
			raise ValueError("Clang returned an unexpected target member")
		facts[name] = constant_value(member)
	if set(facts) != {"wvpr_seed_os", "wvpr_seed_arch", "wvpr_seed_deployment", "wvpr_seed_end"}:
		raise ValueError("Clang returned incomplete target facts")
	if facts["wvpr_seed_os"] not in (1, 2) or facts["wvpr_seed_arch"] not in (1, 2) or facts["wvpr_seed_end"] != 3:
		raise ValueError("Clang returned invalid target facts")
	os_name = "macos" if facts["wvpr_seed_os"] == 2 else "linux"
	arch = "aarch64" if facts["wvpr_seed_arch"] == 1 else "x86_64"
	version = facts["wvpr_seed_deployment"]
	# Older macOS deployments encode the minor and patch components as one digit each.
	if version and version < 100000:
		version = (version // 100) * 10000 + (version // 10 % 10) * 100 + version % 10
	return os_name, arch, str(version) if version else "-"
