<!-- SPDX-License-Identifier: Apache-2.0 -->

# Évolution scientifique

[Accueil](../../README.fr.md) · [English](../en/changelog.md) · [Українська](../uk/changelog.md) · [SEC-REVOKE](matrix.md)

## Du premier export à la matrice finale

Le [commit public initial](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb) porte la version bibliographique `R7-public-evidence-1`. Sa source scientifique est `980fb0c50a32862d75b2fddb0946764da2ad01fc`. Le tableau reconstitue les statuts des matrices de recherche. Les identifiants scientifiques ne sont pas des liens Git du dépôt public.

| Référence | Clôtures | Évolution |
|---|---:|---|
| `980fb0c` | 9/15 | Sélection initiale de preuves Lean et de contrats C++. Inventaire partiel et correspondance locale. |
| `f427eb9` puis `b5579d3` | 11/15 | SW-09 propage les erreurs de retrait. SW-05 clôt l’inventaire sur les quatre configurations. |
| `96c0728` | 11/15 | Les 12 témoins sont traités dans leurs domaines. La composition reste partielle. |
| `16ac136` puis `4496e90` | 12/15 | Intégration et validation de SW-12 sur les vrais chemins de stockage. |
| `a262c11` à `fabfdaf` | 13/15 | Étude des égalités, reprise du retrait, cycle Serial1 et transitions de session. SW-13 est close au dernier jalon. |
| `c21ef5e` | 13/15 | Verdicts d’impossibilité sous les hypothèses initiales pour SW-03 et SW-10. |

La grille distincte de douze critères d’acceptation évolue aussi. RA-05 (propagation) passe de `PARTIAL` à `SATISFIED`. RA-10 (raffinement) passe de `NOT_SATISFIED` à `SATISFIED`. RA-06 à RA-09 restent `CONDITIONAL`. Ces critères ne sont pas ajoutés aux quinze obligations.

## Interpréter les anciens documents

La [liste historique des travaux ouverts](../OPEN_OBLIGATIONS.fr.md) décrit les limites du premier corpus. Les lacunes d’inventaire et de simulation ont reçu des réponses dans le périmètre logiciel de la campagne. Les entrées de production nécessaires à leur reproduction complète restent absentes de cet export. Les 21 contrats directs de sortie restent exclus. La preuve du binaire et la qualification matérielle restent hors périmètre.

Le [registre historique](../CLAIMS_TO_EVIDENCE.csv) et ses journaux sont conservés. Le [nouvel index](../../final/provenance.csv) s’applique au modèle final. Le module R7 a évolué. Additionner les deux décomptes de théorèmes compterait des résultats à des versions et niveaux différents.
