#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail
cd -- "$(dirname -- "$0")"
sha256sum --quiet -c SHA256SUMS
root=$(cd .. && pwd)
exec python3 -B replay.py \
    --lean "${LEAN:-$root/.tools/lean-4.19.0-linux/bin/lean}" \
    --esbmc "${ESBMC:-$root/.tools/esbmc/release/bin/esbmc}" \
    --public-include "$root/cpp/include"
