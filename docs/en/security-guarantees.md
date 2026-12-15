<!-- SPDX-License-Identifier: Apache-2.0 -->

# Security guarantees and assumptions

[Home](../../README.md) · [English](../en/security-guarantees.md) · [Français](../fr/garanties-de-securite.md) · [Українська](../uk/security-guarantees.md)

The [traceability matrix](traceability-matrix.md) starts with risk. Read each row with its version, precise proof object and reproducible experiment in mind. The following distinctions explain the results without changing verdicts.

| Term | Meaning here | Example |
|---|---|---|
| Threat considered | Capability allowed by the scenario. | Restoring files. T1. |
| Threat covered | A checked protection addresses a specific case. | Immediate in-session duplicate. [DATA](../../auth-replay/README.md). |
| Trust assumption | Condition taken as given in the reasoning. | Local origin of the request. [SW-01](matrix.md). |
| Proved property | Statement established for the specified definitions. | Uniqueness of an accepted counter. [`no_counter_twice`](../../auth-replay/proofs/AuthReplay.lean). |
| Conditional property | Conclusion depends on a premise still to be justified in the real system. | Origin under `SenderSound` and `NoFreshForgery`. [Study](../../auth-replay/README.md). |
| Unproved property | Evidence is insufficient for a conclusion. | Correctness of machine code. T5. |
| Out of scope | No guarantee claimed in this study. That alone does not establish a vulnerability. | Jamming resistance. T1. |
| Refuted in the model | An allowed case contradicts the universal statement. | Universal revocation progress. [SW-10](remaining.md). |

## Three separate decisions

1. **Accept a record.** Acceptance advances the next minimum beyond the selected counter. Failure preserves the minimum for that call. Repeating this reasoning proves uniqueness without assuming perfect cryptography. [Lean trace](../../auth-replay/proofs/AuthReplay.lean).

2. **Authorize a command.** A requires four valid records. Publication permission must still be checked. D1, E1 section 7. [Inventory](features.md).

3. **Make revocation effective in R7.** Publication must be idle, outputs retired, denial committed and the session unauthorized. Driver handoff count then stays constant along any finite sequence of modelled software events. External restoration is treated separately. [Results](results.md).

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
