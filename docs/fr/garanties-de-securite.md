<!-- SPDX-License-Identifier: Apache-2.0 -->

# Garanties de sécurité et hypothèses

[Accueil](../../README.fr.md) · [English](../en/security-guarantees.md) · [Français](../fr/garanties-de-securite.md) · [Українська](../uk/security-guarantees.md)

La [matrice de traçabilité](matrice-de-tracabilite.md) part du risque. Pour interpréter une ligne, préciser la version, l’objet exact de la preuve et ce que l’expérience permet de reproduire. Les termes suivants décrivent des distinctions de lecture, sans changer les verdicts.

| Terme | Sens dans ce dossier | Exemple |
|---|---|---|
| Menace considérée | Capacité admise dans le scénario. | Restauration de fichiers. T1. |
| Menace couverte | Une protection vérifiée répond à un cas précis. | Doublon immédiat en session. [DATA](../../auth-replay/README.fr.md). |
| Hypothèse de confiance | Condition acceptée à l’entrée du raisonnement. | Origine locale de la demande. [SW-01](matrix.md). |
| Propriété démontrée | Énoncé établi dans les définitions annoncées. | Unicité du compteur accepté. [`no_counter_twice`](../../auth-replay/proofs/AuthReplay.lean). |
| Propriété conditionnelle | La conclusion dépend d’une prémisse encore à justifier dans le système réel. | Origine sous `SenderSound` et `NoFreshForgery`. [Étude](../../auth-replay/README.fr.md). |
| Propriété non démontrée | Les pièces disponibles ne permettent pas de conclure. | Correction du code machine. T5. |
| Hors périmètre | Aucune garantie revendiquée dans cette étude. Cela ne suffit pas à diagnostiquer une vulnérabilité. | Résistance au brouillage. T1. |
| Réfutée dans le modèle | Un cas admis contredit l’énoncé universel. | Progression universelle de la révocation. [SW-10](remaining.md). |

## Trois décisions distinctes

1. **Accepter un enregistrement.** Si le compteur candidat est accepté, le prochain minimum dépasse cette valeur. Un échec conserve le minimum de cet appel. En répétant ce raisonnement, on obtient l’unicité, même sans supposer la cryptographie parfaite. [Trace Lean](../../auth-replay/proofs/AuthReplay.lean).

2. **Autoriser une commande.** Quatre enregistrements valides sont nécessaires dans A. Le droit de publier doit encore être vérifié. D1, E1 section 7. [Inventaire](fonctionnalites.md).

3. **Rendre la révocation effective dans R7.** La publication doit être au repos, les sorties retirées, le refus enregistré et la session non autorisée. Sur toute suite finie ultérieure d’événements logiciels du modèle, le compteur de remises reste constant. Une restauration externe est traitée séparément. [Résultats](results.md).

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
