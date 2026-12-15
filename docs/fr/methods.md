<!-- SPDX-License-Identifier: Apache-2.0 -->

# Méthode de vérification

[Accueil](../../README.fr.md) · [English](../en/methods.md) · [Українська](../uk/methods.md) · [SEC-REVOKE](matrix.md)

## Comment lire une clôture

La matrice associe à chaque obligation un critère, un périmètre de code, des preuves, des essais et une frontière. `CLOSED` signifie que la campagne considère son critère satisfait dans ce périmètre. `PARTIAL` indique une partie acquise avec un objectif restant. `OPEN` signale une obligation non satisfaite. Un contrôle qui détecte le contre-exemple attendu peut réussir alors que la propriété reste ouverte.

| Nature de la pièce | Conclusion permise |
|---|---|
| Lean 4.19.0 | Vérification par le noyau des propositions concernant les définitions et hypothèses écrites. Le rejeu final compare les dix lignes de l’audit axiomatique. Seul `propext` apparaît parmi les axiomes utilisés. |
| ESBMC 8.6.0 | Vérification bornée des harnais C++. Dans le premier export, 17 contrats d’exécution et persistance, 9 de raffinement local et 4 d’enregistrement, sous modèles 32 et 64 bits, déroulage 260 et hypothèse d’atomiques sans verrou. |
| Tests logiciels | Exécution de scénarios hôtes, mutations contrôlées et interruptions simulées. Détection des régressions injectées dans les cas exercés. |
| Résultats expérimentaux de construction | Empreintes, objets SDK, cartes de liaison, inspection ELF et reconstructions renseignent les entrées et les appels liés. Aucune preuve sémantique du code machine. |
| Hypothèses externes | [Contrats et frontières](limits.md) explicitent ce que les observations logicielles ne mesurent pas. |

## Comment relier une exécution et un modèle

Pour SW-13, la relation relie l’état représentant le firmware à un état concret officiel, puis à l’état abstrait. Elle conserve identité, compteur de gestion, publication, sorties, persistance, configuration, autorisation, nettoyage et nombre de remises au pilote. Elle préserve aussi les décisions de publier et d’acquitter le retrait.

Pour les appels couverts depuis l’état initial, la simulation vérifie le domaine d’appel à chaque étape et développe l’appel en une trace officielle finie. Une étape interne peut correspondre à la trace vide si les observations concordent et que la relation reste valide pour la suite. La purge partielle et la consommation d’une notification périmée sont les deux cas internes étudiés. Le modèle masque l’achèvement physique, tout en conservant chaque remise logicielle.

La campagne combine `covered_calls_compose_under_final_relation`, les lemmes de reprise, de perte de transport, de panne et de réadmission et les contrôles des corps et appelants. Le théorème `global_composition_replays_session_lifecycle_from_initial` vérifie une trace particulière. Les arguments généraux proviennent des lemmes de simulation. La liaison entre ces représentations et les sources repose aussi sur les harnais, l’inventaire et l’analyse des appels. L’[index des pièces](../../final/provenance.csv) signale les fichiers non exportés.
