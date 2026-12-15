#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Compile the isolated final model and compare the full axiom report.
set -euo pipefail
cd -- "$(dirname -- "$0")"
sha256sum --quiet -c SHA256SUMS
exe=${LEAN:-../.tools/lean-4.19.0-linux/bin/lean}
if [[ ! -x $exe || -d $exe ]]; then
    echo "BLOCKED — set LEAN to the pinned executable (absolute path)." >&2
    exit 2
fi
exe=$(realpath -- "$exe")
digest=$(sha256sum < "$exe")
if [[ ${digest%% *} != 92c3d35b5bfaa5e0fea413a775d504cf46cd95e1345df61c2274f76779e7e023 ]]; then
    echo "BLOCKED — unexpected Lean executable." >&2
    exit 2
fi
work=$(mktemp -d)
echo "Build and audit logs in $work"
cp models/*.lean "$work/"
expected=$PWD/expected.txt
cd -- "$work"
export LEAN_PATH="$work"
for model in RevocationEndToEnd RevocationEndToEndR7 BoundedProgressR7 \
             ResidualGuaranteesR7 UniversalProgressImpossibilityR7 SW03SW10FinalVerdictsR7
do
    "$exe" -o "$model.olean" "$model.lean" 2>&1 | tee "$model.log"
done
"$exe" SW03SW10FinalVerdictsAudit.lean 2>&1 | tee audit.log
diff -u "$expected" audit.log
echo "PASS — SW-03 / SW-10 · 10 Lean declarations"
