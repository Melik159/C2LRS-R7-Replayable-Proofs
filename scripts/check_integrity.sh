#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Mélik Lemariey
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail
script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
if ! command -v python3 >/dev/null; then
  echo "BLOCKED: python3 missing"
  exit 2
fi
exec python3 "$script_dir/verify.py" integrity "$@"

