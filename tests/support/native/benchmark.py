# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Qualify the single-invocation boundary against bounded native batches."""

import argparse
import hashlib
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import tarfile
import time

from artifacts import generation_snapshot


# Keep provenance and native observations separate from generated source contents.
def save(path, value):
	path.write_text(json.dumps(value, indent=2) + "\n")


# Obtain committed identity without relying on a possibly different working tree.
def git(checkout, *arguments):
	return subprocess.check_output(["git", "-C", str(checkout), *arguments])


# Check every tracked blob and executable bit before and after the compiler reads it.
def verify(checkout, revision, frozen):
	count = 0
	for row in git(checkout, "ls-tree", "-rz", "--full-tree", revision).split(b"\0"):
		if not row:
			continue
		metadata, name = row.split(b"\t", 1)
		mode, kind, expected = metadata.split()
		assert kind == b"blob", name
		path = frozen / os.fsdecode(name)
		data = os.fsencode(os.readlink(path)) if mode == b"120000" else path.read_bytes()
		actual = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest().encode()
		assert actual == expected, name
		if mode != b"120000":
			assert bool(path.stat().st_mode & stat.S_IXUSR) == (mode == b"100755"), name
		count += 1
	return count


# Build a normal seed-to-final producer from a committed, separately frozen checkout.
def producer(checkout, root, reports, label, clang):
	revision = git(checkout, "rev-parse", "HEAD").decode().strip()
	stamp = git(checkout, "show", "-s", "--format=%aI", revision).decode().strip()
	version = datetime.fromisoformat(stamp).astimezone(timezone.utc).strftime("%y%m%d.%H%M-") + revision[:7]
	frozen = root / (label + "-source")
	frozen.mkdir()
	archive = root / (label + ".tar")
	with archive.open("wb") as stream:
		subprocess.run(["git", "-C", str(checkout), "archive", revision], stdout=stream, check=True)
	with tarfile.open(archive) as source:
		source.extractall(frozen, filter="data")
	archive.unlink()
	count = verify(checkout, revision, frozen)
	build = root / (label + "-build")
	environment = {**os.environ, "CLANG": clang, "WOVEC_BUILD_VERSION": version,
		"PYTHONDONTWRITEBYTECODE": "1"}
	with (reports / (label + "-normal-build.log")).open("wb") as log:
		subprocess.run(["make", "all", "BUILD_DIR=" + str(build)], cwd=frozen,
			env=environment, stdout=log, stderr=subprocess.STDOUT, check=True)
	assert verify(checkout, revision, frozen) == count
	compiler = build / "wovec"
	reported = subprocess.check_output([compiler, "--version"], text=True).strip()
	assert reported == "wovec 0.0." + version, reported
	compiler.chmod(0o555)
	save(reports / (label + "-producer.json"), {"revision": revision, "version": reported,
		"sha256": hashlib.sha256(compiler.read_bytes()).hexdigest(), "verified_blobs": count,
		"normal_build_exit": 0})
	return compiler, frozen, build / "version.txt", revision


# Read the public JSON timing report while preserving all diagnostic output verbatim.
def timing(path):
	reports = []
	for line in path.read_text().splitlines():
		try:
			value = json.loads(line)
		except ValueError:
			continue
		if value.get("kind") == "timing":
			reports.append(value)
	assert len(reports) == 1, reports
	return reports[0]


# Measure one fresh destination; the same frozen target and version are used in every case.
def measure(compiler, target, version, root, reports, name, jobs, clang, observer=None):
	work = root / name
	work.mkdir()
	argv = [str(compiler), "build", str(target / "stage-2/wovec.wove"), "--release",
		"--jobs", str(jobs), "--time", "-o", str(work / "wovec")]
	receipts = reports / (name + "-native.jsonl")
	environment = {**os.environ, "CLANG": str(observer or clang), "WOVE_VERSION_PATH": str(version),
		"PYTHONDONTWRITEBYTECODE": "1", "WOVE_MEASURE_CLANG": clang,
		"WOVE_MEASURE_RECEIPTS": str(receipts)}
	started = time.perf_counter()
	load = os.getloadavg()
	with (reports / (name + ".stdout")).open("wb") as stdout, (reports / (name + ".stderr")).open("wb") as stderr:
		child = subprocess.Popen(argv, cwd=target, env=environment, stdout=stdout, stderr=stderr)
		_, status, usage = os.wait4(child.pid, 0)
		child.returncode = os.waitstatus_to_exitcode(status)
	elapsed = time.perf_counter() - started
	assert child.returncode == 0, (name, child.returncode)
	manifests = list(work.glob("**/modules.json"))
	assert len(manifests) == 1, manifests
	manifest = manifests[0]
	snapshot = generation_snapshot(manifest)
	hashes = {name: hashlib.sha256(data).hexdigest() for name, data in snapshot.items()}
	result = {"name": name, "jobs": jobs, "instrumented": observer is not None, "argv": argv,
		"wall_seconds": elapsed, "user_seconds": usage.ru_utime, "system_seconds": usage.ru_stime,
		"load_before": load, "load_after": os.getloadavg(),
		"timing": timing(reports / (name + ".stderr")), "generated_sha256": hashes}
	if observer:
		native = [json.loads(line) for line in receipts.read_text().splitlines()]
		compile_rows = [row for row in native if row["phase"] == "compile"]
		link_rows = [row for row in native if row["phase"] == "link"]
		document = json.loads(manifest.read_text())
		assert len(compile_rows) == min(jobs, len(document["sources"])) and len(link_rows) == 1
		assert all(row["status"] == 0 for row in native)
		assert len({row["cwd"] for row in [*compile_rows, *link_rows]}) == 1
		sources = document["sources"]
		seen = []
		for row in sorted(compile_rows, key=lambda row: row["trace"]):
			expected = {spelling: name for name in sources for spelling in (name, str(Path(row["cwd"]) / name))}
			inputs = [expected[word] for word in row["argv"] if word in expected]
			assert inputs and inputs == sources[sources.index(inputs[0]):sources.index(inputs[0]) + len(inputs)]
			seen.extend(inputs)
		assert len(seen) == len(sources) and set(seen) == set(sources)
		events = sorted([(row["started_ns"], 1) for row in compile_rows] +
			[(row["finished_ns"], -1) for row in compile_rows])
		active = peak = 0
		for _, delta in events:
			active += delta
			peak = max(peak, active)
		assert active == 0 and peak <= jobs and (jobs == 1 or peak > 1)
		result["native"] = {"peak_compile_children": peak, "compile_processes": len(compile_rows),
			"link_processes": len(link_rows), **{phase + "_cpu_seconds": sum(
				row["user_seconds"] + row["system_seconds"] for row in native if row["phase"] == phase)
				for phase in ("compile", "link")}}
	save(reports / (name + ".json"), result)
	return result


# Keep the acceptance comparison to one full-list compiler process versus four bounded batches.
def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("--single", required=True, type=Path)
	parser.add_argument("--worker", required=True, type=Path)
	parser.add_argument("--output", required=True, type=Path)
	args = parser.parse_args()
	root = args.output.resolve()
	root.mkdir()
	reports = root / "reports"
	reports.mkdir()
	clang = str(Path(shutil.which(os.environ.get("CLANG", "clang"))).resolve())
	save(reports / "host.json", {"cpus": os.cpu_count(), "uname": list(os.uname()),
		"clang": subprocess.check_output([clang, "--version"], text=True)})
	single, target, version, revision = producer(args.single.resolve(), root, reports, "single", clang)
	worker, worker_source, _, worker_revision = producer(args.worker.resolve(), root, reports, "worker", clang)
	observer = args.worker.resolve() / "tests/support/native/measure_clang.py"
	results = []
	for instrumented in (False, True):
		for label, compiler, jobs in (("single", single, 1), ("worker", worker, 4)):
			results.append(measure(compiler, target, version, root, reports,
				label + ("-cpu" if instrumented else "-wall"), jobs, clang, observer if instrumented else None))
	assert all(row["generated_sha256"] == results[0]["generated_sha256"] for row in results)
	verify(args.single, revision, target)
	verify(args.worker, worker_revision, worker_source)
	save(reports / "results.json", results)
	lines = ["## Native compilation: Linux N=1 vs N=4", "",
		"Identical frozen target, target version, flags, generated C/headers and fresh destinations.", "",
		"| Driver | N | Compile wall (s) | Link wall (s) | Compile CPU (s) | Link CPU (s) | Peak children |",
		"|---|---:|---:|---:|---:|---:|---:|"]
	for wall, cpu in zip(results[:2], results[2:]):
		phases = {row["phase"]: row["elapsed_ms"] / 1000 for row in wall["timing"]["phases"]}
		native = cpu["native"]
		lines.append(f'| {wall["name"]} | {wall["jobs"]} | {phases["compile"]:.3f} | {phases["link"]:.3f} | '
			f'{native["compile_cpu_seconds"]:.3f} | {native["link_cpu_seconds"]:.3f} | {native["peak_compile_children"]} |')
	lines.extend(["", "Wall timings use unwrapped Clang. CPU and concurrency use separate observed runs.", ""])
	summary = "\n".join(lines)
	(reports / "summary.md").write_text(summary)
	print(summary, flush=True)
	if os.environ.get("GITHUB_STEP_SUMMARY"):
		with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as stream:
			stream.write(summary)


if __name__ == "__main__":
	main()
