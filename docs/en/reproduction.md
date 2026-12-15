<!-- SPDX-License-Identifier: Apache-2.0 -->

# Reproducing the results

[Home](../../README.md) · [Français](../fr/reproduction.md) · [Українська](../uk/reproduction.md) · [SEC-REVOKE](matrix.md)

## Run all three experiments

Use Linux x86-64, Git, Bash, Python 3.10 or later, GNU tools including `sha256sum` and `diff`, `tar`, `zstd`, `unzip`, a C++ compiler and memory for the verifier’s 4 GiB limit. Network access is needed for cloning and initial downloads. No private firmware or board is required.

```bash
git clone https://github.com/Melik159/C2LRS-R7-Replayable-Proofs.git
cd C2LRS-R7-Replayable-Proofs
git rev-parse HEAD
```

Keep the printed identifier and compare it with the reviewed revision. Avoid creating logs at the repository root because the integrity check flags unexpected files. Run each line after the previous one succeeds.

```bash
python3 scripts/install_tools.py
./scripts/check_integrity.sh
./auth-replay/replay.sh
./scripts/verify.sh
./final/replay.sh
```

The [tool lock](../../scripts/TOOLCHAIN.json) pins Lean 4.19.0 and ESBMC 8.6.0. The installer checks archives and executables under `.tools/`. Checks run offline after installation. Expect `INTEGRITY: PASS` then the [per-experiment results](formal-verification.md). Runners interpret expected negative failures. A nonzero runner exit requires checking its log.

## Independent measurement on 15 December 2026

Timing reported by the evaluator on a Linux x86-64 computer with 16 GB of memory and Python 3.10.12. These observations apply to that machine, excluding installation. Raw timing logs for this observation are not included here.

| Runner | Observed duration |
|---|---|
| P1 · `./auth-replay/replay.sh` | 28.878 s |
| P2 · `./scripts/verify.sh` | 56.011 s |
| P3 · `./final/replay.sh` | 7.246 s |
| **Total of three replays** | **92.135 s** |

Timings vary with processor, available memory, disk access and load. They imply no time bound. [P1 in detail](../../auth-replay/README.md) · [Traceability matrix](traceability-matrix.md).

## Choose the result to check

Run commands from a clean checkout root on Linux x86-64. Use Bash, Python 3.10 or later, standard GNU utilities including `sha256sum`, and `diff`. Verify repository or archive provenance through a trusted channel. An included manifest detects accidental change without authenticating the publisher.

### A · Ten final SW-03 and SW-10 declarations

Install the [Lean 4.19.0](https://github.com/leanprover/lean4/releases/tag/v4.19.0) distribution. Compare the archive SHA-256 to [TOOLCHAIN.json](../../scripts/TOOLCHAIN.json) and adjust the absolute path. Both commands work offline after installation.

```bash
./scripts/check_integrity.sh
LEAN=/opt/lean-4.19.0-linux/bin/lean ./final/replay.sh
```

The [script](../../final/replay.sh) verifies its own manifest and the executable, builds six modules in a fresh temporary directory and runs the seventh file, the [audit](../../final/models/SW03SW10FinalVerdictsAudit.lean). It compares the full output against [ten expected lines](../../final/expected.txt) and prints the log directory. Success ends with `PASS — SW-03 / SW-10 · 10 Lean declarations`. A missing or mismatched executable yields `BLOCKED`. Compilation or audit discrepancies stop replay. The full distribution and host system are part of the trusted environment.

### B · First export at its original reference

To install both upstream tools, also provide `tar`, `zstd`, `unzip`, a C++ compiler and enough memory for the 4 GiB ESBMC limit. Initial download requires network access.

```bash
python3 scripts/install_tools.py
./scripts/verify.sh
```

The individual checks are `./scripts/verify_lean.sh` and `./scripts/verify_cpp.sh`. After installation, `./final/replay.sh` also finds Lean under `.tools/`. The [historical report](../../results/reference/summary.json) records 25 R7 theorems, 3 witnesses, 5 rejected negative claims, 30 contracts under both data models and one detected mutant. The [second report](../../results/restoration/summary.json) preserves the restoration result. The R6 dependency is excluded from these counts. The historical verifier writes to `results/runs/` and does not run A. This edition changes the number of sealed files.

The Docker alternative from the first export runs only B. Building downloads dependencies. The mounted directory must be writable for logs.

```bash
docker build -t c2lrs-r7-proofs .
docker run --rm -v "$PWD:/work" c2lrs-r7-proofs
```

### C · Reported results

The 21 direct output contracts, full inventory, campaign native tests and mutants, remounts, SDK chain and images for SW-12, composition lemmas and complete SW-13 harnesses are not fully available here. The [index](../../final/provenance.csv) records reference hashes relative to each study under `research/formal-verification/`. `REFERENCE_ONLY` identifies a file that is not included. A digest cannot replace the bytes.

None of these commands certifies the entire matrix, physical effects or standalone firmware. Keep same-named files in `lean/Proofs/` and `final/models/` separate.
