<!-- SPDX-License-Identifier: Apache-2.0 -->

# Matrice de traçabilité des garanties

[Accueil](../../README.fr.md) · [English](../en/traceability-matrix.md) · [Français](../fr/matrice-de-tracabilite.md) · [Українська](../uk/traceability-matrix.md)

Les [formulations originales](../science/requirements.csv) sont celles des registres T3 et T4, dont les verdicts globaux concordent pour les huit lignes. T4 explicite l’effacement des secrets et situe la révocation à son effectivité. Les statuts en deuxième colonne restent historiques. La colonne des résultats précise les observations complémentaires. Le matériel reste `NOT_RUN` dans T4. [Versions et références](ecarts-versions.md).

**Versions** · P désigne les fragments publics, H et R les étapes historique et finale de R7, A le firmware autonome. V3 et V3.1 désignent les versions documentées dans [l’inventaire](fonctionnalites.md). Les codes SEC identifient les exigences de sécurité, SW les obligations logicielles.

**[Rejeux](verification-formelle.md)** · P1 authentification et anti-rejeu, P2 révocation historique, P3 déclarations finales. I signale une pièce interne. Une commande publique ne couvre que les éléments indiqués. Les essais sont identifiés comme tels.

| Menace | Objectif de sécurité | Fonctionnalité | Version | Hypothèses | Résultat démontré ou testé | Limites | Preuve | Reproductibilité |
|---|---|---|---|---|---|---|---|---|
| Injection | **SEC-AUTH** · Authentifier les paquets admis · `PARTIAL` | Marque avec clé | P | Journal fidèle, `SenderSound`, `NoFreshForgery` | Émission antérieure correspondante sous hypothèses | Sécurité de BLAKE2s non prouvée | [`authenticated_once_per_counter`](../../auth-replay/proofs/AuthReplay.lean), B01–B10 | P1 |
| Commande interdite | **SEC-AUTHZ** · Limiter la publication aux commandes autorisées · `CONDITIONAL` | Barrière de publication | H / R / A | Atomiques, état de session cohérent | H refuse une nouvelle acquisition après demande. A vérifie à nouveau le droit, observé sur hôte. | Pas de preuve pour tous les consommateurs autonomes | [R7R01, R7R04](../CLAIMS_TO_EVIDENCE.csv), E1–E2 | P2 + I |
| Ancien dialogue | **SEC-FRESH** · Exiger une preuve de fraîcheur de session · `PARTIAL` | Défis et confirmations | V3 / A | Aléa et état de génération fiables | Rejets de dialogues anciens testés, réservation différée observée | Âge réel et preuve complète ouverts | D3, D6, E2 | I |
| Doublons, désordre | **SEC-REPLAY** · Refuser un compteur consommé · `PARTIAL` | Fenêtre et progression | P / A | Trace continue, clé, session et sens fixes | Compteurs acceptés strictement croissants dans P. Doublon immédiat rejeté. | Octets rejoués tardivement sous hypothèse. Redémarrage exclu. | [`no_counter_twice`](../../auth-replay/proofs/AuthReplay.lean), C01–C08, E2 | P1 + I |
| Clé exposée ou invalide | **SEC-KEYS** · Charger, isoler, effacer les secrets · `PARTIAL` | Stockage, dérivation par sens | V3 / A / P | Fourniture et stockage fiables | Sélection de clé vérifiée localement. Tests de refus du chargement. | Extraction physique et effacement complet non établis | [B01–B10](../../auth-replay/README.fr.md), D5, E2 | P1 + I |
| Réutilisation après panne | **SEC-GEN** · Réserver des générations croissantes · `CONDITIONAL` | Deux copies et réservation | V3.1 / A | État récent conservé, ancrage fiable pour résister à la restauration | Réservation et reprise testées sous coupures simulées | Adaptateur d’ancrage non sélectionné sur le chemin A examiné | D6, T4, E1 section 8, E2 | I |
| Altération | **SEC-INTEGRITY** · Refuser les paquets et enregistrements critiques modifiés · `PARTIAL` | Marque et somme de contrôle du stockage | P / H / A | Même entrée et compteur pour le test de marque | Une marque seule modifiée est rejetée. Cas de corruption du stockage vérifié en H. | Une somme non secrète n’authentifie pas l’auteur | [`changed_tag_same_input_rejected`](../../auth-replay/proofs/AuthReplay.lean), [R7S01–04](../CLAIMS_TO_EVIDENCE.csv), E1 | P1 + P2 + I |
| Usage après révocation | **SEC-REVOKE** · Empêcher de nouveaux effets logiciels après révocation effective · `PARTIAL` | Refus, retrait et engagement | H / R | Gestion de confiance et état effectif atteint | Le nombre de remises reste fixe dans le modèle. 13/15 obligations closes en R. | SW-03 OPEN, SW-10 PARTIAL. [A](ecarts-versions.md). | [R7R09](../CLAIMS_TO_EVIDENCE.csv), [SW-01–15](matrix.md), [Lean](../../final/expected.txt) | P2 + P3 + I |

`PARTIAL` conserve une partie établie et un objectif restant. `CONDITIONAL` dépend de conditions explicites. La [matrice R7](matrix.md) détaille uniquement SEC-REVOKE sur quatre configurations. Ses statuts `CLOSED` concernent les critères logiciels correspondants. Aucun calcul de score ne combine ces tableaux.

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
