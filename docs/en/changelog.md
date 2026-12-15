<!-- SPDX-License-Identifier: Apache-2.0 -->

# Scientific changelog

[Home](../../README.md) · [Français](../fr/changelog.md) · [Українська](../uk/changelog.md) · [SEC-REVOKE](matrix.md)

## From the first export to the final matrix

The [original public commit](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb) carries citation version `R7-public-evidence-1`. Its research source is `980fb0c50a32862d75b2fddb0946764da2ad01fc`. The table reconstructs the research matrices. Research identifiers do not resolve as Git links in the public repository.

| Reference | Closed | Change |
|---|---:|---|
| `980fb0c` | 9/15 | Initial selection of Lean proofs and C++ contracts. Partial inventory and local correspondence. |
| `f427eb9` then `b5579d3` | 11/15 | SW-09 propagates withdrawal errors. SW-05 closes the four-configuration inventory. |
| `96c0728` | 11/15 | All 12 witnesses addressed within their domains. Composition remains partial. |
| `16ac136` then `4496e90` | 12/15 | Integration and validation of SW-12 on production storage paths. |
| `a262c11` through `fabfdaf` | 13/15 | Equality classification, withdrawal retry, Serial1 lifecycle and session transitions. SW-13 closes at the last milestone. |
| `c21ef5e` | 13/15 | Impossibility results under the original assumptions for SW-03 and SW-10. |

The separate twelve-row acceptance matrix also changes. RA-05 (propagation) moves from `PARTIAL` to `SATISFIED`. RA-10 (refinement) moves from `NOT_SATISFIED` to `SATISFIED`. RA-06 through RA-09 remain `CONDITIONAL`. These criteria do not add to the fifteen obligations.

## Interpreting earlier documents

The [historical open list](../OPEN_OBLIGATIONS.md) describes the first corpus. The inventory and simulation gaps have since been addressed within the campaign’s software scope. Production inputs for fully reproducing these results remain outside this export. The 21 direct output contracts remain excluded. Binary proof and hardware qualification remain outside scope.

The [historical register](../CLAIMS_TO_EVIDENCE.csv) and its logs are preserved. The [new index](../../final/provenance.csv) applies to the final model. The R7 module has evolved. Adding the two theorem counts would combine different versions and levels of evidence.
