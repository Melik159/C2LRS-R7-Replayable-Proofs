<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Reference replay result

[English](RESULTS.md) · [Français](RESULTS.fr.md) ·
[Українська](RESULTS.uk.md)

A clean package replay was executed on 2026-12-02 with the pinned Lean 4.19.0
and ESBMC 8.6.0 executables.

| Check | Result |
|---|---:|
| Sealed persistent files | `PASS` |
| R7 property theorems | 25 / 25 `VERIFIED` |
| R7 witnesses | 3 / 3 `VERIFIED` |
| Deliberately false Lean claims | 5 / 5 `REJECTED` |
| Named C++ contracts | 30 / 30 in both 32- and 64-bit models |
| Disabled-request mutation | Detected (`PASS`) |
| Independent clean-copy replay | `PASS` |
| Direct RC-output C++ contracts | 21 `NOT PUBLICLY REPRODUCED` |
| Whole-firmware qualification | `NOT ESTABLISHED` |

The exact reference logs and structured reports are preserved under
`results/reference/`. Their presence demonstrates the observed run; the public
verifier still recomputes every result and does not trust these stored counts.
The independently restored run is recorded in `results/restoration/summary.json`.

Observed Lean standard axioms were `propext` and `Quot.sound`. No `sorryAx`,
`Classical.choice`, project axiom, `sorry`, or `admit` was accepted.

The reference `summary.json` SHA-256 is recorded in `SHA256SUMS`.

