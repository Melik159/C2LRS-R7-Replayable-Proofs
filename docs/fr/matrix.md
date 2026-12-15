<!-- SPDX-License-Identifier: Apache-2.0 -->

# Les quinze obligations logicielles de SEC-REVOKE

[Accueil](../../README.fr.md) · [English](../en/matrix.md) · [Українська](../uk/matrix.md) · [SEC-REVOKE](matrix.md)

Les colonnes de statut comparent les matrices de recherche `980fb0c` et `c21ef5e`. Les statuts sont repris à l’identique. La première publication présentait une sélection de preuves, sans cette matrice à quinze lignes.

**H** indique une pièce du rejeu historique, **L** une conclusion du rejeu Lean final et **C** un résultat de campagne référencé. La présence d’une pièce H ne suffit pas à rejouer toute la clôture d’une ligne. [Mode de reproduction](reproduction.md) · [CSV trilingue](../matrix.csv)

| ID | Obligation | 980fb0c | c21ef5e | Pièces | Résultat et portée |
|---|---|---|---|---|---|
| SW-01 | Intégrer un appelant de gestion légitime en production | CLOSED | CLOSED | C | Confirmation locale et commande mise en file. Appel lié et mutant sans appelant. Confiance dans le combiné. |
| SW-02 | Authentifier la demande, vérifier sens, identité et absence de rejeu | CLOSED | CLOSED | H + C | Le modèle refuse identité et compteur invalides. Test de protocole et mutant du tag. Sécurité cryptographique supposée. |
| SW-03 | Résister à la restauration ou à la suppression d’un ancien état persistant | OPEN | OPEN | L | Contre-exemple Lean de restauration cohérente. L’état clair autorise à nouveau la session au démarrage. |
| SW-04 | Refuser sur écriture déchirée, corruption, lecture impossible ou panne de persistance | CLOSED | CLOSED | H + C | 105 interruptions simulées octet par octet. Échec total sans engagement durable possible. Refus pour le démarrage courant. |
| SW-05 | Recenser tous les producteurs, consommateurs RC et instances de session | PARTIAL | CLOSED | C | 1 524 unités de traduction, une instance par programme, 19 appels membres recensés, 17 contrôles et 5 témoins négatifs. |
| SW-06 | Sérialiser les mutations de session et la publication face à la révocation | CLOSED | CLOSED | H + C | Contrats R7C01–17 et test concurrent. La demande interdit toute nouvelle acquisition. |
| SW-07 | Définir et imposer le sort de la transaction RC déjà engagée | CLOSED | CLOSED | H + C | Le propriétaire antérieur peut finir. Le retrait attend sa libération. Scénario d’ordre R4. |
| SW-08 | Invalider les états RC logiciels en attente contrôlés par le projet | CLOSED | CLOSED | C | Canaux, notifications, files série et servos. Chemin extrait et deux mutants. |
| SW-09 | Propager toute erreur de retrait UART, servo ou pilote avant acquittement | PARTIAL | CLOSED | C | 27 contrôles, 13 mutants et deux inspections ELF RX. Un échec empêche l’acquittement à la frontière de l’API. |
| SW-10 | Borner la progression de la demande à la révocation effective | PARTIAL | PARTIAL | L | Lean établit une trace finie favorable et réfute les garanties universelles dans le modèle. |
| SW-11 | Refuser avant établissement si la révocation est engagée ou mal formée au démarrage | CLOSED | CLOSED | H + C | Théorème de redémarrage et essais d’enregistrements révoqués ou corrompus. Dépend des données conservées. |
| SW-12 | Vérifier les vrais corps de production à chaque étape critique | PARTIAL | CLOSED | C | Appels sur descripteurs, relecture et deux miroirs. 14 scénarios, 4 tests de récupération, 5 tests R7 et 28 appels par image. |
| SW-13 | Prouver le raffinement de programme de Lean jusqu’au C++ de production | OPEN | CLOSED | C | Simulation de traces admissibles, erreurs, entrelacements et réadmission. 12/12 témoins dans leurs domaines. 1/15 égalité stricte. |
| SW-14 | Couvrir chaque protocole et configuration de sortie pris en charge | CLOSED | CLOSED | H + C | 40 lignes de configuration, 14 remises RC ou dérivées, 50 contrôles. Clôture limitée aux cibles retenues. |
| SW-15 | Montrer que la vérification détecte les régressions de sécurité injectées | CLOSED | CLOSED | H + C | Cinq énoncés Lean faux rejetés. Campagne de 4 mutants compilés, 6 de source et 2 de chemin réel. |

**9/15 → 13/15 CLOSED** · SW-03 OPEN · SW-10 PARTIAL

Les quatre changements concernent SW-05, SW-09, SW-12 et SW-13. Le dénominateur exclut les exigences globales de sécurité. [Portée et hypothèses](limits.md) · [Évolution](changelog.md)

## Ce que l’on peut reproduire

| Accès | Résultats et pièces |
|---|---|
| Public · H | [Premier registre](../CLAIMS_TO_EVIDENCE.csv) et [rapport](../../results/reference/summary.json). 25 théorèmes R7, 3 témoins, 5 négatifs, 30 contrats bornés en 32 et 64 bits, un mutant détecté. |
| Public · L | [Dix déclarations Lean](../../final/expected.txt) de SW-03 et SW-10. Elles incluent les garanties conditionnelles et les réfutations dans le modèle. |
| Référence documentaire | Les deux colonnes de statut, les totaux 9/15 à 13/15 et les critères RA proviennent des matrices de recherche. Voir les deux versions de `SOFTWARE_OBLIGATIONS_MATRIX.csv` et `ACCEPTANCE_CRITERIA_MATRIX.csv` dans l’[index](../../final/provenance.csv). L’étude autonome est citée par son identifiant `ce94efe` dans les [limites](limits.md). |
| Campagne interne non distribuée · C | Tous les autres chiffres et observations de production des lignes C, dont les tests, les mutations de campagne, les contrôles SDK, les 21 contrats directs de sortie exclus, SW-12 et la composition SW-13. Les compteurs 12/12 et 1/15 sont rapportés. L’index cite notamment `SW13ReachableComposition.lean` et `SW13_UNIVERSAL_EQUALITIES_MATRIX.csv`. |
| Non démontré | Durabilité physique, qualification radio, sémantique binaire, sécurité globale et transfert à la paire autonome. Les réfutations L sont des résultats prouvés sous les hypothèses indiquées. |

Une empreinte `REFERENCE_ONLY` identifie un fichier absent. Elle ne permet pas de vérifier son contenu. Chaque statut est une décision documentée de la campagne, même quand certaines pièces sont publiques.
