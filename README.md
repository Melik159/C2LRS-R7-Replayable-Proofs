<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS R7 — Replayable Formal Verification Evidence

**C2Spectrum Research — Embedded Firmware Security**

[English](README.md) · [Français](README.fr.md) ·
[Українська](README.uk.md)

> This repository contains evidence for selected formally verified properties
> and local C++ verification contracts. It does **not** establish complete
> firmware correctness, binary-level assurance, hardware qualification, or
> operational safety.

This standalone package exports authentic, publishable C2LRS R7 evidence from
source commit `980fb0c50a32862d75b2fddb0946764da2ad01fc`. Some source file names,
namespaces, and historical records retain the earlier `SecureLRS` identifier
so that the verified evidence remains byte-identical and traceable. They are
legacy implementation identifiers, not the public project name. This package
contains no private firmware tree, device key, deployment configuration, or RF
procedure.

## Publicly replayable evidence

- 25 R7 Lean property theorems: 13 for end-to-end software revocation and 12
  for RC-output coverage.
- 3 R7 Lean witnesses, including honest boundary witnesses and one retained
  persistence counterexample.
- 5 deliberately false Lean claims that the verifier must reject.
- 30 named local C++ contracts checked with ESBMC under both 32-bit and 64-bit
  data models: 17 runtime/persistence, 9 refinement-pipeline, and 4 persistent
  record contracts.
- Exact SHA-256 integrity checks and pinned Lean 4.19.0 / ESBMC 8.6.0 tools.

The R6 model dependency is also compiled. Its 9 property theorems and 4
witnesses are not added to the R7 public claim count above.

The private R7 campaign additionally verified 21 direct RC-output C++
contracts against production-derived bodies. Those bodies are not exported
because their publication and GPLv3/private-source boundary has not been
cleared. Consequently, this public package does **not** claim to replay those
21 contracts or the complete firmware path.

## Reproduce

On Linux x86-64:

```bash
python3 scripts/install_tools.py
./scripts/verify.sh
```

Or with Docker:

```bash
docker build -t c2lrs-r7-proofs .
docker run --rm -v "$PWD:/work" c2lrs-r7-proofs
```

The verifier derives the result counts from actual Lean and ESBMC output. A
missing or mismatched tool is reported as `BLOCKED`; it is never converted to
`PASS`.

Expected summary after a successful run:

```text
INTEGRITY: PASS
LEAN THEOREMS: 25/25 VERIFIED
LEAN WITNESSES: 3/3 VERIFIED
LEAN NEGATIVE CLAIMS: 5/5 REJECTED
CPP CONTRACTS: 30/30 VERIFIED (32-bit and 64-bit)
DIRECT RC-OUTPUT C++ CONTRACTS: NOT PUBLICLY REPRODUCED (21)
GLOBAL FIRMWARE QUALIFICATION: NOT ESTABLISHED
```

## Scientific scope

The Lean proofs establish properties of explicit transition systems. The
ESBMC runs establish bounded source-level contracts for the included C++
functions under their documented assumptions. The package does not provide a
machine-checked whole-program Lean-to-C++ refinement, proof of compiler
correctness, semantic proof of the generated binaries, or hardware timing/RF
qualification.

See [scientific scope](docs/SCIENTIFIC_SCOPE.md),
[proof index](docs/PROOF_INDEX.md),
[reference results](docs/RESULTS.md),
[naming and provenance](docs/NAMING_AND_PROVENANCE.md),
[reproduction instructions](docs/REPRODUCIBILITY.md), and
[open obligations](docs/OPEN_OBLIGATIONS.md).

## Provenance and licensing

Every exported source has a recorded origin and SHA-256. Original C2Spectrum
contributions in this package are Apache-2.0. ExpressLRS-derived GPLv3 firmware
is excluded, not relicensed. See [licensing](docs/LICENSING.md) and
`provenance/`.

Scientific author: **Mélik Lemariey**, Founder — C2Spectrum  
Contact: `ceo@c2spectrum.com` · <https://c2spectrum.com>

