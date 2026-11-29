# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import os
import re
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Decode the diagnostic rows while preserving the original source spellings.
def plan_rows(stderr):
    rows = []
    for line in stderr.splitlines():
        if line.startswith("native-plan "):
            _, kind, body, file, start, end, origin, first, last, spelling = line.split(" ", 9)
            rows.append((kind, int(body), int(file), int(start), int(end),
                         int(origin), int(first), int(last), spelling))
    return rows


# Run the compiler in a private project and expose its checked plan.
def invoke(compiler, project, args, plan=True):
    environment = dict(os.environ)
    environment.pop("WOVE_NATIVE_PLAN", None)
    if plan:
        environment["WOVE_NATIVE_PLAN"] = "1"
    run = subprocess.run([compiler, *args], cwd=project, env=environment,
                         text=True, capture_output=True, timeout=60)
    assert run.returncode == 0, (run.args, run.stdout, run.stderr)
    rows = plan_rows(run.stderr)
    assert bool(rows) == plan, run.stderr
    return rows


# Assert that each operation references its defining file and the original call span.
def verify_site(rows, project, kind, name, call, origin):
    files = {}
    for row in rows:
        if row[0] == "file":
            path = Path(row[-1])
            files[row[1]] = path if path.is_file() else project / row[-1].lstrip("/")
    selected = [row for row in rows if row[0] == kind and row[-1] == name]
    assert selected, (kind, name, rows)
    for _, _, file, start, end, target, first, last, _ in selected:
        assert call.encode() in files[file].read_bytes()[start:end]
        assert origin.encode() in files[target].read_bytes()[first:last]
    return selected


# Keep the serial outcome through the normal planner gate even for a root-sensitive user header.
def check_context(compiler, fixtures, project):
    for name in ("context.wove", "context-inner.wove", "context.h"):
        shutil.copyfile(fixtures / name, project / name)
    args = ["bin", "context.wove", "--parallel", "--parallel-jobs=4", "--cflag=-I.", "-o"]
    rows = invoke(compiler, project, [*args, "planned"])
    invoke(compiler, project, [*args, "ordinary"], plan=False)
    assert subprocess.run([project / "planned"], cwd=project).returncode == 42
    assert subprocess.run([project / "ordinary"], cwd=project).returncode == 42
    assert (project / "planned").read_bytes() == (project / "ordinary").read_bytes()
    calls = verify_site(rows, project, "foreign-call", "header_next", "(call next)", '"header_next"')
    assert len({row[1] for row in calls}) == 2
    verify_site(rows, project, "foreign-macro", "PLAN_VALUE", "(call plan_value", '"PLAN_VALUE"')
    assert sum(row[0] == "header-context" and row[-1] == '"<context.h>"' for row in rows) == 3
    assert [row[3:5] for row in rows if row[0] == "unit"] == [(1, 0), (1, 0)]


# Check shared native layout dependencies across two laid-out body units.
def check_record(compiler, parallel, project):
    for name in ("record-root.wove", "record-leaf.wove", "native-record.h"):
        shutil.copyfile(parallel / name, project / name)
    rows = invoke(compiler, project, ["bin", "record-root.wove", "--parallel",
                                      "--parallel-jobs=2", "--cflag=-I.", "-o", "record"])
    assert subprocess.run([project / "record"], cwd=project).returncode == 42
    bodies = {row[1]: row[5] for row in rows if row[0] == "body"}
    for spelling in ('"struct fixture_record"', '"struct fixture_detail"'):
        selected = [row for row in rows if row[0] == "type" and row[-1] == spelling]
        assert {bodies[row[1]] for row in selected} == {0, 1}
        assert len({row[5:8] for row in selected}) == 1
    assert any(row[0] == "field" and row[-1] == "(extra i32)" for row in rows)


# A named variadic call retains its raw frontend context under either Wove alias.
def check_variadic(compiler, parallel, project):
    for name in ("variadic-root.wove", "variadic-leaf.wove", "native-variadic.h"):
        shutil.copyfile(parallel / name, project / name)
    rows = invoke(compiler, project, ["cc", "variadic-root.wove", "-o", "variadic"])
    calls = verify_site(rows, project, "retain-variadic", "fixture_open", "(call ", "fixture_open")
    retained = {row[1] for row in rows if row[0] == "full-context"}
    assert retained == {row[1] for row in calls}
    clang = os.environ.get("CLANG", "clang")
    runtime = Path(__file__).resolve().parents[3] / "runtime"
    retained = project / ".wovec-cache/default/variadic/bin/main.c"
    probe = subprocess.run([clang, "-std=c11", "-I", str(project), "-I", str(runtime),
                            "-S", "-emit-llvm", retained, "-o", "-"], cwd=project,
                           text=True, capture_output=True, timeout=30, check=True)
    assert len(re.findall(r'\bcall\b[^\n]*@(?:"\\01)?_?fixture_native_open"?\(', probe.stdout)) == 2


# A generated native drop is a dependency even when no explicit destructor call occurs.
def check_owner(compiler, parallel, project):
    for name in ("pointer-owner-root.wove", "pointer-owner-leaf.wove", "native-pointer-owner.h"):
        shutil.copyfile(parallel / name, project / name)
    rows = invoke(compiler, project, ["cc", "--check", "pointer-owner-root.wove"])
    drops = [row for row in rows if row[0] == "retain-drop"]
    assert drops and all(row[-1] == "fixture_close" for row in drops)
    assert {row[1] for row in drops} <= {row[1] for row in rows if row[0] == "full-context"}


# Run each fixture under its own discovered build configuration and file identities.
def main():
    compiler = Path(sys.argv[1]).resolve()
    fixtures = Path(__file__).resolve().parent
    parallel = fixtures.parent / "cli/native/parallel"
    for check, files in ((check_context, fixtures), (check_record, parallel), (check_variadic, parallel),
                         (check_owner, parallel)):
        with TemporaryDirectory(prefix="native-plan-") as directory:
            check(compiler, files, Path(directory))
    print("native dependency plan fixtures passed")


if __name__ == "__main__":
    main()
