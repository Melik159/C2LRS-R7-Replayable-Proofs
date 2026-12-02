<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Périmètre scientifique

[English](SCIENTIFIC_SCOPE.md) · [Français](SCIENTIFIC_SCOPE.fr.md) ·
[Українська](SCIENTIFIC_SCOPE.uk.md)

## Baseline

- Campagne : C2LRS R7, `SEC-REVOKE` et couverture ciblée des sorties RC.
- Commit source exporté : `980fb0c50a32862d75b2fddb0946764da2ad01fc`.
- Baseline R6 : `bfc98e47932d584865d439a442f047a4ab4a486f`.
- Outils : Lean 4.19.0 et ESBMC 8.6.0, verrouillés par SHA-256.
- Verdict scientifique historique : `PARTIAL`.

## Ce que le paquet établit

Les fichiers Lean démontrent les invariants nommés des machines de transition
incluses. Ils modélisent notamment une demande de révocation authentifiée et
liée à une identité, le retrait des publications, l'état persistant de
révocation, le refus des remises logicielles après révocation effective, les
contrôles session/génération et les abstractions de sorties RC énumérées.

Les harnesses C++ exercent les corps Apache-2.0 inclus et vérifient 30
assertions nommées par model checking borné, avec les modèles de données 32 et
64 bits. Le harness runtime inclut directement les unités d'implémentation ; le
harness de raffinement utilise les booléens de sortie comme frontière
d'abstraction explicite ; le harness d'enregistrement vérifie encodage,
décodage et rejet d'une corruption.

## Niveaux d'assurance

| Couche | Résultat public | Signification |
|---|---|---|
| Modèle Lean | `MODEL_PROVED` pour les théorèmes nommés | Propriétés du modèle explicite vérifiées par le noyau |
| C++ inclus | `SOURCE_CHECKED` pour 30 contrats locaux | Vérifications ESBMC bornées sous hypothèses déclarées |
| Lean → C++ | `PARTIAL` | Correspondances ciblées, sans simulation globale vérifiée |
| Firmware complet | `NOT_ESTABLISHED` | L'intégration privée et tous les chemins alternatifs ne sont pas inclus |
| Sémantique binaire | `NOT_ESTABLISHED` | Un build reproductible n'est pas une preuve sémantique du binaire |
| Matériel / temps / RF | `NOT_ESTABLISHED` | Aucun flash, aucune opération RF, aucune qualification matérielle |

## Frontière volontaire

`softwareRevocationEffective` s'arrête à la dernière sortie logicielle
contrôlée. Un transfert déjà accepté par UART, RMT, PWM, DMA ou un autre
périphérique peut être physiquement irréversible. Le modèle conserve ce fait
avec `hardwarePending` ; il ne le transforme pas en garantie d'annulation.

Les 21 contrats C++ privés portant directement sur les sorties RC ne sont pas
inclus. Leurs dépendances traversent une frontière de publication
GPLv3/firmware privé. Leur résultat historique peut être cité comme élément
privé, mais il n'est pas rejouable publiquement dans ce dépôt.

