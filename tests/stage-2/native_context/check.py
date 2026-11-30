# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from native_plan.check import plan_rows
from certify import certify, Declined


# Capture the internal report without changing the ordinary native build options.
def invoke(compiler, project, arguments, header=None, units=None, overrides=None):
	environment = dict(os.environ)
	for name in ("WOVE_NATIVE_PLAN", "WOVE_CONTEXT_PLAN", "WOVE_CONTEXT_HEADER", "WOVE_CONTEXT_UNITS"):
		environment.pop(name, None)
	if header is not None:
		environment["WOVE_CONTEXT_PLAN"] = "1"
		environment["WOVE_CONTEXT_HEADER"] = str(header)
	if units is not None:
		environment["WOVE_CONTEXT_UNITS"] = str(units)
		environment["WOVE_CONTEXT_FACTS"] = "1"
	if overrides:
		environment.update(overrides)
	result = subprocess.run([compiler, *arguments], cwd=project, env=environment,
		text=True, capture_output=True, timeout=120)
	assert result.returncode == 0, (result.args, result.stdout, result.stderr)
	return plan_rows(result.stderr)


# Check complete closure membership and strict standalone syntax from the same checked graph.
def check_case(case, compiler, fixtures, project, baseline=None):
	for name in case["files"]:
		source = fixtures / name
		shutil.copyfile(source, project / source.name)
	if case.get("runtime_fixture"):
		shutil.copyfile(fixtures.parents[2] / "runtime/wove_runtime.h", project / "wove_runtime.h")
	for copy in case.get("copies", []):
		shutil.copyfile(project / copy["from"], project / copy["to"])
	if "project" in case:
		(project / "wovec.jsonc").write_text(json.dumps(case["project"]))
	clang = os.environ.get("CLANG", "clang")
	native_objects = []
	for name in case.get("native_sources", []):
		path = project / name
		output = path.with_suffix(".o")
		subprocess.run([clang, *case["compile"], "-I", project, "-c", path, "-o", output], check=True, timeout=60)
		native_objects.append(output)
	options = ([] if "project" in case else ["--cflag=" + value for value in case.get("cflags", [])]) + ["--link=" + str(path) for path in native_objects]
	header = project / "context-interface.h"
	ordinary = project / ".wovec-cache/default/ordinary/bin/main.c"
	planned = project / ".wovec-cache/default/planned/bin/main.c"
	invoke(compiler, project, ["cc", case["entry"], "-o", "ordinary"])
	if baseline:
		control_rows = invoke(baseline, project, ["cc", case["entry"], "-o", "planned"], header)
		control_header = header.read_bytes()
		control_c = planned.read_bytes()
	rows = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header)
	if baseline:
		assert rows == control_rows, (rows, control_rows)
		assert header.read_bytes() == control_header
		assert planned.read_bytes() == control_c
	assert ordinary.read_bytes() == planned.read_bytes()
	assert not any(row.kind == "closure-incomplete" for row in rows), rows
	bodies = [row for row in rows if row.kind == "closure"]
	assert {row.spelling for row in bodies if row.last == 0} == set(case["eligible"]), bodies
	assert {row.spelling for row in bodies if row.last != 0} == set(case["retained"]), bodies
	assert sum(row.kind == "closure-interface" for row in rows) == 1, rows
	first = header.read_bytes()
	repeated = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header)
	assert rows == repeated
	assert first == header.read_bytes()
	text = first.decode()
	if "generated_name_pattern" in case:
		names = set(re.findall(case["generated_name_pattern"], text))
		assert names and names <= set(re.findall(case["generated_name_pattern"], ordinary.read_text())), names
	for expected in case["header_contains"]:
		assert expected in text, (expected, text)
	for excluded in case["header_excludes"]:
		assert excluded not in text, (excluded, text)
	assert re.findall(r"^#include (.+)$", text, re.M) == case["includes"], text
	clang = os.environ.get("CLANG", "clang")
	runtime = fixtures.parents[2] / "runtime"
	subprocess.run([clang, "-std=c17", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
		"-I", runtime, "-x", "c", "-fsyntax-only", header], cwd=project, check=True, timeout=60)
	program = project / "program"
	invoke(compiler, project, ["bin", case["entry"], *options, "-o", str(program)], header)
	assert subprocess.run([program], cwd=project, timeout=30).returncode == case["exit"]
	for names in case.get("parts", []):
		parts = [project / "main.c", *(project / name for name in names)]
		# Compare every emitted part and proof sidecar at the identical logical paths before candidate repetition.
		if baseline:
			control_rows = invoke(baseline, project, ["cc", case["entry"], "-o", "planned"], header, len(names))
			compared = [header, *parts, *(project / name for name in
				("context-serial.c", "context-witness.h", "context-callbacks.bin", "context-options.bin"))]
			control_parts = {path: path.read_bytes() for path in compared}
		report = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header, len(names))
		# Original row membership and writer preparation must preserve the complete externally inspectable layout.
		if baseline:
			assert report == control_rows, (report, control_rows)
			assert all(path.read_bytes() == data for path, data in control_parts.items()), case["name"]
		assert not any(row.kind == "closure-incomplete" for row in report), report
		assert ordinary.read_bytes() == planned.read_bytes()
		before = [path.read_bytes() for path in [header, *parts]]
		invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header, len(names))
		assert before == [path.read_bytes() for path in [header, *parts]]
		if len(names) == 4:
			for fault in case.get("abi_faults", []):
				wrapper = project / "clang-fault.py"
				shutil.copyfile(fixtures / "clang-fault.py", wrapper)
				wrapper.chmod(0o755)
				control = dict(fault, program=clang, query=case["abi_query"])
				if "stdout" in control:
					control["stdout"] = str(fixtures / control["stdout"])
				control_path = project / "clang-control.json"
				control_path.write_text(json.dumps(control))
				failed = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header, len(names),
					{"CLANG": str(wrapper), "WOVE_CONTEXT_FACTS": "1", "WOVE_CONTEXT_CLANG_CONTROL": str(control_path)})
				assert any(row.kind == "closure-incomplete" for row in failed), failed
				assert not any(row.kind == "closure-interface" for row in failed), failed
				assert before == [path.read_bytes() for path in [header, *parts]]
				assert ordinary.read_bytes() == planned.read_bytes()
		if len(names) == 4:
			for fault in case.get("certificate_faults", []):
				wrapper = project / "clang-fault.py"
				shutil.copyfile(fixtures / "clang-fault.py", wrapper)
				wrapper.chmod(0o755)
				control = dict(fault, program=clang)
				if "append_input" in control:
					change = dict(control["append_input"])
					change["target"] = str(project / change["target"])
					change["source"] = str(fixtures / change["source"])
					control["append_input"] = change
				control_path = project / "clang-control.json"
				control_path.write_text(json.dumps(control))
				failed = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header, len(names),
					{"CLANG": str(wrapper), "WOVE_CONTEXT_CERTIFICATE": "1", "WOVE_CONTEXT_CLANG_CONTROL": str(control_path)})
				proof = [row for row in failed if row.kind == "closure-certificate"]
				assert len(proof) == 1 and proof[0].start == fault["error"], (fault, failed)
				assert any(row.kind == "closure-incomplete" for row in failed), (fault, failed)
				assert not any(row.kind == "closure-interface" for row in failed), (fault, failed)
				assert before == [path.read_bytes() for path in [header, *parts]]
				assert ordinary.read_bytes() == planned.read_bytes()
				print(fault["name"], flush=True)
			# Re-staging restores the exact bundled input after intentional external mutation.
			invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header, len(names))
		packed = (project / "context-options.bin").read_bytes()
		assert packed.endswith(b"\0")
		selected = [value.decode() for value in packed.split(b"\0")[:-1]]
		assert all(value in selected for value in case["compile"]), selected
		callbacks = re.findall(case["callback_pattern"], header.read_text()) if "callback_pattern" in case else []
		assert (project / "context-callbacks.bin").read_bytes() == b"".join(name.encode() + b"\0" for name in callbacks)
		native_report = invoke(compiler, project, ["cc", case["entry"], "-o", "planned"], header, len(names),
			{"WOVE_CONTEXT_CERTIFICATE": "1"})
		certificates = [row for row in native_report if row.kind == "closure-certificate"]
		assert len(certificates) == 1, native_report
		certificate = certificates[0]
		assert before == [path.read_bytes() for path in [header, *parts]]
		assert ordinary.read_bytes() == planned.read_bytes()
		try:
			proof = certify(clang, selected, project, names, case["proof_pattern"], callbacks, abi_verified=True)
		except Declined as error:
			assert case.get("context_rejection", "") and case["context_rejection"] in str(error), str(error)
			assert certificate.start != 0 and any(row.kind == "closure-incomplete" for row in native_report), native_report
			assert not any(row.kind == "closure-interface" for row in native_report), native_report
			assert before == [path.read_bytes() for path in [header, *parts]]
			assert subprocess.run([program], cwd=project, timeout=30).returncode == case["exit"]
			continue
		assert "context_rejection" not in case, proof
		assert certificate.start == certificate.end == 0, certificate
		assert (certificate.first, certificate.last) == (proof["declarations"], proof["definitions"]), (certificate, proof)
		assert not any(row.kind == "closure-incomplete" for row in native_report), native_report
		(project / "context-proof.json").write_text(json.dumps(proof, indent=2) + "\n")
		assert (project / "context-serial.c").read_bytes() == ordinary.read_bytes() + case["runtime_suffix"].encode()

		split = project / "split-program"
		objects = [part.with_suffix(".o") for part in parts]
		for index, (part, output) in enumerate(zip(parts, objects)):
			body_flags = case.get("body_compile", []) if index else []
			subprocess.run([clang, *selected, *body_flags, "-c", part, "-o", output], cwd=project, check=True, timeout=120)
		subprocess.run([clang, *case["link"], *objects, *native_objects, "-o", split], cwd=project, check=True, timeout=120)
		assert subprocess.run([split], cwd=project, timeout=30).returncode == case["exit"]
		if "tracking" in case:
			tracking = case["tracking"]
			tracked_objects = []
			for index, part in enumerate(parts):
				output = part.with_suffix(".tracked.o")
				flags = tracking["body"] if index else tracking["native"]
				body_flags = case.get("body_compile", []) if index else []
				subprocess.run([clang, *selected, *body_flags, *flags, "-c", part, "-o", output], check=True, timeout=120)
				tracked_objects.append(output)
			tracked = project / "tracked-program"
			subprocess.run([clang, *selected, project / tracking["source"], *tracked_objects, "-o", tracked], check=True, timeout=120)
			result = subprocess.run([tracked], capture_output=True, timeout=30)
			assert result.returncode == case["exit"] and not result.stdout and not result.stderr, result
		if "callback_pattern" not in case:
			continue
		callbacks = re.findall(case["callback_pattern"], header.read_text())
		assert callbacks
		symbols = [subprocess.run(["nm", "-g", path], check=True, capture_output=True, text=True).stdout
			for path in objects]
		for callback in callbacks:
			definitions = [line.split() for table in symbols for line in table.splitlines()
				if line.split() and line.split()[-1].lstrip("_") == callback and line.split()[-2] != "U"]
			assert len(definitions) == 1, (callback, definitions)
	if "native_failure" in case:
		check_native_failure(case, compiler, project, options, header, program)


# An invalid native program keeps its ordinary diagnostic and previous published artifacts with the experiment enabled.
def check_native_failure(case, compiler, project, options, header, program):
	failure = case["native_failure"]
	shutil.copyfile(project / failure["source"], project / failure["target"])
	retained = project / failure["retained"]
	before = {path: path.read_bytes() for path in (program, retained)}
	diagnostics = []
	for enabled in (False, True):
		environment = {key: value for key, value in os.environ.items() if not key.startswith("WOVE_CONTEXT_")}
		if enabled:
			environment.update(WOVE_CONTEXT_PLAN="1", WOVE_CONTEXT_UNITS="4", WOVE_CONTEXT_FACTS="1", WOVE_CONTEXT_HEADER=str(header))
		result = subprocess.run([compiler, "bin", case["entry"], *options, "-o", str(program)],
			cwd=project, env=environment, capture_output=True, text=True, timeout=120)
		assert result.returncode == failure["status"] and not result.stdout, result
		assert failure["message"] in result.stderr, result.stderr
		diagnostics.append([json.loads(line) for line in result.stderr.splitlines() if line.startswith("{")])
		assert diagnostics[-1] and diagnostics[-1][-1]["code"] == failure["code"], result.stderr
		assert all(path.read_bytes() == contents for path, contents in before.items())
		assert subprocess.run([program], cwd=project, timeout=30).returncode == case["exit"]
		if enabled:
			rows = plan_rows(result.stderr)
			assert sum(row.kind in ("closure-incomplete", "closure-interface") for row in rows) == 1, rows
	assert diagnostics[0] == diagnostics[1], diagnostics


# Keep all inputs and expected spellings in the fixture manifest and use only regular literal paths.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	baseline = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
	manifest = (fixtures / "cases.jsonc").read_text()
	cases = json.loads("\n".join(line for line in manifest.splitlines() if not line.startswith("//")))
	for case in cases:
		with TemporaryDirectory(prefix="native-context-") as directory:
			check_case(case, compiler, fixtures, Path(directory), baseline)
		print(case["name"])


if __name__ == "__main__":
	main()
