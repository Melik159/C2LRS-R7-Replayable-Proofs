<!-- SPDX-License-Identifier: Apache-2.0 -->

# Inventaire fonctionnel

[Accueil](../../README.fr.md) · [English](../en/features.md) · [Français](../fr/fonctionnalites.md) · [Українська](../uk/features.md)

Cet inventaire couvre les onze familles dans les documents identifiés. V3 et V3.1 désignent les étapes documentées du protocole et de son intégration, R6 le socle historique. [H et R](ecarts-versions.md) sont les deux jalons R7, A la version autonome, P les fragments publics. Une ligne partagée décrit une fonction commune avec les niveaux de preuve indiqués. Les contrôles du configurateur restent sur le poste de gestion.

**Lecture** · Chaque fonction est documentée au niveau précisé, sauf absence indiquée. Un fichier présent, une image compilée, un appel lié, un scénario sur hôte et une mesure sur carte sont cinq observations distinctes. Les références D, E, L, T et OUT sont [internes](../science/references.csv). Les liens Lean et B/C donnent les pièces publiques.

## 1. Identités et clés

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3 / A | Charger le secret de paire séparé du firmware, son identité, l’identifiant de clé et son époque. | Formats et refus de chargement testés. D4, E2. | Fourniture locale de confiance. Aucune identité matérielle certifiée. |
| V3 / A | Dériver une clé par sens et effacer les secrets temporaires ou partiels. | Oracle de session, tests de direction. D4–D5, E1. | Effacement physique non établi. |
| V3.1 · outil | Créer des paires par lots, conserver un coffre chiffré, renouveler et exporter les données. | Configurateur local, essais de rotation et d’altération. D7, D9. | La rotation locale ne révoque pas les appareils. Poste de confiance. |

## 2. Authentification mutuelle

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3 / A | Échanger générations, défis et réponses liés aux messages précédents pour vérifier le pair. | Huit étapes spécifiées, 35 cas d’admission testés. D3–D5, E2. | Authentification du dialogue entier sans preuve calculatoire. |
| V3 / A | Confirmer dans les deux sens. Le récepteur peut admettre des données après la confirmation de l’émetteur, avant la fin du dialogue. | Scénarios de confirmation et doublons. D3, E1 section 7. | L’étude publique commence avec un état de session donné. |

## 3. Protection cryptographique et intégrité

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3 / P / A | Authentifier les enregistrements DATA de 15 octets par BLAKE2s à clé, sortie de 8 octets. Inclure sens, compteur complet et en-tête. | [B01–B10](../../auth-replay/README.fr.md), 800 comparaisons internes. D4, E2. | Les entrées sont observées, la primitive reste abstraite. |
| V3 | Séparer les domaines de calcul, contrôler les paramètres et le cycle du calcul. N’émettre que le contrôle préparé. | Durcissements et oracle différentiel. D4–D5. | Aucun chiffrement radio revendiqué. |

## 4. Protection contre le rejeu

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3 / P / A | Retrouver le compteur complet à partir de 6 bits dans une fenêtre avant de 32. Refuser la valeur maximale. | [C01–C08](../../auth-replay/README.fr.md), frontière de fenêtre testée. D3, E2. | Aucune indication d’âge réel. |
| P / A | Avancer après succès, préserver le compteur de cet appel après rejet. Écarter le doublon immédiat. | [Preuve Lean](../../auth-replay/proofs/AuthReplay.lean), essais hôte E2. | Un rejeu tardif des octets dépend du lien entre marque et compteur. |

## 5. Sessions et fraîcheur

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3 | Distinguer synchronisation initiale, preuve de fraîcheur et autorisation. Limiter les renvois identiques de confirmation. | Spécification et scénarios d’admission. D3–D4. | La synchronisation seule ne donne aucun droit de commande. |
| V3.1 / A | Lier les valeurs aléatoires à la session et différer la réservation du récepteur jusqu’à validation de fraîcheur. | Reprise et refus pendant attente. D6, E2. | Qualité de l’aléa et ordonnancement à qualifier. |
| V3.1 | Refuser un tirage nul, répété ou indisponible et fermer après épuisement du budget de tirages. | Pannes simulées. D5–D6, E2. | Les détecteurs de panne ne prouvent pas la qualité de l’aléa. |

## 6. Perte de liaison et redémarrage

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| R6 / R | Fermer l’autorisation à la perte de transport, différer la remise à zéro si la publication est occupée. Écarter les anciennes notifications après réadmission. | Ordre R6 documenté, composition R7 rapportée. D8, [SW-13](results.md). | Dépend du service de reprise. |
| A | Arrêter l’autorisation après 75 ms sans publication acceptée. Reprendre l’admission par réponses radio et après redémarrages séparés. | Six paires simulées, perte de liaison ou d’entrée. D1, E2. | Seuil logiciel. Le contrôleur aval a son propre délai. |

## 7. Révocation des appairages

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| H / R | Confirmer localement, mettre en file et vérifier la demande liée à la session, au sens, à l’identité et au compteur. | [SW-01, SW-02](matrix.md), contrôles du modèle et tests internes. | Combiné de confiance. Livraison non garantie. |
| H / R | Bloquer une nouvelle publication, laisser finir le propriétaire, retirer les sorties et engager le refus durable. | [SW-06–SW-11](matrix.md), contrats et théorèmes. | Peut rester en attente. [Contre-exemples](remaining.md). |
| A | Première paire livrée, chemin de révocation R7 absent. | Inspection de liaison L1. [Écarts](ecarts-versions.md). | Aucune garantie R7 transférée. |

## 8. Persistance et défaillances

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3.1 / A | Réserver les générations par blocs, écrire et relire deux copies. Refuser un format ancien ou incohérent. | 315 interruptions simulées. D6, E2. | Aucune référence monotone matérielle établie. |
| R | Distinguer absence et erreur de lecture, synchroniser, fermer et relire les deux copies de révocation. Refuser en cas de panne. | [SW-04, SW-12](results.md), 105 interruptions et remontage logiciel rapportés. | Sans engagement, le refus peut se limiter au démarrage courant. |

## 9. Sorties de radiocommande

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| A | Transporter 16 voies du protocole série Crossfire (CRSF) en quatre enregistrements. Contrôler type, compteurs consécutifs, marques et autorisation avant une remise. | Changement de chaque voie, altération du dernier fragment. D1, E1, E2. | La preuve DATA traite un seul enregistrement. |
| R6 / R | Sérialiser publications et mutations de session. Vérifier les générations, invalider les canaux, purger les notifications et signaler les erreurs des pilotes. | Gardes R6, contrôles étendus R7 des sorties série et servo. D8, [SW-06–09, SW-14](matrix.md). | 21 contrats directs internes. Achèvement physique hors preuve. |
| R6 | Protéger aussi la mémorisation des positions de repli des servos. | Chemin de configuration examiné. D8, T4. | Aucune position physique attestée. |

## 10. Compatibilité matérielle et logicielle

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| H / R | Intégrer les fonctions dans ExpressLRS 4.1.0 sur quatre configurations de recherche SX127x. | Constructions et inspection de liaison. [Périmètre](limits.md), OUT. | Aucune généralisation à un autre profil. |
| A | Utiliser une seule chaîne et un canal fixe par image. Sortie série à sens unique vers le contrôleur. | Neuf images reconstruites, six paires simulées. D1, D2, E1. | Pas de télémétrie du contrôleur, de saut de fréquence, de mode Gemini ni d’interopérabilité radio ExpressLRS. |

## 11. Diagnostic et supervision

| Version | Fonction documentée et finalité | Vérification et pièce | Limite |
|---|---|---|---|
| V3 / V3.1 | Signaler les rejets de contrôle et de génération aléatoire par des compteurs. Distinguer erreur de lecture et absence. | Mécanismes documentés, pannes testées. D5–D6. | Exposition des compteurs dans chaque image non établie. |
| V3.1 · outil | Consulter l’inventaire, le registre des paires et les événements récents du configurateur. | Fonctions locales documentées. D7, D9. | Journal local modifiable, métadonnées en clair. Supervision distante non établie. |

D2 · Les six associations simulées relient la TX16S MK3 MAX aux deux Heltec, à la Waveshare et aux deux variantes LilyGO, et le module EMAX Nano900 à la Waveshare. Les variantes physiques restent à confirmer. Le récepteur iFlight ESP8285 n’a pas d’image autonome livrée. D6 documente un refus faute de source d’aléa admise.

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
