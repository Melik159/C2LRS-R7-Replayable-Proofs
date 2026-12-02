<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Résultat du rejeu de référence

[English](RESULTS.md) · [Français](RESULTS.fr.md) ·
[Українська](RESULTS.uk.md)

Un rejeu du paquet propre a été exécuté le 2 décembre 2026 avec les
exécutables verrouillés Lean 4.19.0 et ESBMC 8.6.0.

| Contrôle | Résultat |
|---|---:|
| Fichiers persistants scellés | `PASS` |
| Théorèmes de propriété R7 | 25 / 25 `VERIFIED` |
| Témoins R7 | 3 / 3 `VERIFIED` |
| Propositions Lean volontairement fausses | 5 / 5 `REJECTED` |
| Contrats C++ nommés | 30 / 30 dans les modèles 32 et 64 bits |
| Mutation neutralisant la demande | Détectée (`PASS`) |
| Rejeu indépendant depuis une copie vierge | `PASS` |
| Contrats C++ directs des sorties RC | 21 `NOT PUBLICLY REPRODUCED` |
| Qualification globale du firmware | `NOT ESTABLISHED` |

Les journaux et rapports structurés exacts sont conservés dans
`results/reference/`. Ils attestent l'exécution observée ; le vérificateur
public recalcule néanmoins chaque résultat et ne se fie pas à ces compteurs
stockés.
Le rejeu indépendant restauré figure dans `results/restoration/summary.json`.

Les axiomes standards Lean observés sont `propext` et `Quot.sound`. Aucun
`sorryAx`, `Classical.choice`, axiome projet, `sorry` ou `admit` n'a été admis.

Le SHA-256 du `summary.json` de référence figure dans `SHA256SUMS`.

