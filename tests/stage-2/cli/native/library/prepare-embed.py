# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from pathlib import Path

Path("payload.bin").write_bytes(bytes([42]) * 131072)
