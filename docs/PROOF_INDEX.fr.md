<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Index des preuves

[English](PROOF_INDEX.md) · [Français](PROOF_INDEX.fr.md) ·
[Українська](PROOF_INDEX.uk.md)

Les identifiants sont vérifiés dans la sortie réelle de l'audit d'axiomes Lean
ou dans les assertions nommées d'ESBMC. Un décompte documentaire seul n'est pas
accepté.

## Modèle R7 de révocation de bout en bout

Treize théorèmes de propriété :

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

Trois témoins ou contre-exemples honnêtes :

1. `R7.failed_persistence_reboot_is_not_durable`
2. `R7.honest_end_to_end_witness`
3. `R7.hardware_pending_witness_is_software_effective`

## Modèle R7 de couverture des sorties RC

Douze théorèmes :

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

## Contrôles négatifs Lean

`Negative.lean.txt` contient cinq propositions fausses. Une exécution valide
exige leur rejet : révocation non authentifiée, retrait incomplet, échec de
persistance présenté comme effectif, achèvement logiciel présenté comme
annulation physique et échec volatile présenté comme durable après redémarrage.

## Contrats C++

| Groupe | Identifiants | Nombre | Frontière d'implémentation incluse |
|---|---:|---:|---|
| Runtime et persistance | `R7C01`–`R7C17` | 17 | Corps réels de demande, retrait et service de persistance |
| Pipeline de raffinement | `R7R01`–`R7R09` | 9 | Classes de publication/retrait avec abstraction explicite des sorties |
| Enregistrement de révocation | `R7S01`–`R7S04` | 4 | Encodage/décodage réel de l'enregistrement |

Les 30 identifiants doivent passer dans les deux modèles de mots ESBMC. La
traçabilité individuelle figure dans `provenance/PROPERTIES.json` et
`docs/CLAIMS_TO_EVIDENCE.csv`.

## Axiomes standards observés

L'audit R7 autorise uniquement les axiomes standards Lean observés `propext` et
`Quot.sound`. La vérification échoue en présence de `sorryAx`,
`Classical.choice` ou d'un axiome propre au projet.

