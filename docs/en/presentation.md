<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS and the command path

[Home](../../README.md) · [English](../en/presentation.md) · [Français](../fr/presentation.md) · [Українська](../uk/presentation.md)

A stick movement becomes a sequence of bytes. Even after recognizing a frame, the receiver must decide whether the sender is allowed to issue commands, the message is intact and it is still admissible. An exact copy can retain a valid tag. The receiver therefore keeps state between messages. [Specification and assumptions](threat-model.md) · D3, T2.

**Transmitter → untrusted radio link → message verification → authorization to publish → driver → peripheral**

Publishing makes a command available to the output software. A handoff occurs when the software passes the work to the driver. Completing physical transmission is a third event. [Example of output retirement](results.md).

| Need | Practical question | Scope |
|---|---|---|
| Authentication | Did a paired peer send this message? | Conditional origin, shared secret. T2, D3. |
| Integrity | Did protected data change? | Keyed tag. D3, D4. |
| Replay protection | Has this counter already been used? | Continuous session state. [Proof](../../auth-replay/README.md). |
| Authorization | Is the command still allowed? | Separate decision at publication. D1, D8. |
| Confidentiality | Can an observer read traffic? | Radio secrecy is unclaimed. T2. |
| Availability | Will a command arrive on time? | Total loss is allowed. T1, [progress](remaining.md). |

## Choose the right scope

**Integration.** ExpressLRS 4.1.0 supplies the communication environment for the integrated firmware. R7 studies revocation on four SX127x configurations, transmitting and receiving on ESP32 and ESP32-S3. D8 describes an earlier stage. [Campaign history](changelog.md).

**Standalone.** The independent path uses the C++ core with its own inputs and outputs. Reuse depends on board variant, role, band and interface. Nine built images and six simulated pairs do not validate a physical device. Standalone radio frames do not interoperate with ExpressLRS. D1, D2, L1.

**Engineering review** · [Features](features.md) → [Version differences](version-differences.md) → [Limits](limitations.md).

**Scientific review** · [Requirements](traceability-matrix.md) → [Methods](formal-verification.md) → [Historical evidence](../PROOF_INDEX.md).

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
