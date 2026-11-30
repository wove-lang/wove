# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Require numbered staging failures to stop before any native job or publication."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Include filesystem identity so an equal-byte replacement still fails the protection assertion.
def snapshot(path):
	info = path.stat()
	return [info.st_dev, info.st_ino, info.st_mode, path.read_bytes().hex()]


# Run one actual compiler with a scoped native filesystem fault and preserve its complete observations.
def check_case(compiler, clang, library, fixtures, root, width, mode):
	root.mkdir()
	for name in ("main.wove", "leaf.wove", "native.h", "tool.py"):
		shutil.copy2(fixtures / name, root / name)
	tool = root / "tool.py"
	tool.chmod(0o700)
	log = root / "tool.jsonl"
	faults = root / "faults.tsv"
	environment = {**os.environ, "CLANG": str(tool), "WOVE_STAGE_REAL_CLANG": clang,
		"WOVE_STAGE_TOOL_LOG": str(log), "WOVE_STAGE_FAULT_LOG": str(faults)}
	command = [str(compiler), "bin", "main.wove", "-o", "out", f"--jobs={width}", "--cflag=-O1", "--cflag=-I."]
	baseline = subprocess.run(command, cwd=root, env=environment, capture_output=True, timeout=120)
	assert (baseline.returncode, baseline.stdout, baseline.stderr) == (0, b"", b""), baseline
	assert subprocess.run([root / "out"], cwd=root, capture_output=True, timeout=30).returncode == 42
	baseline_calls = [json.loads(line)["arguments"] for line in log.read_text().splitlines()]
	baseline_native = [args for args in baseline_calls if "-o" in args and "-###" not in args]
	assert sorted(Path(args[args.index("-o") + 1]).name for args in baseline_native) == ["object-0.o", "object-1.o", "program"], baseline_native
	assert [Path(arg).name for arg in baseline_native[-1] if arg.endswith(".o")] == ["object-0.o", "object-1.o"], baseline_native
	protected = [root / "out", root / ".wovec-cache/default/out/bin/main.c"]
	before = {str(p.relative_to(root)): snapshot(p) for p in protected}
	log.unlink()
	environment |= {"WOVE_STAGE_FAULT": mode, "WOVE_STAGE_HARNESS": str(os.getpid()),
		"DYLD_INSERT_LIBRARIES" if sys.platform == "darwin" else "LD_PRELOAD": str(library)}
	result = subprocess.run(command, cwd=root, env=environment, capture_output=True, timeout=120)
	(root / "result.stdout").write_bytes(result.stdout)
	(root / "result.stderr").write_bytes(result.stderr)
	events = [json.loads(line) for line in log.read_text().splitlines()] if log.exists() else []
	native = [event["arguments"] for event in events if "-o" in event["arguments"] and "-###" not in event["arguments"]]
	intercepted = faults.read_text().splitlines() if faults.exists() else []
	actual_faults = [line.split("\t") for line in intercepted if line.startswith("fault\t")]
	after = {str(p.relative_to(root)): snapshot(p) for p in protected}
	expected = {"code": 65, "message": "could not publish retained C", "location": {"kind": "argv", "index": 3}}
	diagnostics = [json.loads(line) for line in result.stderr.splitlines() if line.startswith(b"{")]
	checks = {"one_native_fault": len(actual_faults) == 1, "failure_status": result.returncode == 1,
		"empty_stdout": not result.stdout, "original_diagnostic": result.stderr == (json.dumps(expected, separators=(",", ":")) + "\n").encode(),
		"no_native_invocation": not native, "protected_outputs": before == after,
		"no_tool_after_fault": not any(event["after_fault"] for event in events),
		"private_cleanup": not list(root.glob(".wovec-bin.*"))}
	receipt = {"width": width, "mode": mode, "compiler": str(compiler), "status": result.returncode,
		"diagnostics": diagnostics, "faults": actual_faults, "native_invocations": native, "baseline_native": baseline_native,
		"before": before, "after": after, "checks": checks, "passed": all(checks.values())}
	(root / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
	return receipt


# Exercise native write, observer removal and numbered-discard failures at widths one and two.
def main():
	compiler = Path(sys.argv[1]).resolve()
	clang = str(Path(shutil.which(os.environ.get("CLANG", "clang"))).resolve())
	fixtures = Path(__file__).resolve().parent
	keep = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
	with TemporaryDirectory(prefix="wove-stage-faults-") as temporary:
		root = keep if keep else Path(temporary)
		root.mkdir(exist_ok=True)
		library = root / ("fault.dylib" if sys.platform == "darwin" else "fault.so")
		flags = ["-dynamiclib"] if sys.platform == "darwin" else ["-shared"]
		links = [] if sys.platform == "darwin" else ["-ldl"]
		compiled = subprocess.run([clang, "-std=c11", "-D_GNU_SOURCE", "-Wall", "-Wextra", "-Werror", "-fPIC",
			*flags, fixtures / "interpose.c", "-o", library, *links], capture_output=True, timeout=30)
		assert (compiled.returncode, compiled.stdout, compiled.stderr) == (0, b"", b""), compiled
		receipts = []
		for mode in ("header-write", "reference-write", "reference-remove", "unit-discard"):
			for width in (1, 2):
				receipt = check_case(compiler, clang, library, fixtures, root / f"{mode}-{width}", width, mode)
				receipts.append(receipt)
				print(mode, width, "PASS" if receipt["passed"] else "FAIL", flush=True)
		(root / "results.json").write_text(json.dumps(receipts, indent=2) + "\n")
		assert all(row["passed"] for row in receipts), [(row["mode"], row["width"], row["checks"]) for row in receipts if not row["passed"]]


if __name__ == "__main__":
	main()
