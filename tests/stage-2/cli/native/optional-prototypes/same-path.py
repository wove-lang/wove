#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Assert that a text-to-JSON compatibility retry observes identical source context."""

import base64
import json
import os
from pathlib import Path
import sys


# Record normal fixture arguments and compare both optional-prototype observations.
def main():
    arguments = sys.argv[1:]
    with Path(os.environ['WOVE_CLANG_LOG']).open('a') as output:
        output.write(json.dumps(arguments) + '\n')
    source = Path(arguments[-1]) if arguments else None
    # Presence and ordinary compile actions continue through the original test toolchain.
    if source is not None and source.is_file() and b'wvpr_optional_prototype_' in source.read_bytes():
        normalized = ['-ast-dump' if item == '-ast-dump=json' else item
                      for item in arguments if item != '-fno-color-diagnostics']
        record = {'path': str(source), 'source': base64.b64encode(source.read_bytes()).decode(),
                  'arguments': normalized}
        saved = Path('.prototype-observation.json')
        # The retry must use the same concrete filename, exact C bytes, and effective arguments.
        if saved.exists():
            assert json.loads(saved.read_text()) == record
        else:
            saved.write_text(json.dumps(record))
    program = json.loads(os.environ['WOVE_REAL_CLANG'])
    os.execvp(program[0], [*program, *arguments])


if __name__ == '__main__':
    main()
