<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Obligations ouvertes

[English](OPEN_OBLIGATIONS.md) · [Français](OPEN_OBLIGATIONS.fr.md) ·
[Українська](OPEN_OBLIGATIONS.uk.md)

Le résultat public reste `PARTIAL`. Ce dépôt ne ferme pas les obligations
suivantes :

1. Rejeu public des 21 contrats C++ directs de sorties RC sur les corps réels
   Serial/UART et servo/RMT/PWM dérivés de la production.
2. Preuve exhaustive qu'aucun producteur, callback, ISR, file, chemin DMA ou
   consommateur alternatif ne contourne le protocole de révocation.
3. Raffinement vérifié par machine de chaque transition Lean vers le chemin C++
   complet.
4. Conservation par le compilateur et le runtime des hypothèses vérifiées au
   niveau source.
5. Preuve sémantique des binaires ESP32 et ESP32-S3.
6. Annulation ou drainage borné des commandes déjà acceptées par un périphérique
   avant la révocation logicielle effective.
7. Validation matérielle de la persistance sous coupure et défaut de stockage.
8. Anti-rollback ancré matériellement et démarrage authentifié.
9. Borne temporelle failsafe de bout en bout, dont les 25 ms restant après le
   seuil de silence de 75 ms.
10. Qualification matérielle, essais RF et évaluation de sûreté opérationnelle.
11. Garanties atomiques équivalentes pour ESP32-C3 et ESP8285 ; ces cibles
    restent refusées par défaut dans la baseline scientifique.

La fermeture d'un modèle ou contrat local ne ferme pas automatiquement une
couche ultérieure. La preuve doit être apportée au niveau où se situe
l'obligation.

