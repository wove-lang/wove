# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "cli" / "native"))
from check import check_timing


# Read checked-in manifest data while preserving the repository's leading license comments.
def read_manifest(path):
	return json.loads("\n".join(line for line in path.read_text().splitlines() if not line.startswith("//")))


# Launch only the copied compiler and its controlled real-Clang bridge.
def build(compiler, root, environment, arguments):
	return subprocess.run([compiler, "bin", "main.wove", "-o", "out", *arguments], cwd=root,
		env=environment, capture_output=True, timeout=120)


# Record bytes and native identity so a failed build cannot replace a prior artifact with an equal copy.
def snapshot(path):
	info = path.stat()
	return (info.st_dev, info.st_ino, info.st_mode, path.read_bytes())


# Check physical object jobs, their unchanged native context, complete ABI observations, and ordered linking.
def check_calls(events, case):
	starts = [event for event in events if event["event"] == "start"]
	objects = [event for event in starts if (event["output"] or "").startswith("object-")]
	links = [event for event in starts if event["output"] == "program" and "-###" not in event["arguments"]]
	assert len(objects) == case.get("objects", 0), (case["name"], objects)
	assert len(links) == case.get("links", 1), (case["name"], links)
	ends = {event["pid"] for event in events if event["event"] == "end"}
	assert all(event["pid"] in ends for event in starts), events
	certificates = [event for event in starts if "wvrt_context_certificate" in event["arguments"]]
	assert len(certificates) == case.get("certificates", 0), (case["name"], certificates)
	# A combined compile remains a real source-consuming invocation rather than a separate object-only link.
	if not objects and links:
		assert "-c" not in links[0]["arguments"] and any(Path(word).name == "main.c" for word in links[0]["arguments"]), links
	for event in objects:
		arguments = event["arguments"]
		assert "-c" in arguments, arguments
		assert "main.c" in event and event["main.c"] != event["context-serial.c"], event
		assert ("-ffreestanding" in arguments) == (event["output"] != "object-0.o"), arguments
	# The sole link consumes the objects in ordinal order, regardless of completion order.
	if objects and links:
		arguments = links[0]["arguments"]
		ordered = [Path(word).name for word in arguments if word.endswith(".o")]
		assert ordered == [f"object-{index}.o" for index in range(len(objects))], arguments
		assert "-ffreestanding" not in arguments, arguments
		assert links[0]["main.c"] == next(event["main.c"] for event in objects if event["output"] == "object-0.o"), links


# Derive physical jobs from the host capability, preserving explicit fault-case prerequisites.
def expected_case(case, eligible_bodies, online):
	bound = min(2147483647, max(1, online))
	if bound == 1 and case.get("requires_context"):
		return None
	if case.get("objects") == "automatic":
		case = case | {"objects": min(bound - 1, eligible_bodies) + 1 if bound > 1 else 0}
		if bound == 1:
			case = case | {"certificates": 0}
	return case


# Exercise normal production opt-in and all applicable controlled failure windows from an isolated installed compiler.
def main(compiler, clang, manifest, prepared=None):
	compiler = str(Path(compiler).resolve())
	prepared = str(Path(prepared).resolve()) if prepared else None
	clang = str(Path(shutil.which(clang) or clang).resolve())
	manifest = Path(manifest).resolve()
	data = read_manifest(manifest)
	for declared in data["cases"]:
		# Count the fixture's eight declared eligible bodies under the host policy independently of compiler logs and requested jobs.
		case = expected_case(declared, data["eligible_bodies"], os.sysconf("SC_NPROCESSORS_ONLN"))
		if case is None:
			print(declared["name"] + ": requires grouped native-context capability")
			continue
		with TemporaryDirectory(prefix="wove-production-context-") as temporary:
			root = Path(temporary)
			for destination, source in (data["files"] | case.get("files", {})).items():
				(root / destination).parent.mkdir(parents=True, exist_ok=True)
				shutil.copyfile(manifest.parent / source, root / destination)
			# Compile only manifest-supplied test sources before any compiler invocation is observed.
			for destination, source in case.get("native_tools", {}).items():
				(root / destination).parent.mkdir(parents=True, exist_ok=True)
				subprocess.run([clang, *data["native_tool_flags"], str(manifest.parent / source),
					"-o", str(root / destination)], check=True, capture_output=True)
			shutil.copyfile(prepared if case.get("prepared") else compiler, root / "wovec")
			(root / "wovec").chmod(0o700)
			for executable in ["clang", *case.get("executables", [])]:
				(root / executable).chmod(0o700)
			control = {"program": clang, "log": str(root / "events.jsonl"), "serial": str(root / "serial.c")}
			(root / "control.json").write_text(json.dumps(control))
			environment = {**os.environ, "CLANG": str(root / "clang"),
				"WOVE_PRODUCTION_CONTROL": str(root / "control.json"), "PYTHONDONTWRITEBYTECODE": "1"}
			baseline = build(root / "wovec", root, environment, [*case.get("configuration", []), "--jobs", "1"])
			assert baseline.returncode == 0 and not baseline.stdout and not baseline.stderr, baseline
			retained = root / case.get("retained", data["retained"])
			previous = {path: snapshot(path) for path in (root / "out", retained)}
			(root / "events.jsonl").unlink()
			control["actions"] = case.get("actions", [])
			(root / "control.json").write_text(json.dumps(control))
			# Environment substitutions and removals are fixture data, including the unset default CLANG case.
			for key, value in case.get("environment", {}).items():
				if value is None:
					environment.pop(key, None)
				else:
					environment[key] = value.format(root=root, path=os.environ.get("PATH", ""))
			result = build(root / "wovec", root, environment, [*case["arguments"], *case.get("configuration", [])])
			assert result.returncode == case.get("exit", 0), (case["name"], result)
			assert not result.stdout, result
			stderr = check_timing(case["name"], result.stderr, {"phases": case["timing"]}) if "timing" in case else result.stderr
			if "diagnostic" in case:
				rows = [json.loads(line) for line in stderr.splitlines()]
				assert len(rows) == 1 and rows[0]["code"] == case["diagnostic"], (case["name"], rows)
				if "message" in case:
					assert rows[0]["message"] == case["message"], rows
			else:
				assert not stderr, (case["name"], stderr)
			events = [json.loads(line) for line in (root / "events.jsonl").read_text().splitlines()]
			check_calls(events, case)
			# A native shim observes argv[0] before a script interpreter can replace it.
			if "argv0" in case:
				programs = (root / "argv0.log").read_text().splitlines()
				starts = [event for event in events if event["event"] == "start"]
				assert programs == [case["argv0"]] * len(starts), (case["name"], programs, starts)
			if result.returncode:
				for path, value in previous.items():
					current = snapshot(path)
					if path == retained and case.get("retain_checked_c"):
						serial = (root / "serial.c").read_bytes()
						suffix = data["runtime_suffix"].encode()
						assert serial.endswith(suffix), case["name"]
						assert current[3] == value[3] == serial[:-len(suffix)], case["name"]
					else:
						assert current == value, (case["name"], path.name, value[:3], current[:3], value[3] == current[3])
			else:
				assert retained.read_bytes() == previous[retained][3], case["name"]
				assert subprocess.run([root / "out"], cwd=root, capture_output=True).returncode == data["run_exit"], case["name"]
			assert not list(root.glob(".wovec-bin.*")), (case["name"], list(root.iterdir()))
			print(case["name"])


if __name__ == "__main__":
	main(*sys.argv[1:])
