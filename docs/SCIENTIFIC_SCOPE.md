<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Scientific scope

[English](SCIENTIFIC_SCOPE.md) · [Français](SCIENTIFIC_SCOPE.fr.md) ·
[Українська](SCIENTIFIC_SCOPE.uk.md)

## Baseline

- Campaign: C2LRS R7, `SEC-REVOKE` and focused RC-output coverage.
- Exported source commit: `980fb0c50a32862d75b2fddb0946764da2ad01fc`.
- R6 baseline commit: `bfc98e47932d584865d439a442f047a4ab4a486f`.
- Tools: Lean 4.19.0 and ESBMC 8.6.0, pinned by SHA-256.
- Historical scientific verdict: `PARTIAL`.

## What this package establishes

The Lean files establish the named invariants for the included transition
systems. In particular, they model authenticated and identity-scoped
revocation requests, publication retirement, persistent revocation state,
software handoff denial after effective revocation, session/generation checks,
and the enumerated RC-output abstractions.

The C++ harnesses exercise the included Apache-2.0 implementation bodies and
check 30 named assertions with bounded model checking under 32- and 64-bit
data models. The runtime harness directly includes the implementation
translation units; the refinement harness uses output booleans as an explicit
abstraction boundary; the record harness checks encode/decode and corruption
rejection.

## Assurance layers

| Layer | Public result | Meaning |
|---|---|---|
| Lean model | `MODEL_PROVED` for named theorems | Kernel-checked properties of the explicit model |
| Included C++ | `SOURCE_CHECKED` for 30 local contracts | Bounded ESBMC checks under stated assumptions |
| Lean → C++ | `PARTIAL` | Selected gate correspondences, no whole-program simulation proof |
| Full firmware | `NOT_ESTABLISHED` | Private integration and all alternate paths are not in this package |
| Binary semantics | `NOT_ESTABLISHED` | Reproducible builds are not a semantic binary proof |
| Hardware / timing / RF | `NOT_ESTABLISHED` | No flash, RF operation, or hardware qualification |

## Deliberate boundary

`softwareRevocationEffective` ends at the controlled software output boundary.
A transfer already accepted by UART, RMT, PWM, DMA, or another peripheral may
be physically irreversible. The model preserves this fact through
`hardwarePending`; it does not convert it into a cancellation guarantee.

The private campaign's 21 direct RC-output C++ contracts are not included.
Their dependencies cross a GPLv3/private firmware publication boundary. Their
historical result may be cited as private evidence, but it is not a publicly
replayable result of this repository.

