<!-- SPDX-License-Identifier: Apache-2.0 -->

# Versions, sources et transférabilité

[Accueil](../../README.fr.md) · [English](../en/version-differences.md) · [Français](../fr/ecarts-versions.md) · [Українська](../uk/version-differences.md)

Les lettres ci-dessous identifient les révisions dans les tableaux de cette édition. Les trois références de recherche sont consultables sous contrôle d’accès. Seul le dépôt public suffit pour les [trois rejeux](verification-formelle.md).

| Référence | Commit | Périmètre |
|---|---|---|
| P | [a8e8c21](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/a8e8c21be80537475347d3283a1dd9c31e5bc267) | Base publique, étude des enregistrements et deux corpus de révocation. |
| H | `980fb0c50a32862d75b2fddb0946764da2ad01fc` | R7 historique, source du [premier export](../SCIENTIFIC_SCOPE.fr.md). |
| R | `c21ef5eca982145a07d7a39334fa54f619b93111` | R7 finale, [matrice](matrix.md) et [déclarations finales](../../final/expected.txt). |
| A | `b3b03c69d0a05d0f6420157130990c8281b42e54` | Autonome issue de R6. D1, D2, L1 et E1. |

## Écarts avant tout transfert

| Point | R7 · H / R | A |
|---|---|---|
| [Menace](modele-de-menace.md) | T1–T5 · Fichiers inchangés entre H, R et A. La recherche affine les obligations de révocation. | Mêmes menaces, autres points d’entrée. Les tableaux historiques conservés ne décrivent pas à eux seuls une image. |
| Plateforme | ExpressLRS 4.1.0 · ESP32 et ESP32-S3, émetteur et récepteur pour chaque puce, SX127x. [Périmètre](limits.md). | Boucles autonomes et six paires simulées. Première paire RadioMaster TX16S MK3 MAX et Heltec WiFi LoRa 32 V3 SX1262. D1–D2. |
| Révocation | Confirmation locale, message authentifié, retrait des sorties et persistance. SW-01 à SW-04, SW-08 à SW-12. | L1 · Sur la première paire, aucun chemin R7 de demande, décodage, écriture ou relecture. Le stockage des générations est distinct. Ne pas généraliser aux autres images. |
| Sorties | Publications série et servos, retrait et erreur du pilote. SW-09, SW-14. | D1, E1 section 7 · Quatre validations séquentielles puis une remise série. Le refus du dernier fragment ne restaure pas les compteurs déjà consommés. |
| Décision | H → R · 9/15 → 13/15 pour la seule révocation. [Chronologie](changelog.md). | Aucun transfert de clôture. L1 décrit un jalon intermédiaire à 11/15. E1 évalue les enregistrements séparément. |

## Comparaison des sources

Le [tableau des fichiers](../science/sources.csv) confronte `cpp/include` à `components/c2lrs/src` sans normalisation. Sur 15 fichiers communs, 15 sont identiques à P pour H, 10 pour R et 9 pour A. Les deux fichiers du cœur de session, ceux de l’intégration et l’implémentation du stockage diffèrent dans R et A. L’en-tête de stockage diffère aussi dans A. Un 1 indique l’égalité des empreintes SHA-256.

Le [comparateur générique](../../auth-replay/compare_snapshot.py) renvoie `UNKNOWN` sur A, avec six homonymes pour chaque nom et aucune égalité complète. E1 section 6 localise les fichiers utilisés à partir des entrées de construction. Les [15 plages](../science/ranges.csv) du relevé E4 coïncident dans P, H, R et A, bornes incluses. B désigne les entrées du calcul de la marque, C la décision, CB les deux. La comparaison porte sur les octets des plages. Les harnais, leurs dépendances et les binaires doivent être évalués séparément.

La correspondance permet de réutiliser l’analyse locale si les préconditions, types et appels restent les mêmes. L1 relève aussi deux gardes identiques. Pour étendre le résultat, il faut relier l’état initial, les changements de session, les appels concurrents, la commande entière et les effets du binaire à la propriété. L’identité de texte ne suffit pas.

## Lire le registre scientifique

Dans [references.csv](../science/references.csv), T1–T5 désignent la menace, le modèle de sécurité, la traçabilité, les exigences R6 et la synthèse des preuves. D1–D9 identifient les documents d’ingénierie conservés dans A, y compris les versions antérieures. L1 est le rapport sur la première paire. E1–E4 identifient l’audit indépendant du 15 décembre 2026. SW-H et SW-R désignent les matrices, OUT le rapport des sorties. `REFERENCE_ONLY` signale des pièces non distribuées. Une empreinte permet de contrôler une copie obtenue séparément.

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
