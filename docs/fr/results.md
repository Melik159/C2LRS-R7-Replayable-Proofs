<!-- SPDX-License-Identifier: Apache-2.0 -->

# Résultats scientifiques

[Accueil](../../README.fr.md) · [English](../en/results.md) · [Українська](../uk/results.md) · [SEC-REVOKE](matrix.md)

## Quand le refus devient-il effectif ?

L’acceptation d’une demande valide ferme l’entrée aux nouvelles publications. Une publication déjà propriétaire peut finir. Dans [le modèle final](../../final/models/RevocationEndToEndR7.lean), `softwareRevocationEffective` exige une publication au repos, des sorties retirées, un enregistrement engagé et une session non autorisée. Les canaux sont invalides, les notifications série et PWM sont vides et le repli PWM a été invoqué. L’invocation ne constate pas une position physique.

Le théorème `effective_state_is_a_safety_invariant` conserve cette propriété et le compteur des remises logicielles sur toute suite finie d’événements du modèle. La restauration externe étudiée en SW-03 n’appartient pas à cette suite.

## SW-12 · Corps de production

La campagne rattache les appels sur descripteurs aux archives cibles, aux rappels de fichiers et à la relecture de 52 octets. Seule une absence confirmée par `ENOENT` vaut `Missing`. Une lecture impossible vaut `ReadFailed`. Un engagement exige la synchronisation, la fermeture et une relecture valide concordante des deux miroirs. Un échec ferme l’admission pour le démarrage courant. L’effacement des secrets volatils ne valide pas la révocation.

Sur l’intégration `16ac136`, les 14 scénarios de stockage et remontage, 4 tests de récupération et 5 tests R7 sont rapportés réussis. Le remontage logiciel retrouve `Revoked`. Quatre reconstructions propres comportent chacune les 28 appels attendus. Les 15 corps, 11 wrappers, 20 objets SDK sélectionnés et 162 propriétés conditionnelles proviennent de travaux antérieurs. Ces chiffres décrivent des contrôles différents. Le rejeu public ne reconstruit pas ces images.

## SW-13 · Ce que mesure chaque compteur

- **1/15**. L’égalité stricte exige pour une famille donnée, tout événement de cette famille et tout état concret, même inaccessible, exactement le même état final qu’une arête officielle. Seule `releasePublication` satisfait la preuve historique. Les quatorze autres ne sont pas toutes réfutées sur des exécutions réelles.
- **12/12**. Chaque témoin historique reçoit une explication ou une correction validée dans son domaine. Ce résultat reste local à ces cas.
- **CLOSED**. Le critère de raffinement porte sur les transitions de production couvertes depuis les états reliés, avec erreurs et concurrence. Un appel admissible peut correspondre à plusieurs événements officiels ou à une étape silencieuse qui préserve les observations. La clôture s’appuie sur la composition et la correspondance aux sources. [Détail de la méthode](methods.md).

Les huit premiers cas couvrent le début de publication, la validation des canaux, les trois notifications, les remises Serial1 et PWM et la gestion authentifiée. Les quatre suivants distinguent la consommation Serial0 sans remise, la persistance, le nettoyage final et le redémarrage. En particulier, une première étape de démarrage peut refuser l’admission et demander le retrait sans l’acquitter. L’événement complet de redémarrage inclut les acquittements nécessaires. La consommation physique par un périphérique reste extérieure aux corps C++.

Une purge partielle illustre cette différence. Si un pilote refuse, le code peut déjà avoir vidé une file. L’appel rend faux, l’admission reste fermée et `Retired` reste faux. La purge interne peut se répéter sans modifier ces observations. Une tentative où tous les pilotes requis puis la barrière réussissent rejoint l’état officiel. Le succès ultérieur reste une hypothèse.

Après perte de transport et réadmission authentifiée en génération 8, la consommation d’une notification Serial1 de génération 7 ne livre rien. La notification valide suivante donne une seule remise. Une tentative de réadmission révoquée reste fermée. Ces résultats de composition sont rapportés depuis `fabfdaf`.

## Deux limites démontrées

[SW-03 et SW-10](remaining.md) expliquent pourquoi le maintien d’un état sûr et la possibilité d’une exécution réussie ne garantissent ni résistance à toute restauration ni délai maximal. Le [rejeu](reproduction.md) couvre les dix déclarations finales correspondantes.
