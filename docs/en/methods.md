<!-- SPDX-License-Identifier: Apache-2.0 -->

# Verification methods

[Home](../../README.md) · [Français](../fr/methods.md) · [Українська](../uk/methods.md) · [SEC-REVOKE](matrix.md)

## Reading a closure decision

The matrix associates each obligation with a criterion, code scope, proof evidence, tests and a boundary. `CLOSED` means that the campaign finds the criterion met within that scope. `PARTIAL` records a result with a remaining objective. `OPEN` marks an unmet obligation. A check that detects an expected counterexample may pass while the property remains open.

| Evidence | What it establishes |
|---|---|
| Lean 4.19.0 | Kernel checking of propositions over the stated definitions and assumptions. The final replay compares all ten lines of the axiom report. Only `propext` appears among axioms used. |
| ESBMC 8.6.0 | Bounded C++ harness checks. The first export has 17 runtime and persistence contracts, 9 local refinement contracts and 4 record contracts, under 32- and 64-bit data models, unwind bound 260 and a lock-free atomic assumption. |
| Software tests | Host scenarios, controlled mutations and simulated interruptions. Detection of injected regressions in exercised cases. |
| Experimental build results | Hashes, SDK objects, link maps, ELF inspection and rebuilds identify inputs and linked calls. Machine-code semantics remain unproved. |
| External assumptions | [Contracts and boundaries](limits.md) specify what software observations cannot measure. |

## Relating an execution to a model

For SW-13, the relation links a state representing firmware to an official concrete state and then to an abstract state. It preserves identity, management counter, publication, outputs, persistence, configuration, authorization, cleanup and driver handoff count. It also preserves the decisions to publish and to acknowledge withdrawal.

For covered calls from the initial state, simulation checks each call domain at the intermediate state and expands that call into a finite official trace. An internal step may correspond to an empty trace if observations agree and the relation holds for subsequent steps. Partial cleanup and stale notification consumption are the two internal cases studied. The model abstracts physical completion while retaining every software handoff.

The campaign combines `covered_calls_compose_under_final_relation`, retry, transport loss, failure and readmission lemmas with checks of bodies and callers. The theorem `global_composition_replays_session_lifecycle_from_initial` checks one particular trace. General arguments come from the simulation lemmas. Connecting these representations to source also uses harnesses, inventory and call analysis. The [evidence index](../../final/provenance.csv) identifies unexported files.
