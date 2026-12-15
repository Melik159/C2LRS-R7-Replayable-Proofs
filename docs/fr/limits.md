<!-- SPDX-License-Identifier: Apache-2.0 -->

# Hypothèses et limites

[Accueil](../../README.fr.md) · [English](../en/limits.md) · [Українська](../uk/limits.md) · [SEC-REVOKE](matrix.md)

| Frontière | Hypothèses et portée |
|---|---|
| Configuration | TX et RX sur ESP32 et ESP32-S3, SX127x, dans les configurations de recherche étudiées. Les profils refusés à la construction restent exclus. |
| Gestion | Commande locale confirmée issue du combiné de confiance. La confiance dans ce connecteur précède la vérification du paquet entre appareils. |
| Protocole | Session établie, vérification du tag, du sens, du marqueur, de l’identité et du compteur. La robustesse calculatoire de la cryptographie et la composition du protocole entier restent hors preuve. |
| Concurrence | Opérations atomiques séquentiellement cohérentes, garde d’état avant garde de publication, mutation unique. Nouvelle génération non nulle après preuve de fraîcheur authentifiée. Aucune vérification exhaustive du modèle mémoire de la cible. |
| Sorties | Les erreurs des pilotes remontent jusqu’au dernier retour d’API maîtrisé. Les octets UART et formes d’onde déjà confiés au périphérique peuvent se terminer. Une remise observée reste comptée. |
| Persistance | Le banc conserve des données logicielles. Le remontage ne simule pas toute panne électrique. L’état `Failed` ferme le démarrage courant sans promettre le refus après redémarrage si aucun enregistrement ne subsiste. |
| Temps | Le modèle admet perte totale, absence de service RX et erreurs sans fin. Aucune borne de temps réel ni mesure radio ou sur banc matériel. |

## Autres systèmes et objectifs

Le firmware autonome TX16S MK3 MAX / Heltec SX1262 livré à `b3b03c6` utilise d’autres points d’entrée. L’étude de liaison `ce94efe` constate l’absence du chemin de demande, d’écriture et de relecture de révocation dans ces images. Aucune conclusion R7 sur ce chemin ne s’y transfère. Cette étude est référencée uniquement.

Les quinze lignes concernent uniquement SEC-REVOKE. L’authentification, l’intégrité, la fraîcheur et l’anti-rejeu du protocole complet restent des objectifs distincts. Aucune qualification générale du firmware, du binaire, de la flash ou du matériel n’en découle.
