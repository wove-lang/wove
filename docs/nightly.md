<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Rolling nightly compiler

CI maintains one public prerelease and moving tag,
`nightly`. Normal releases are unchanged. Stable anonymous downloads are:

| Platform | Asset |
| --- | --- |
| Linux x86_64 | `wovec-linux-x86_64.tar.gz` |
| Linux ARM64 | `wovec-linux-arm64.tar.gz` |
| macOS ARM64 | `wovec-macos-arm64.tar.gz` |
| VS Code extension | `wove-language.vsix` |

Use `https://github.com/wove-lang/wove/releases/download/nightly/ASSET`.
The archives contain executable `wovec` and both project licenses. Clang and its
normal platform development tools must already be installed. No compiler source
tree, build configuration or authenticated GitHub session is needed to use them.

`provenance.json` records the exact source commit, originating workflow run/attempt,
actual compiler versions and hashes of all four payloads. `SHA256SUMS` covers
those payloads **and provenance.json**. It is the publication commit point;
the moving tag alone does not establish a downloaded compiler's provenance.

For example, download one platform into an empty directory with curl, without
GitHub credentials, and reject any failed check or changing checksum manifest:

```sh
set -eu
archive=wovec-linux-x86_64.tar.gz
base=https://github.com/wove-lang/wove/releases/download/nightly
for file in SHA256SUMS provenance.json "$archive"; do
    curl --fail --location "$base/$file" --output "$file"
done
grep -F -e '  provenance.json' -e "  $archive" SHA256SUMS > selected.sha256
shasum -a 256 -c selected.sha256
curl --fail --location "$base/SHA256SUMS" --output SHA256SUMS.again
cmp SHA256SUMS SHA256SUMS.again
python3 -c 'import json; print(json.load(open("provenance.json"))["commit"])'
tar -xzf "$archive"
./wovec --version
```

If any download, hash or manifest comparison fails, discard the set and retry the
whole download. SHA-256 here establishes consistency of HTTPS-delivered assets,
not an independent signature or an immutable pin. Save the verified provenance
and checksums when pinning a downstream run.

## Build and verification

Nightly runs on schedule or manually from `master`. In **Actions → CI → Run workflow**,
select `master` and check **Publish nightly**. Leave it unchecked to run the usual
tests. The equivalent publication command is `gh workflow run ci.yml --ref master -f nightly=true`.

The `CI / Nightly` job calls `.github/workflows/nightly.yml`, grouping
the existing build matrix, publisher and native verification inside one reusable
workflow. Pull requests show one skipped Nightly control. The build matrix builds
each compiler once. Publication uses its final `build/wovec` on each native runner
and the existing VSIX build. Before the publisher runs, all four matrix entries
must succeed. Each native entry packages its existing final compiler, extracts
it under `RUNNER_TEMP` outside the checkout, checks its embedded version against
the original build asset, checks a standalone Wove source and builds/runs it
through Clang. That source calls the platform's `abs` from `<stdlib.h>`.
Tar membership and regular-file modes are checked, including executable mode.

Inside that group, `Publish` uploads releases and the `Verify` matrix downloads
them; neither builds another compiler. One publisher downloads the complete artifact set, checks all source-commit and
byte-hash records, and stages every release asset. Only the publisher and cleanup job have
`contents: write` and read access to workflow-job results. The caller
grants that permission ceiling to the reusable workflow.
Actual build and post-publication verification jobs explicitly select read-only
permissions, as do the ordinary CI tests. PR Zero also runs
the isolated transaction tests.

After publication, three read-only native jobs download through public release
URLs with Python urllib, without tokens or cookies. Each checks provenance,
checksums and an unchanged checksum manifest, extracts the archive outside the
checkout and repeats the installed version/check/Clang-build test. No live
release or tag is used by development tests.

## Replacement and recovery

GitHub has no atomic multi-asset replacement operation. A serialized writer
stages and verifies all candidate assets, anonymously downloads their staged bytes,
and retains verified copies of the previous complete set under `_recovery-*`.
A durable `_nightly-transaction.json` records those hashes plus the prior tag and
release metadata before any stable asset is removed. Candidates use
`_candidate-RUN-ASSET` names. Underscore-prefixed assets are not install inputs.

The writer moves and confirms the tag before touching stable downloads. It then
replaces the four payloads and provenance individually, verifies each stable
download anonymously, updates release metadata, then replaces
`SHA256SUMS` **last** and anonymously verifies the complete new byte set. Readers
can see a partial replacement; their old or new checksum manifest must reject a
mixed set. There can also be a short 404 window for an asset. Retry rather than
installing unchecked bytes.

A caught API/download failure during replacement restores the prior payloads,
provenance and finally the checksum manifest before restoring the tag and
metadata. A rejected tag rollback therefore leaves a coherent prior download
set. The writer preserves matching assets on retry and blocks new publication
until the prior ref is confirmed. If the ref remains blocked, an operator
must resolve the reported GitHub rejection before publication can continue.
Keep the marker and backups intact for the next publisher. If the
runner is killed or recovery itself fails, the remote marker and backup assets
remain. The next serialized publisher resolves that transaction before starting
another. It accepts a pending set only after all three actual native verification
jobs from that exact workflow attempt succeeded; failed/cancelled/incomplete terminal checks cause restoration.
Still-running checks block a new publication. A rerun of an already committed
identical candidate can repeat its read-only checks without replacing assets.

A **post-publication native failure is not an immediate remote rollback**: those
jobs cannot write releases. It fails the nightly workflow and retains the
recoverable prior set until the next authorized publisher restores it. After all three
native checks pass, the cleanup job takes the same publication lock. It matches
the run, publication attempt and commit against the marker, rechecks the tag,
download hashes and job results, then deletes the recovery copies and the marker
last. A delayed job leaves a newer transaction alone. If cleanup is interrupted,
the next publisher can finish it.
A failed build never starts publication and leaves the prior nightly untouched.
There is no dated public release or retention workflow.

The concurrency group permits one writer at a time without cancelling an active
transaction. The persisted run ID and attempt prevent an older run, including an older
queued run that starts late, from overwriting or recovering a newer publication.
The first nightly has no earlier working set to restore; failed initial
publication leaves no usable checksum-verified install until a later success.

Local transaction controls, with an in-memory GitHub transport and no live writes:

```sh
python3 -m unittest discover -s tests/nightly -v
gh actions-lock --verify
```
