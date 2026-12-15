<!-- SPDX-License-Identifier: Apache-2.0 -->

# Versions, sources and transfer of results

[Home](../../README.md) · [English](../en/version-differences.md) · [Français](../fr/ecarts-versions.md) · [Українська](../uk/version-differences.md)

The letters identify revisions in the tables in this edition. The three research revisions require separate access. Only the public repository is needed for the [three replays](formal-verification.md).

| Reference | Commit | Scope |
|---|---|---|
| P | [a8e8c21](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/a8e8c21be80537475347d3283a1dd9c31e5bc267) | Public baseline, data record study and two revocation collections. |
| H | `980fb0c50a32862d75b2fddb0946764da2ad01fc` | Historical R7, source for the [first export](../SCIENTIFIC_SCOPE.md). |
| R | `c21ef5eca982145a07d7a39334fa54f619b93111` | Final R7, [matrix](matrix.md) and [final declarations](../../final/expected.txt). |
| A | `b3b03c69d0a05d0f6420157130990c8281b42e54` | Standalone derived from R6. D1, D2, L1 and E1. |

## Differences to check before transfer

| Aspect | R7 · H / R | A |
|---|---|---|
| [Threat](threat-model.md) | T1–T5 · Unchanged files across H, R and A. Research refines the revocation obligations. | Same threats, different entry points. Retained historical tables alone cannot describe a built image. |
| Platform | ExpressLRS 4.1.0 · ESP32 and ESP32-S3, transmitter and receiver for each chip, SX127x. [Scope](limits.md). | Standalone loops and six simulated pairs. First pair RadioMaster TX16S MK3 MAX and Heltec WiFi LoRa 32 V3 SX1262. D1–D2. |
| Revocation | Local confirmation, authenticated message, output retirement and persistence. SW-01 to SW-04, SW-08 to SW-12. | L1 · The first pair lacks the R7 request, decoding, write and readback path. Generation storage is separate. Do not generalize to other images. |
| Outputs | Serial and servo publications, retirement and driver failure. SW-09, SW-14. | D1, E1 section 7 · Four sequential checks then one serial handoff. Failure on the last fragment does not restore consumed counters. |
| Assessment | H → R · 9/15 → 13/15 for revocation alone. [Timeline](changelog.md). | No closure transferred. L1 examines an intermediate 11/15 milestone. E1 assesses records separately. |

## Source comparison

The [file table](../science/sources.csv) compares `cpp/include` to `components/c2lrs/src` without normalization. Of 15 common files, 15 match P in H, 10 in R and 9 in A. Both session core files, both integration files and the storage implementation differ in R and A. The storage header also differs in A. A 1 means matching SHA-256 hashes.

The [generic comparator](../../auth-replay/compare_snapshot.py) reports `UNKNOWN` on A, with six candidates per name and no whole-file match. E1 section 6 identifies the files through build inputs. The [15 ranges](../science/ranges.csv) from E4 match across P, H, R and A, inclusive endpoints. B denotes tag inputs, C the decision, CB both. This compares range bytes. Harnesses, dependencies and binaries require separate evaluation.

Matching bytes support reuse of local reasoning if preconditions, types and calls agree. L1 also identifies two identical guards. Extending the result requires connecting the initial state, session changes, concurrent calls, full command and binary effects to the property. Text identity alone is insufficient.

## Reading the scientific register

In [references.csv](../science/references.csv), T1–T5 identify the threat model, security model, traceability, R6 requirements and evidence summary. D1–D9 are engineering documents retained in A, including earlier revisions. L1 covers the first pair. E1–E4 identify the independent audit of 15 December 2026. SW-H and SW-R are the matrices, OUT the output report. `REFERENCE_ONLY` marks undistributed items. A hash lets the reader check a separately obtained copy.

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
