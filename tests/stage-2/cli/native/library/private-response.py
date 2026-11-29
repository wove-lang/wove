# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from pathlib import Path

Path("private.rsp").write_text('-funsigned-char -include "private C only.h"\n')
Path("nested.rsp").write_text('@private.rsp\n')
