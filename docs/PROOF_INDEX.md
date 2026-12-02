<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Proof index

[English](PROOF_INDEX.md) · [Français](PROOF_INDEX.fr.md) ·
[Українська](PROOF_INDEX.uk.md)

The identifiers below are checked from the actual Lean axiom-audit output or
the named ESBMC assertion output. Counts are not accepted from documentation
alone.

## R7 end-to-end revocation model

Thirteen property theorems:

1. `R7.invalid_management_stutters`
2. `R7.valid_management_denies_and_requests`
3. `R7.wrong_identity_cannot_request`
4. `R7.replayed_counter_cannot_request`
5. `R7.owned_valid_request_drains`
6. `R7.failed_output_ack_cannot_retire`
7. `R7.persistence_failure_is_fail_closed_not_effective`
8. `R7.committed_reboot_refuses_admission`
9. `R7.effective_is_sticky`
10. `R7.no_software_handoff_after_effective`
11. `R7.no_software_handoff_after_effective_trace`
12. `R7.cleanup_cannot_overtake_effective`
13. `R7.scheduled_release_retirement_and_commit`

Three witnesses or honest counterexamples:

1. `R7.failed_persistence_reboot_is_not_durable`
2. `R7.honest_end_to_end_witness`
3. `R7.hardware_pending_witness_is_software_effective`

## R7 RC-output coverage model

Twelve property theorems:

1. `R7.RcOutputCoverage.path_enumeration_complete`
2. `R7.RcOutputCoverage.stale_generation_stutters`
3. `R7.RcOutputCoverage.zero_generation_stutters`
4. `R7.RcOutputCoverage.wrong_session_stutters`
5. `R7.RcOutputCoverage.effective_denies_every_path`
6. `R7.RcOutputCoverage.effective_is_sticky`
7. `R7.RcOutputCoverage.no_handoff_after_effective_trace`
8. `R7.RcOutputCoverage.current_authorized_command_handoffs_once`
9. `R7.RcOutputCoverage.serial_gate_refines_abstract_acceptance`
10. `R7.RcOutputCoverage.servo_gate_refines_abstract_acceptance`
11. `R7.RcOutputCoverage.denied_runtime_blocks_concrete_serial`
12. `R7.RcOutputCoverage.denied_runtime_blocks_concrete_servo`

## Negative Lean controls

`Negative.lean.txt` contains five false claims. A valid run requires Lean to
reject all five: unauthenticated revocation, incomplete output retirement,
failed persistence as effective, software completion as physical
cancellation, and volatile persistence failure as durable across reboot.

## C++ contracts

| Group | IDs | Count | Included implementation boundary |
|---|---:|---:|---|
| Runtime and persistence | `R7C01`–`R7C17` | 17 | Actual request, retirement, and persistence-service bodies |
| Refinement pipeline | `R7R01`–`R7R09` | 9 | Publication/output-retirement classes with explicit output abstraction |
| Revocation record | `R7S01`–`R7S04` | 4 | Actual record encode/decode implementation |

All 30 identifiers must pass in both ESBMC word models. See
`provenance/PROPERTIES.json` and `docs/CLAIMS_TO_EVIDENCE.csv` for individual
traceability.

## Standard axioms observed

The R7 axiom audit allows only Lean's observed standard axioms `propext` and
`Quot.sound`. The verification fails if it observes `sorryAx`,
`Classical.choice`, or a project-defined axiom.

