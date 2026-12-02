<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Open obligations

[English](OPEN_OBLIGATIONS.md) · [Français](OPEN_OBLIGATIONS.fr.md) ·
[Українська](OPEN_OBLIGATIONS.uk.md)

The public verification result remains `PARTIAL`. The following obligations
are not closed by this repository:

1. Public replay of the 21 direct RC-output C++ contracts against the actual
   production-derived Serial/UART and servo/RMT/PWM bodies.
2. Exhaustive whole-program proof that no alternate producer, callback, ISR,
   queue, DMA path, or consumer bypasses the revocation protocol.
3. Machine-checked refinement from every Lean transition to the complete C++
   execution path.
4. Compiler and runtime preservation of the verified source assumptions.
5. Semantic proof of the ESP32 and ESP32-S3 binaries.
6. Cancellation or bounded drainage of commands already accepted by hardware
   peripherals before effective software revocation.
7. Hardware validation of persistent revocation under power interruption and
   storage faults.
8. Hardware-rooted anti-rollback and authenticated boot.
9. Worst-case end-to-end failsafe timing, including the remaining 25 ms budget
   after the 75 ms silence threshold.
10. Hardware qualification, RF testing, and operational safety assessment.
11. Equivalent atomic guarantees for ESP32-C3 and ESP8285; these targets remain
    unsupported fail-closed in the scientific baseline.

Closing a local model or contract does not automatically close any later
layer. Evidence must be added at the layer where the obligation exists.

