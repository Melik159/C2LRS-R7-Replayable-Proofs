<!-- SPDX-License-Identifier: Apache-2.0 -->

# Modèle de menace de référence

[Accueil](../../README.fr.md) · [English](../en/threat-model.md) · [Français](../fr/modele-de-menace.md) · [Українська](../uk/threat-model.md)

Cette restitution suit `docs/full/THREAT_MODEL.md`, lignes 3 à 33. Les trois classes désignent des capacités possibles. La colonne de droite précise où les résultats s’arrêtent. Les objectifs et conditions de confiance sont rapprochés de T2 à T5 et de la [matrice](matrice-de-tracabilite.md).

| Adversaire et capacités | Hypothèses de confiance | Protection recherchée | Couverture et limite |
|---|---|---|---|
| **Réseau et radio** · observer, copier, retarder, supprimer, réordonner, modifier ou injecter des paquets. Solliciter à répétition le décodeur et les transitions de session. | L’adversaire ignore initialement toute clé de paire valide. La fourniture locale des secrets est de confiance sous conditions. | Authenticité, intégrité, fraîcheur et refus du rejeu. | Compteurs vérifiés en session. Origine conditionnelle. Les interférences peuvent interrompre le service. [Enregistrements](../../auth-replay/README.fr.md). |
| **Logiciel** · exploiter des erreurs de logique, mémoire, concurrence, persistance ou retour arrière du firmware et de ses dépendances. | Les vérifications dépendent des opérations atomiques et des entrelacements représentés. Aucun noyau ou ordonnanceur arbitrairement compromis n’est modélisé. | Isoler la session, contrôler les sorties et refuser si les prérequis manquent. | Le code testé refuse de fonctionner sans l’atomique sans verrou requise. Les vérifications restent locales. [Méthode](methods.md). |
| **Physique** · lire ou remplacer la mémoire flash, restaurer d’anciens fichiers ou un firmware, connecter un débogueur, perturber l’alimentation ou compromettre une clé. | Aucune résistance à l’altération, aucun compteur matériel monotone, démarrage vérifié ou module matériel de sécurité présumés sans qualification de la cible. | Protéger les secrets et éviter la reprise d’un état interdit. | Écritures interrompues simulées. Un retour arrière cohérent peut annuler le refus. [Témoin](remaining.md). |

## Événements du texte d’origine

1. Écoute passive et injection sans authentification.
2. Rejeu, doublons, désordre et retour à zéro par dépassement de compteur.
3. Perte de liaison et expiration de session.
4. Révocation avant, pendant ou après la publication d’une commande.
5. Interruption d’écriture persistante, redémarrage et restauration d’état.
6. Appels concurrents des interruptions, des tâches et des consommateurs de commandes.
7. Sorties déjà confiées au port série ou à un contrôleur d’accès direct à la mémoire.
8. Indisponibilité de l’aléa, des données d’appairage, du stockage ou des primitives atomiques.

**Frontière d’origine.** La résistance au retour arrière physique, la livraison authentifiée et la durabilité de la révocation, l’annulation des sorties déjà confiées, la correction du code généré et les délais sur cible restent sans garantie de bout en bout. R7 traite certaines étapes sous hypothèses. [Comparaison des versions](ecarts-versions.md).

## Traçabilité

Le registre scientifique T1-A, T1-H et T1-R atteste les mêmes octets aux trois références. Le texte anglais original reste en accès restreint, faute de licence de redistribution identifiée pour ce fichier. La synthèse ci-dessus préserve le périmètre. Les scénarios formels sont propres à chaque campagne.

Empreinte Git du fichier · `df84064166d1028384f6277bba1e812cc282d548`

Empreinte de hachage à 256 bits (SHA-256) · `20173c550b984fdb0ecaabc459f1ab0ece0629dcee0d7c6ad7bdd6fe9882acda`

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
