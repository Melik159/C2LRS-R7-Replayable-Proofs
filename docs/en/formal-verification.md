<!-- SPDX-License-Identifier: Apache-2.0 -->

# Formal verification and tests

[Home](../../README.md) · [English](../en/formal-verification.md) · [Français](../fr/verification-formelle.md) · [Українська](../uk/formal-verification.md)

A proof answers a precisely stated question. A test records what happened with chosen inputs. The [reproduction commands](reproduction.md) rerun three experiments. The logs below define the expected results.

| Method | Question answered | Boundary |
|---|---|---|
| Lean 4.19.0 | Does the kernel validate each proof step given definitions, hypotheses and axioms? | Fidelity to firmware requires separate evidence. |
| ESBMC 8.6.0 | The bounded C++ verifier looks for a symbolic input violating an assertion in a test environment called a harness. | Loop bounds, types and substitutions define scope. Two word sizes do not represent two tested boards. |
| Native tests | Does a host build respond as expected to the given scenarios? | Simulated peripherals in D1. |
| Regression tests | Does a previously fixed scenario still behave correctly after changes? | Known cases only. [SW-15](matrix.md). |
| Negative control | Does a false claim fail for the expected reason? | A missing tool or timeout establishes nothing. |
| Mutation | Does the check catch a deliberately introduced defect in a variant? | Limited to injected defects. |
| Reproducible build | Do two builds with fixed inputs produce identical bytes? D1, E1. | Identical binaries can reproduce the same defect. |
| SHA-256 | Does the 256-bit hash match the manifest? | Authenticate manifest origin separately. |

Here DATA denotes a data record, SEC a security requirement and SW a software obligation. A tag is a value computed with a key to verify a message. An unwinding bound limits the loop iterations explored.

## Publicly reproducible results

| Experiment | Lean | C++ | Evidence |
|---|---|---|---|
| P1 · Authentication and replay protection | 21 theorems and lemmas, 12 examples, 5 false claims rejected. | 18 distinct assertions (8 + 10) at 32 and 64 bits, bound 34. Two negative ESBMC controls yield the expected 64-bit counterexamples. | [Summary](../../auth-replay/evidence/summary.txt) · [Axioms](../../auth-replay/evidence/axioms.txt) · [Examples](../../auth-replay/proofs/Examples.lean) |
| P2 · Historical revocation | 25 R7 theorems, 3 witnesses, 5 false claims rejected. R6 dependency excluded from count. | 30 contracts (17 + 9 + 4) at 32 and 64 bits, bound 260. One mutant caught. | [Report](../../results/reference/summary.json) · [Contracts](../CLAIMS_TO_EVIDENCE.csv) |
| P3 · SW-03 / SW-10 | 10 final declarations checked against the expected axiom report. | No C++ check in P3. | [Audit](../../final/expected.txt) · [Model](../../final/models/SW03SW10FinalVerdictsR7.lean) |

P1 replaces cryptographic computation with symbolic output or an observer. P2 checks runtime and persistence, local refinement and records. A witness establishes possibility. P3 also checks impossibility results. [R7 methods](methods.md) · [DATA study](../../auth-replay/README.md).

## Referenced results

The [R7 matrix](matrix.md) reports **13/15 CLOSED**, **SW-03 OPEN**, **SW-10 PARTIAL** solely for SEC-REVOKE on four research configurations. Public experiments do not recompute this count. The register marks the 21 direct serial and servo contracts `NOT_PUBLICLY_REPRODUCED`. They are separate from the 30 P2 contracts. Production harnesses, campaign mutations, rebuilds and standalone tests remain reported results. [Provenance](../../final/provenance.csv) · [Limits](limitations.md).

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
