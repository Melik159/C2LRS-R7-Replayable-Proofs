<!-- SPDX-License-Identifier: Apache-2.0 -->

# Scientific limits

[Home](../../README.md) · [English](../en/limitations.md) · [Français](../fr/limites.md) · [Українська](../uk/limitations.md)

A conditional proof establishes an implication. When all assumptions hold, the conclusion follows. Applying it to a device also requires evidence that the device meets those assumptions. One admitted counterexample refutes a universal guarantee even when other executions succeed.

| Subject | Assumption and result | Boundary and reference |
|---|---|---|
| Origin | `SenderSound` assumes correct sender tags. `NoFreshForgery` excludes a valid tag without a prior send matching the counter and header. A faithful record of sends is needed. | At index zero this log has no strictly earlier send. These assumptions therefore exclude acceptance on the first attempt. No forgery probability computed. [P1](../../auth-replay/README.md). |
| Repetition | Each accepted counter is unique in a continuous trace. Accepting the same bytes later would require a tag valid for two counters. | A constant function illustrates the limit. The example observes no real BLAKE2s collision. [Examples](../../auth-replay/proofs/Examples.lean). |
| Model and implementation | P1 compares a formula and C++ fragments in harnesses with abstract cryptography. R7 relates admissible traces in the SW-13 domain. | Direction translation caveat in a variant outside the 18 assertions. No certified full translation. In R7, 12/12 witnesses addressed and 1/15 strict equality are distinct criteria. [P1](../../auth-replay/README.md), [SW-13](methods.md). |
| Persistence | A retained committed revocation record restores denial on boot. Failure may deny for this boot only. | Both copies can revert together to an authorized state. Global anti-rollback is refuted in the model. [SW-03 OPEN](remaining.md). |
| Progress | Following acceptance in the witness, successful release, retirement and commit suffice. Once effective, revocation remains safe on admitted software traces. | Total loss, no service, persistent driver or storage failure refute universal progress and a universal bound. [SW-10 PARTIAL](remaining.md). |
| Hardware | Guarantees stop at the last controlled software handoff. Previously submitted bytes may still leave the device. | No overall qualification of entropy, flash, scheduling, timing, compilation or radio. [R7 boundaries](limits.md), T1–T2, D1. |

[Verdict definitions](security-guarantees.md) · [Versions](version-differences.md) · [Remaining obligations](remaining.md)

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
