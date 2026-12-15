<!-- SPDX-License-Identifier: Apache-2.0 -->

# The fifteen SEC-REVOKE software obligations

[Home](../../README.md) · [Français](../fr/matrix.md) · [Українська](../uk/matrix.md) · [SEC-REVOKE](matrix.md)

The status columns compare the research matrices at `980fb0c` and `c21ef5e`. The first public edition offered selected evidence without this fifteen-row matrix.

**H** marks supporting evidence in the historical replay, **L** a conclusion in the final Lean replay and **C** a referenced campaign result. An H entry alone cannot reproduce the closure decision for a row. [Replay guide](reproduction.md) · [Trilingual CSV](../matrix.csv)

| ID | Obligation | 980fb0c | c21ef5e | Evidence | Result and scope |
|---|---|---|---|---|---|
| SW-01 | Integrate a legitimate production management caller | CLOSED | CLOSED | C | Local confirmation and queued command. Linked caller and missing-caller mutant. Handset trusted. |
| SW-02 | Authenticate, direction-check, identity-bind and anti-replay the request | CLOSED | CLOSED | H + C | Model rejects wrong identity and reused counter. Protocol test and tag mutant. Cryptographic security assumed. |
| SW-03 | Make revocation resistant to restoration or deletion of old persistent state | OPEN | OPEN | L | Lean counterexample with coherent restoration. Reboot from clear state permits the session again. |
| SW-04 | Fail closed on torn, corrupt, unreadable or failed persistent state | CLOSED | CLOSED | H + C | 105 simulated bytewise interruptions. A total failure may leave no durable record. Refusal holds for the current boot. |
| SW-05 | Prove a complete inventory of RC producers, consumers and Session instances | PARTIAL | CLOSED | C | 1,524 translation units, one instance per program, 19 member calls inventoried, 17 checks and 5 negative controls. |
| SW-06 | Serialize Session mutations and publication against revocation | CLOSED | CLOSED | H + C | R7C01–17 contracts and threaded test. A request prevents new acquisition. |
| SW-07 | Specify and enforce the treatment of an already engaged RC transaction | CLOSED | CLOSED | H + C | The prior owner may finish. Withdrawal waits for release. R4 ordering scenario. |
| SW-08 | Invalidate pending project-owned RC software state | CLOSED | CLOSED | C | Channels, notifications, serial queues and servos. Extracted path and two mutants. |
| SW-09 | Propagate every UART/servo/driver withdrawal error before acknowledgement | PARTIAL | CLOSED | C | 27 checks, 13 mutants and two RX ELF inspections. An error blocks acknowledgement at the API boundary. |
| SW-10 | Prove bounded progress from request to effective revocation | PARTIAL | PARTIAL | L | Lean establishes a finite successful trace and refutes universal guarantees in the model. |
| SW-11 | Refuse a committed or malformed revocation at reboot before session establishment | CLOSED | CLOSED | H + C | Reboot theorem and revoked or corrupt record tests. Depends on retained data. |
| SW-12 | Verify the true production bodies on every critical step | PARTIAL | CLOSED | C | Descriptor routing, readback and two mirrors. 14 scenarios, 4 recovery tests, 5 R7 tests and 28 calls per image. |
| SW-13 | Prove a whole-program refinement from Lean to production C++ | OPEN | CLOSED | C | Simulation of admissible traces, errors, interleavings and readmission. 12/12 scoped witnesses. 1/15 strict equality. |
| SW-14 | Cover every supported runtime protocol and output configuration | CLOSED | CLOSED | H + C | 40 configuration rows, 14 RC or derived handoffs, 50 checks. Closure limited to supported targets. |
| SW-15 | Demonstrate that verification detects deliberate security regressions | CLOSED | CLOSED | H + C | Five false Lean claims rejected. Campaign of 4 compiled, 6 source and 2 real-path mutants. |

**9/15 → 13/15 CLOSED** · SW-03 OPEN · SW-10 PARTIAL

The four changes concern SW-05, SW-09, SW-12 and SW-13. The denominator excludes the global security requirements. [Scope and assumptions](limits.md) · [History](changelog.md)

## What can be reproduced

| Access | Results and evidence |
|---|---|
| Public · H | [First register](../CLAIMS_TO_EVIDENCE.csv) and [report](../../results/reference/summary.json). 25 R7 theorems, 3 witnesses, 5 negative controls, 30 bounded contracts under both 32 and 64 bits, one detected mutant. |
| Public · L | [Ten Lean declarations](../../final/expected.txt) for SW-03 and SW-10, including conditional guarantees and refutations in the model. |
| Documentary reference | Both status columns, totals from 9/15 to 13/15 and RA criteria come from research matrices. See both versions of `SOFTWARE_OBLIGATIONS_MATRIX.csv` and `ACCEPTANCE_CRITERIA_MATRIX.csv` in the [index](../../final/provenance.csv). The standalone study is cited by identifier `ce94efe` under [limits](limits.md). |
| Internal campaign, not distributed · C | All remaining production figures and observations in C rows, including tests, campaign mutants, SDK checks, the 21 excluded direct output contracts, SW-12 and SW-13 composition. The 12/12 and 1/15 counts are reported results. The index includes references to `SW13ReachableComposition.lean` and `SW13_UNIVERSAL_EQUALITIES_MATRIX.csv`. |
| Unproved | Physical durability, radio qualification, binary semantics, overall security and transfer to the standalone pair. Refutations in L are proved results under the stated assumptions. |

A `REFERENCE_ONLY` digest identifies a missing file. Its content cannot be checked here. Every status is a documented campaign decision even where some evidence is public.
