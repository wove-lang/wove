#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Record and forward a native tool using an external host recipe."""

import json
import os
from pathlib import Path
import sys


# Observe exact argv and apply only externally declared response or mutation operations.
def main():
    directory = Path(__file__).resolve().parent
    options = json.loads((directory / 'tool.json').read_text())
    arguments = sys.argv[1:]
    # Complete words remain distinct in the append-only observation journal.
    with (directory / 'calls.jsonl').open('a') as journal:
        journal.write(json.dumps(arguments) + '\n')
    rewrite = options.get('rewrite')
    # A mutation witness fires once, at the declared tool argument boundary.
    if rewrite and not (directory / 'rewritten').exists():
        selected = all(word in arguments for word in rewrite.get('when_all', []))
        selected = selected and all(word not in arguments for word in rewrite.get('when_none', []))
        # The data file supplies both old and replacement bytes, never Python language assertions.
        if selected:
            path = Path(rewrite['path'])
            path.write_bytes(path.read_bytes().replace(rewrite['from'].encode(), rewrite['to'].encode()))
            (directory / 'rewritten').touch()
    write = options.get('write')
    # A file payload is admitted only at the externally declared native observation boundary.
    if write and not (directory / 'written').exists():
        selected = all(word in arguments for word in write.get('when_all', []))
        selected = selected and all(word not in arguments for word in write.get('when_none', []))
        # This generic write can change an input or create a previously undiscovered file.
        if selected:
            path = Path(write['path'])
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(bytes.fromhex(write['hex']))
            (directory / 'written').touch()
    # A declared response models a native tool independently of the source language.
    response = options.get('response')
    # Optional complete-word conditions isolate a response to one declared command boundary.
    if response is not None and all(word in arguments for word in response.get('when_all', [])) and all(word not in arguments for word in response.get('when_none', [])):
        sys.stdout.write(response.get('stdout', '') * response.get('stdout_repeat', 1))
        sys.stderr.write(response.get('stderr', '') * response.get('stderr_repeat', 1))
        return response.get('exit', 0)
    program = options['program']
    os.execv(program, [program, *arguments])


# The shared runner installs this script as the public single-executable tool.
if __name__ == '__main__':
    raise SystemExit(main())
