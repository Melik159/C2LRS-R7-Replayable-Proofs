<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Reproducibility

[English](REPRODUCIBILITY.md) · [Français](REPRODUCIBILITY.fr.md) ·
[Українська](REPRODUCIBILITY.uk.md)

## Requirements

- Linux x86-64.
- Python 3, a C++ compiler, `tar`, `zstd`, and `unzip`.
- Approximately 4 GiB available memory for the configured ESBMC limit.
- Network access once, only to retrieve pinned upstream tool archives.

Install the exact tools:

```bash
python3 scripts/install_tools.py
```

The installer verifies archive and executable SHA-256 values from
`scripts/TOOLCHAIN.json`. Existing tools may be supplied with `LEAN=...` and
`ESBMC=...`; their executable hashes must still match.

## Main command

```bash
./scripts/verify.sh
```

Individual phases:

```bash
./scripts/check_integrity.sh
./scripts/verify_lean.sh
./scripts/verify_cpp.sh
```

Each run creates a new timestamped directory under `results/runs/`. The source
tree is not modified. Exit status is `0` for `PASS`, `1` for `FAIL`, and `2`
for `BLOCKED`.

## What is checked

1. Every sealed input file matches `SHA256SUMS`; unexpected persistent files
   are rejected.
2. Lean compiles the R6 dependency and both R7 models.
3. Both axiom-audit files are evaluated and exact declaration names are
   matched.
4. All five false Lean claims are rejected.
5. ESBMC checks all 30 named contracts in 32- and 64-bit models.
6. A temporary mutation that disables the publication request is detected.
7. The final summary keeps global firmware qualification at
   `NOT_ESTABLISHED`.

## Clean-copy check

To test independence from a local checkout, copy the repository without
`.git`, `.tools`, or `results/runs`; install the pinned tools in the copy and
run `./scripts/verify.sh`. No script contains a dependency on a private source
path.

## Docker

The Dockerfile pins the base image by digest and installs the same verified
tools. Docker improves environment repeatability but is not itself a proof of
the claims.

