# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
from pathlib import Path

from frontend_probe import check_frontend

check_frontend([json.loads(line) for line in Path("clang.jsonl").read_text().splitlines()])
