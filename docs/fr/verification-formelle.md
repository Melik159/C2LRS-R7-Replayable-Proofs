<!-- SPDX-License-Identifier: Apache-2.0 -->

# Vérification formelle et essais

[Accueil](../../README.fr.md) · [English](../en/formal-verification.md) · [Français](../fr/verification-formelle.md) · [Українська](../uk/formal-verification.md)

Une preuve répond à une question formulée avec précision. Un essai indique ce qui s’est passé pour les entrées choisies. Les [commandes de reproduction](reproduction.md) permettent de refaire trois expériences. Les journaux cités ci-dessous définissent les résultats attendus.

| Méthode | Question traitée | Limite |
|---|---|---|
| Lean 4.19.0 | Le noyau valide-t-il chaque étape de la preuve à partir des définitions, hypothèses et axiomes ? | La fidélité du modèle au firmware reste à établir. |
| ESBMC 8.6.0 | Le vérificateur borné de programmes C++ cherche une entrée symbolique qui viole une assertion dans un environnement de test appelé harnais. | La borne de boucle, les types et les substitutions délimitent le résultat. Deux tailles de mots ne valent pas deux cartes testées. |
| Tests natifs | Le programme compilé sur ordinateur répond-il comme prévu aux scénarios fournis ? | Périphériques simulés dans D1. |
| Non-régression | Un scénario déjà corrigé reste-t-il correctement traité après modification ? | Cas connus uniquement. [SW-15](matrix.md). |
| Contrôle négatif | Une proposition fausse échoue-t-elle pour la raison attendue ? | Un outil absent ou un délai dépassé ne valide rien. |
| Mutation | La vérification détecte-t-elle un défaut introduit exprès dans une variante ? | Conclusion limitée aux défauts injectés. |
| Construction reproductible | Deux constructions avec des entrées fixées produisent-elles les mêmes octets ? D1, E1. | Un binaire identique peut reproduire le même défaut. |
| SHA-256 | La fonction de hachage à 256 bits donne-t-elle la même empreinte que le manifeste ? | Authentifier séparément la provenance du manifeste. |

Dans ces rapports, DATA désigne un enregistrement de données, SEC une exigence de sécurité et SW une obligation logicielle. La marque d’authentification est une valeur calculée avec une clé pour vérifier un message. Une borne de déroulage limite le nombre d’itérations explorées pour une boucle.

## Résultats publics reproductibles

| Expérience | Lean | C++ | Pièces |
|---|---|---|---|
| P1 · Authentification et anti-rejeu | 21 théorèmes et lemmes, 12 exemples, 5 propositions fausses rejetées. | 18 assertions distinctes (8 + 10) en 32 et 64 bits, borne 34. Deux contrôles négatifs ESBMC donnent les contre-exemples attendus en 64 bits. | [Résumé](../../auth-replay/evidence/summary.txt) · [Axiomes](../../auth-replay/evidence/axioms.txt) · [Exemples](../../auth-replay/proofs/Examples.lean) |
| P2 · Révocation historique | 25 théorèmes R7, 3 témoins, 5 propositions fausses rejetées. Dépendance R6 exclue du décompte. | 30 contrats (17 + 9 + 4) en 32 et 64 bits, borne 260. Un mutant détecté. | [Rapport](../../results/reference/summary.json) · [Contrats](../CLAIMS_TO_EVIDENCE.csv) |
| P3 · SW-03 / SW-10 | 10 déclarations finales comparées au relevé d’axiomes attendu. | Aucun contrôle C++ dans P3. | [Audit](../../final/expected.txt) · [Modèle](../../final/models/SW03SW10FinalVerdictsR7.lean) |

P1 remplace le calcul cryptographique par une sortie symbolique ou un observateur. P2 examine l’exécution et la persistance, le raffinement local et les enregistrements. Un témoin montre qu’un scénario est possible. P3 vérifie aussi des impossibilités. [Méthodes R7](methods.md) · [Étude DATA](../../auth-replay/README.fr.md).

## Résultats référencés

La [matrice R7](matrix.md) rapporte **13/15 CLOSED**, **SW-03 OPEN**, **SW-10 PARTIAL** pour la seule exigence SEC-REVOKE dans les quatre configurations de recherche. Les expériences publiques ne recalculent pas ce décompte. Le registre classe les 21 contrats directs série et servo comme `NOT_PUBLICLY_REPRODUCED`. Ils restent distincts des 30 contrats de P2. Les bancs de production, mutations de campagne, reconstructions et essais autonomes restent des résultats rapportés. [Provenance](../../final/provenance.csv) · [Limites](limites.md).

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
