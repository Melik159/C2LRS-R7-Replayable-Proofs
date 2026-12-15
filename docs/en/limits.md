<!-- SPDX-License-Identifier: Apache-2.0 -->

# Assumptions and limits

[Home](../../README.md) · [Français](../fr/limits.md) · [Українська](../uk/limits.md) · [SEC-REVOKE](matrix.md)

| Boundary | Assumptions and scope |
|---|---|
| Configuration | TX and RX on ESP32 and ESP32-S3, SX127x, in the studied research configurations. Profiles rejected at build time remain excluded. |
| Management | Confirmed local command from the trusted handset. Trust in that connector precedes peer packet validation. |
| Protocol | Established session and checks of tag, direction, marker, identity and counter. Computational cryptographic security and full protocol composition remain unproved. |
| Concurrency | Sequentially consistent atomics, state gate before publication gate, one mutation at a time. Fresh nonzero generation after authenticated freshness evidence. No exhaustive target memory-model verification. |
| Outputs | Driver errors are propagated up to the last software-controlled API return. UART bytes and waveforms already handed to peripherals may complete. An observed handoff remains counted. |
| Persistence | The test bench preserves software data. Remount does not model every electrical failure. The `Failed` state blocks admission for the current boot without guaranteeing refusal after restart if no record survives. |
| Time | The model admits total loss, no RX service and indefinitely repeated errors. No real-time bound, RF measurement or hardware bench measurement. |

## Other systems and objectives

Standalone TX16S MK3 MAX / Heltec SX1262 firmware delivered at `b3b03c6` uses different entry points. Linkage study `ce94efe` found no callable request, write and reload path for revocation in those images. R7 results for this path do not transfer. That study is referenced only.

The fifteen rows concern SEC-REVOKE alone. Authentication, integrity, freshness and replay protection across the entire protocol remain separate objectives. No general firmware, binary, flash or hardware qualification follows.
