<!-- SPDX-License-Identifier: Apache-2.0 -->

# Obligations restantes et résultats d’impossibilité

[Accueil](../../README.fr.md) · [English](../en/remaining.md) · [Українська](../uk/remaining.md) · [SEC-REVOKE](matrix.md)

Les deux verdicts conservent les hypothèses initiales. Les définitions et les dix théorèmes sont dans [SW03SW10FinalVerdictsR7](../../final/models/SW03SW10FinalVerdictsR7.lean).

## SW-03 · OPEN · Résister à la restauration

**Garantie positive.** Si l’enregistrement engagé est conservé, le redémarrage complet du modèle reconstruit le refus. [Les garanties résiduelles](../../final/models/ResidualGuaranteesR7.lean) prolongent cette propriété sur tout suffixe logiciel fini.

**Contre-exemple.** La relation externe `AllowedCoherentRestoration` admet une paire d’états dont le premier a une persistance engagée et le second est `R7.initial`. Le témoin utilise `hardwarePendingWitness`. Le redémarrage du second état donne `sessionAuthorized = true`. Un seul tel couple suffit à réfuter `GlobalSoftwareAntiRollback`. Le modèle suppose la restauration cohérente possible. Il ne démontre pas une procédure de restauration physique ni l’atteignabilité du témoin par les seuls événements logiciels.

Deux miroirs cohérents et leurs contrôles d’intégrité n’indiquent pas lequel des historiques est le plus récent si tout l’état local revient en arrière. La clôture dépend d’une référence monotone de confiance extérieure aux deux copies, d’un démarrage et d’une politique de version authentifiés et de la qualification du stockage physique. Ces conditions restent externes.

## SW-10 · PARTIAL · Borner la progression

| Proposition | Résultat et quantification |
|---|---|
| Sûreté | Pour tout état effectif et tout suffixe fini, l’effectivité demeure et le compteur de remises reste constant. |
| Possibilité | Depuis l’état témoin après acceptation RX, il existe une trace de trois événements réussis. Le propriétaire libère la publication, le retrait réussit, puis l’écriture est engagée. |
| Progression éventuelle universelle | Réfutée. Après perte des 16 tentatives puis attente, ou après acceptation sans service RX replanifié, l’état demeure non effectif à tout indice. |
| Borne universelle | Réfutée. Un refus permanent du pilote ou un échec persistant du stockage exclut également une borne sur le nombre de tentatives. |

`UniversalEventualProgress` est la conjonction de deux conséquences nécessaires sur les trajectoires témoins. [Le modèle de progression](../../final/models/UniversalProgressImpossibilityR7.lean) définit quatre conditions nécessaires de borne sur des pas ou tentatives. Réfuter une condition nécessaire suffit. Ces énoncés ne quantifient pas directement sur une horloge physique. Trois événements n’équivalent pas à trois millisecondes.

Il manque des bornes sur la livraison, le retour à la boucle, les interruptions, l’exécution des pilotes et l’engagement ou la reprise du stockage. Une équité sans borne ne fournit pas de délai maximal. Le délai de mise en sécurité après perte de liaison est une question distincte.
