<!-- SPDX-License-Identifier: Apache-2.0 -->

# Functional inventory

[Home](../../README.md) · [English](../en/features.md) · [Français](../fr/fonctionnalites.md) · [Українська](../uk/features.md)

This inventory covers all eleven families in the identified documents. V3 and V3.1 are documented protocol and integration stages, R6 the historical baseline. [H and R](version-differences.md) denote the R7 milestones, A standalone and P the public fragments. Shared rows describe related functionality at the indicated evidence levels. Configurator checks belong to the management host.

**Reading guide** · Functions are documented at the stated level unless marked absent. Source presence, a build, a linked call, a host scenario and a board measurement are five distinct observations. D, E, L, T and OUT are [internal references](../science/references.csv). Lean and B/C links point to public evidence.

## 1. Identities and keys

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3 / A | Load a pair secret separate from firmware, its identity, key identifier and epoch. | Format and load rejection tests. D4, E2. | Trusted local provisioning. No certified hardware identity. |
| V3 / A | Derive keys per direction and wipe temporary or partial secrets. | Session oracle and direction tests. D4–D5, E1. | Physical erasure unverified. |
| V3.1 · tool | Create pairs in batches, manage an encrypted vault, rotate and export credentials. | Local configurator, rotation and tampering tests. D7, D9. | Local rotation does not revoke devices. Trusted host required. |

## 2. Mutual authentication

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3 / A | Exchange generations, challenges and responses bound to earlier messages to check the peer. | Eight stages specified, 35 admission cases tested. D3–D5, E2. | No computational proof of the complete exchange. |
| V3 / A | Confirm both directions. The receiver may accept data after transmitter confirmation before the exchange ends. | Confirmation and duplicate scenarios. D3, E1 section 7. | Public study starts with given session state. |

## 3. Cryptographic protection and integrity

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3 / P / A | Authenticate 15-byte DATA records with keyed BLAKE2s, 8-byte output. Include direction, full counter and header. | [B01–B10](../../auth-replay/README.md), 800 internal comparisons. D4, E2. | Inputs observed, primitive abstracted. |
| V3 | Separate computation domains, check arguments and computation state. Send only the prepared control record. | Hardening and differential oracle. D4–D5. | No claim of radio encryption. |

## 4. Replay protection

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3 / P / A | Recover the full counter from 6 bits in a forward window of 32. Reject the maximum value. | [C01–C08](../../auth-replay/README.md), window boundary tested. D3, E2. | No real-time age bound. |
| P / A | Advance on success, preserve this call’s counter on rejection. Reject immediate duplicates. | [Lean proof](../../auth-replay/proofs/AuthReplay.lean), host tests E2. | Late byte replay depends on tag-to-counter binding. |

## 5. Sessions and freshness

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3 | Distinguish initial synchronization, freshness evidence and authorization. Limit identical confirmation retries. | Specification and admission scenarios. D3–D4. | Synchronization alone grants no command authority. |
| V3.1 / A | Bind random values to the session and defer receiver reservation until freshness is validated. | Recovery and rejection while pending. D6, E2. | Actual entropy and scheduling need qualification. |
| V3.1 | Reject zero, repeated or unavailable random output and stop when the draw budget expires. | Simulated faults. D5–D6, E2. | Fault detectors do not prove randomness quality. |

## 6. Link loss and reboot

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| R6 / R | Close authorization on transport loss, defer reset during publication. Discard stale notifications after readmission. | R6 order documented, R7 composition reported. D8, [SW-13](results.md). | Depends on recovery service. |
| A | Stop authorization after 75 ms without accepted publication. Restart admission using radio replies and after separate reboots. | Six simulated pairs, link or input loss. D1, E2. | Software threshold. The downstream controller has its own timeout. |

## 7. Pairing revocation

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| H / R | Confirm locally, queue and verify a request bound to session, direction, identity and counter. | [SW-01, SW-02](matrix.md), model checks and internal tests. | Trusted handset. Delivery not guaranteed. |
| H / R | Block new publication, let the owner finish, retire outputs and commit denial. | [SW-06–SW-11](matrix.md), contracts and theorems. | May remain pending. [Counterexamples](remaining.md). |
| A | First delivered pair lacks the R7 revocation path. | Linkage inspection L1. [Differences](version-differences.md). | No R7 guarantee transferred. |

## 8. Persistence and faults

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3.1 / A | Reserve blocks of generations, write and reread both copies. Reject obsolete or inconsistent formats. | 315 simulated interruptions. D6, E2. | No established hardware monotonic reference. |
| R | Distinguish absence from read failure, synchronize, close and reread both revocation copies. Deny on failure. | [SW-04, SW-12](results.md), 105 interruptions and software remount reported. | Without a commit, denial may last only for this boot. |

## 9. Radio control outputs

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| A | Carry 16 Crossfire serial protocol (CRSF) channels in four records. Check types, consecutive counters, tags and authorization before a handoff. | Each channel changed, last fragment tampered with. D1, E1, E2. | DATA proof covers one record. |
| R6 / R | Serialize publication and session updates. Check generations, invalidate channels, clear notifications and propagate driver errors. | R6 guards, extended R7 serial and servo checks. D8, [SW-06–09, SW-14](matrix.md). | 21 internal direct contracts. Physical completion outside proof. |
| R6 | Also guard saving servo fallback positions. | Configuration path examined. D8, T4. | No physical position confirmed. |

## 10. Hardware and software compatibility

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| H / R | Integrate functions in ExpressLRS 4.1.0 on four SX127x research configurations. | Builds and linkage inspection. [Scope](limits.md), OUT. | No extension to other profiles. |
| A | Use one radio chain and one fixed channel per image. One-way serial output to the controller. | Nine rebuilt images, six simulated pairs. D1, D2, E1. | No controller telemetry, frequency hopping, Gemini mode or ExpressLRS radio interoperability. |

## 11. Diagnostics and monitoring

| Version | Documented function and purpose | Check and evidence | Boundary |
|---|---|---|---|
| V3 / V3.1 | Count control protection and random generator rejections. Distinguish read error from absence. | Mechanisms documented, failures tested. D5–D6. | Counter visibility in each image unverified. |
| V3.1 · tool | Inspect inventory, pair registry and recent configurator events. | Local functions documented. D7, D9. | Mutable local log, clear metadata. Remote monitoring unestablished. |

D2 · The six simulated combinations pair the TX16S MK3 MAX with two Heltec boards, Waveshare and both LilyGO variants, and the EMAX Nano900 module with Waveshare. Physical variants need confirmation. No standalone image was delivered for the iFlight ESP8285 receiver. D6 documents refusal without an accepted entropy source.

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
