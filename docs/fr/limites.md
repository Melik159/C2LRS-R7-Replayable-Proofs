<!-- SPDX-License-Identifier: Apache-2.0 -->

# Limites scientifiques

[Accueil](../../README.fr.md) · [English](../en/limitations.md) · [Français](../fr/limites.md) · [Українська](../uk/limitations.md)

Une preuve conditionnelle établit une implication. Si toutes ses hypothèses sont satisfaites, la conclusion suit. Pour utiliser ce résultat sur un appareil, il faut aussi établir que l’appareil satisfait ces hypothèses. Un contre-exemple admis suffit à réfuter une garantie universelle, même si d’autres exécutions réussissent.

| Objet | Hypothèse et résultat | Limite et référence |
|---|---|---|
| Origine | `SenderSound` suppose que l’émetteur calcule les marques correctement. `NoFreshForgery` exclut une marque valide sans envoi antérieur correspondant au compteur et à l’en-tête. Il faut un journal fidèle. | À l’indice zéro, aucun envoi strictement antérieur n’existe dans ce journal. Ces hypothèses excluent donc une première tentative acceptée. Aucune probabilité de falsification calculée. [P1](../../auth-replay/README.fr.md). |
| Répétition | Chaque compteur accepté est unique dans la trace continue. Reprendre les mêmes octets plus tard exigerait une marque valide pour deux compteurs. | Une fonction constante illustre la limite. Aucune collision réelle de BLAKE2s observée dans cet exemple. [Exemples](../../auth-replay/proofs/Examples.lean). |
| Modèle et implémentation | P1 compare une formule et des fragments C++ dans des harnais avec calcul cryptographique abstrait. R7 relie les traces admissibles dans le domaine SW-13. | Réserve de traduction du sens dans une variante extérieure aux 18 assertions. Pas de traduction certifiée complète. En R7, 12/12 témoins traités et 1/15 égalité stricte sont des critères distincts. [P1](../../auth-replay/README.fr.md), [SW-13](methods.md). |
| Persistance | Un enregistrement de révocation engagé et conservé rétablit le refus au démarrage. En cas d’échec de l’écriture, le refus peut cesser au redémarrage. | Deux copies peuvent revenir ensemble à un état autorisé. Le modèle réfute la protection universelle contre ce retour en arrière. [SW-03 OPEN](remaining.md). |
| Progression | Dans le scénario favorable, après acceptation de la demande, la publication se termine, les sorties sont retirées et le refus est enregistré. Une fois effective, la révocation reste sûre sur les traces logicielles admises. | Perte totale, absence de service, échecs persistants de pilote ou de stockage réfutent la progression universelle et toute borne universelle. [SW-10 PARTIAL](remaining.md). |
| Matériel | Les garanties s’arrêtent à la dernière remise logicielle contrôlée. Les octets déjà confiés peuvent encore sortir. | Aléa, mémoire flash, ordonnancement, délais, compilation et radio sans qualification globale. [Frontières de R7](limits.md), T1–T2, D1. |

[Définitions des verdicts](garanties-de-securite.md) · [Versions](ecarts-versions.md) · [Obligations restantes](remaining.md)

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
