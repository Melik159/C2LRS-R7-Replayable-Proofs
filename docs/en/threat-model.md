<!-- SPDX-License-Identifier: Apache-2.0 -->

# Reference threat model

[Home](../../README.md) · [English](../en/threat-model.md) · [Français](../fr/modele-de-menace.md) · [Українська](../uk/threat-model.md)

This account follows `docs/full/THREAT_MODEL.md`, lines 3–33. The three classes describe possible capabilities. The right column states where evidence stops. Objectives and trust conditions are cross-referenced to T2–T5 and the [matrix](traceability-matrix.md).

| Adversary and capabilities | Trust assumptions | Intended protection | Coverage and limit |
|---|---|---|---|
| **Network and radio** · observe, copy, delay, drop, reorder, alter or inject packets. Repeatedly exercise the parser and session transitions. | The adversary initially knows no valid pair key. Local provisioning is conditionally trusted. | Authenticity, integrity, freshness and replay rejection. | In-session counters checked. Conditional origin. Interference may interrupt service. [Records](../../auth-replay/README.md). |
| **Software** · exploit logic, memory, concurrency, storage or rollback defects in firmware and dependencies. | Checks rely on the represented atomic operations and interleavings. Arbitrary kernel or scheduler compromise is outside the model. | Isolate session state, control outputs and deny when prerequisites fail. | Tested code fails closed without the required lock-free atomic. Checks remain local. [Method](methods.md). |
| **Physical** · read or replace flash, restore an earlier filesystem or firmware, attach a debugger, disturb power or compromise a key. | No tamper resistance, hardware monotonic counter, verified boot or hardware security module assumed without target qualification. | Protect secrets and prevent recovery of prohibited state. | Interrupted writes simulated. Coherent rollback can undo denial. [Witness](remaining.md). |

## Events in the original document

1. Passive observation and unauthenticated injection.
2. Replay, duplication, reordering and counter wraparound.
3. Link loss and session expiry.
4. Revocation before, during or after command publication.
5. Interrupted persistent writes, reboot and restoration of state.
6. Concurrent calls from interrupts, tasks and command consumers.
7. Output already submitted to serial or direct memory access peripherals.
8. Unavailable entropy, credentials, storage or atomic operations.

**Original boundary.** Physical rollback resistance, authenticated delivery and persistence of revocation, cancellation after handoff, generated code correctness and target timing lack an end-to-end guarantee. R7 covers selected steps under assumptions. [Version comparison](version-differences.md).

## Traceability

The scientific register T1-A, T1-H and T1-R records identical bytes at all three revisions. The original English file has restricted access because no redistribution licence was identified for it. The summary above preserves its scope. Each campaign has its own formal scenarios.

Git blob · `df84064166d1028384f6277bba1e812cc282d548`

256-bit secure hash (SHA-256) · `20173c550b984fdb0ecaabc459f1ab0ece0629dcee0d7c6ad7bdd6fe9882acda`

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
