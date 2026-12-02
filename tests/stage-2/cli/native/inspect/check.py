# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise saved declaration queries through the normal final compiler."""

import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import time


METADATA = '\n(:copyright "Copyright (c) 2026 wove contributors")\n(:license "SPDX-License-Identifier: MIT OR Apache-2.0")\n'


def module(path, name, forms):
    path.write_text(f"(module {name}{METADATA}{forms}\n)\n", encoding="utf-8")
    return path.read_bytes()


def main():
    compiler = str(Path(sys.argv[1]).resolve())
    with TemporaryDirectory(prefix="wove-inspect-") as temporary:
        root = Path(temporary).resolve()
        marker = root / "clang-called"
        trap = root / "clang-trap"
        trap.write_text(f'#!/bin/sh\nprintf called > "{marker}"\nexit 86\n')
        trap.chmod(0o755)
        env = dict(os.environ, CLANG=str(trap))
        env.pop("WOVE_NATIVE_PLAN", None)
        library = root / "library.wove"
        source = module(library, "library", '''
(:doc "A multibyte prefix: λ.")
(fn target (:doc `Return the borrowed input.`)
    (:expect (issues "gh:wove-lang/wove:1555") (tests "navigation.wove"))
    (params (bytes (& ([] u8)))) (returns (& ([] u8)) (from bytes))
    (body (return (& bytes))))
(fn repeated (params) (returns i32)
    (body (let value 1i32) (return value)))
(fn extra (:pragma (cfg (flag extra))) (params) (returns i32) (body (return 2i32)))
(fn off (:pragma (cfg (flag off))) (params) (returns i32) (body (return 3i32)))
(fn identity (generic (type T)) (params (value T)) (returns T) (body (return value)))
(type Alias i32)
(struct Item (fields (value Alias)))
(fn noted (:note (fn opaque (params) (returns i32))) (params) (returns i32) (body (return 0i32)))
(fn untouched (params) (returns i32) (body (return (call nonexistent))))
''')
        entry = root / "main.wove"
        module(entry, "entry", '''
(use wove-file "./library.wove" (only (as target renamed)))
(fn repeated (params) (returns i32) (body (return 99i32)))
''')
        config = {"profiles": [{"name": "default", "entry": {"bin": {"main.wove": "$MISSING_OUTPUT"}},
                                 "cc": {"defines": ["extra=0"]}},
                                {"name": "other", "entry": {"bin": {"library.wove": None}},
                                 "cc": {"defines": []}}]}
        (root / "wovec.jsonc").write_text(json.dumps(config))

        def query(path, offset, *options, status=0):
            run = subprocess.run([compiler, "inspect", "declaration", str(path), str(offset), *options],
                                 cwd=root, env=env, capture_output=True, timeout=30)
            assert run.returncode == status, (run.returncode, run.stdout, run.stderr)
            assert run.stdout.endswith(b"\n"), run
            data = json.loads(run.stdout)
            assert data["schema_version"] == 1, data
            assert not marker.exists(), "navigation launched Clang"
            return data

        at = source.index(b"target")
        start = time.monotonic()
        first = query(library, at)
        elapsed = (time.monotonic() - start) * 1000
        assert first["complete"] and first["status"] == "complete", first
        assert first["configuration"]["profile"] == "default", first
        assert first["roots"] == [str(entry.resolve())], first
        declaration = first["declaration"]
        assert declaration["name"] == "target" and declaration["kind"] == "fn", first
        assert declaration["path"] == str(library.resolve()), first
        assert declaration["name_span"] == {"start": at, "end": at + 6}, first
        assert declaration["resolved_signature"] is None and declaration["semantic_status"] == "not_analyzed", first
        assert any("(from bytes)" in item["source"] for item in declaration["authored_contract"]), first
        assert len(declaration["expectations"]) == 2, first
        assert declaration["expectations"][0]["value"] == "gh:wove-lang/wove:1555", first
        assert declaration["documentation"][0]["text"] == "Return the borrowed input.", first
        generic = query(library, source.index(b"identity"))
        assert generic["declaration"]["name"] == "identity", generic
        assert any("(generic (type T))" == item["source"] for item in generic["declaration"]["authored_contract"]), generic
        assert query(library, source.index(b"Alias i32"))["declaration"]["kind"] == "type"
        assert query(library, source.index(b"Item (fields"))["declaration"]["kind"] == "struct"
        assert query(library, source.index(b"opaque"))["declaration"]["name"] == "noted"
        assert declaration["documentation"][0]["source"] == '(:doc `Return the borrowed input.`)', first
        assert query(library, at) == first, "identical requests must be deterministic"
        assert query(library, source.index(b"(let value") + 5)["declaration"]["name"] == "value"
        assert query(entry, entry.read_bytes().index(b"repeated"))["declaration"]["path"] == str(entry)
        assert query(library, source.index(b"extra (:pragma"))["declaration"]["name"] == "extra"
        assert query(library, source.index(b"off (:pragma"))["declaration"] is None
        cleared = query(library, source.index(b"extra (:pragma"), "--clear-defines")
        assert cleared["declaration"] is None and cleared["snapshot"] != first["snapshot"], cleared
        other = query(library, at, "--profile", "other")
        assert other["configuration"]["profile"] == "other" and other["roots"] == [str(library)], other
        assert query(library, len(source))["status"] == "not_found"
        assert query(library, len(source) + 1, status=1)["status"] == "unavailable"

        # A saved change invalidates source-bound identities even when offsets stay valid.
        library.write_bytes(source.replace(b"Return the borrowed input.", b"Keep the borrowed input."))
        changed = query(library, at)
        assert changed["snapshot"] != first["snapshot"], changed
        assert "Keep the borrowed input." in changed["declaration"]["documentation"][0]["source"]
        library.write_bytes(source)

        # The selected file remains inspectable when another imported module fails admission.
        broken = root / "broken.wove"
        broken.write_text("(module broken")
        module(entry, "entry", '(use wove-file "./library.wove" (only target))\n(use wove-file "./broken.wove" (only))')
        partial = query(library, at, status=1)
        assert partial["status"] == "partial" and not partial["complete"], partial
        assert partial["declaration"]["name"] == "target" and partial["diagnostics"], partial

        # No toolchain guesses target-dependent selection, even with a valid file.
        target = root / "target.wove"
        target_source = module(target, "target_cfg", '(fn linux_only (:pragma (cfg (os "linux"))) (params) (returns i32) (body (return 1i32)))')
        unavailable = query(target, target_source.index(b"linux_only"), str(target), status=1)
        assert unavailable["status"] == "unavailable" and not unavailable["complete"], unavailable
        assert any(item["code"] == 100 for item in unavailable["diagnostics"]), unavailable

        # Explicit roots work outside the project defaults; a source alias resolves canonically.
        (root / "wovec.jsonc").write_text(json.dumps({"profiles": [{}]}))
        assert query(library, at)["configuration"]["profile"] == "default"
        (root / "wovec.jsonc").unlink()
        alias = root / "alias.wove"
        alias.symlink_to(library.name)
        assert query(alias, at)["declaration"]["path"] == str(library), alias
        for invalid in ["-1", "4294967296", "3x"]:
            run = subprocess.run([compiler, "inspect", "declaration", str(library), invalid], cwd=root,
                                 env=env, capture_output=True, timeout=30)
            assert run.returncode and not run.stdout, run
            assert json.loads(run.stderr)["location"]["kind"] == "argv", run
        missing = subprocess.run([compiler, "inspect", "declaration", "absent.wove", "0"], cwd=root,
                                 env=env, capture_output=True, timeout=30)
        assert missing.returncode == 1 and not missing.stdout, missing
        assert json.loads(missing.stderr)["location"]["file"] == "absent.wove", missing
        help_run = subprocess.run([compiler, "help", "inspect"], cwd=root, env=env, capture_output=True, timeout=30)
        assert help_run.returncode == 0 and b"BYTE_OFFSET" in help_run.stdout, help_run
        assert library.read_bytes() == source, "inspection changed source metadata"
        assert not marker.exists()
        large = root / "large.wove"
        large_source = module(large, "large", '(fn huge (:doc `' + '"' * 1100000 + '`) (params) (returns i32) (body (return 1i32)))')
        truncated = query(large, large_source.index(b"huge"), status=1)
        assert truncated["status"] == "truncated" and not truncated["complete"], truncated
        print(f"inspect declarations: passed; small graph {elapsed:.1f} ms")


if __name__ == "__main__":
    main()
