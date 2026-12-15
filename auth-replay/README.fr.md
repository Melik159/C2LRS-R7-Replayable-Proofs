<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS — Authentification et anti-rejeu des enregistrements de données

[English](README.md) · [Français](README.fr.md) · [Українська](README.uk.md) · [Retour à R7](../README.fr.md)

**Étude complémentaire du 15 décembre 2026**

Le récepteur modélisé ne peut accepter deux fois le même compteur complet dans une session et un sens de communication fixes. Le rejet d'un doublon immédiat est également démontré. Pour une répétition plus tardive des mêmes octets, le résultat dépend de la liaison entre le tag et le compteur. Le dossier établit cette distinction dans Lean et vérifie des propriétés locales du C++ public avec ESBMC.

## Ce qui a été exécuté

| Vérification | Résultat et portée |
|---|---|
| Lean 4.19.0 | 21 théorèmes et lemmes compilés, axiomes observés `propext` et `Quot.sound` |
| Exemples Lean | 12 exemples réduits par le noyau, dont deux cas qui illustrent les limites du modèle |
| Contrôles négatifs Lean | 5 propositions volontairement fausses rejetées avec le diagnostic attendu |
| ESBMC 8.6.0 | 8 assertions sur la décision et 10 sur les entrées du calcul du tag, vérifiées dans les deux modèles de mots, 32 et 64 bits |
| Contrôles négatifs ESBMC | 2 affirmations volontairement fausses réfutées en 64 bits, ce qui confirme que les cas vérifiés sont atteignables |
| Cible autonome `b3b03c6` | Correspondance des sources et intégration au binaire non établies ici |

Les 21 énoncés incluent des lemmes intermédiaires. Les 18 assertions décrivent les mêmes exigences dans les deux tailles de mots. Ces décomptes restent séparés de la matrice officielle des 15 obligations de révocation.

## Référence et portée

- [Référence GitHub publique figée](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb). Le commit source indiqué par son registre est `980fb0c50a32862d75b2fddb0946764da2ad01fc`.
- Cible de comparaison autonome distincte, `b3b03c69d0a05d0f6420157130990c8281b42e54`. La référence de recherche SEC-REVOKE `c21ef5e` est également distincte.
- Unité vérifiée dans ce dossier, l'enregistrement de données soumis à la fonction de vérification. La reconstruction d'une commande complète à partir de plusieurs enregistrements et sa remise à une sortie nécessitent des vérifications séparées.
- La session, la clé et le sens restent fixes dans chaque trace. Seules les transitions du vérificateur de données font progresser le compteur. Aucun résultat n'est transféré automatiquement aux transitions de gestion, au changement de clé, au redémarrage, à la restauration d'un état antérieur ou au comportement physique.
- Aucune édition de firmware, utilisation de clé réelle, exécution RF ou modification du dépôt d'origine. Ce sous-dossier ne contient ni exécutable tiers ni copie du firmware. Les fragments sont lus localement au moment de la vérification à partir des deux fichiers publics dont les empreintes sont fixées dans `checks/extract.py`.

## Lecture des preuves

Dans [le modèle Lean](proofs/AuthReplay.lean), la fonction `verify` calcule le compteur candidat par arithmétique directe. Elle reçoit une fonction de calcul de tag dont la sortie peut aussi signaler un échec. La comparaison entre tag calculé et tag reçu fait partie du modèle. La fonction de calcul elle-même demeure abstraite.

| Résultat | Énoncés à lire |
|---|---|
| Un seul candidat possible dans la fenêtre et garde complète d'acceptation | `candidate_residue`, `unique_candidate`, `acceptance_iff` |
| Un rejet laisse le compteur inchangé. Il ne revient jamais à zéro par dépassement | `rejected_unchanged`, `run_bounded`, `exhausted_rejects` |
| Sur toute trace finie, les compteurs acceptés sont strictement croissants | `accepted_strictly_increasing`, `no_counter_twice` |
| Deux présentations consécutives du même paquet ne peuvent toutes deux être acceptées | `immediate_duplicate_rejected` |
| Une seconde acceptation des mêmes octets nécessiterait un autre compteur complet et le même tag valide pour ces deux valeurs | `repeated_bytes_require_tag_equality`, `duplicate_rejected_if_no_tag_repeat` |
| Une modification du tag seul est rejetée au même compteur pour le même en-tête | `changed_tag_same_input_rejected` |
| Une modification de l'en-tête acceptée avec le même tag et le même compteur implique une collision | `altered_header_same_tag_requires_collision` |
| Toute acceptation a une émission antérieure correspondante ou constitue une falsification au sens du modèle | `origin_or_forgery`, sous hypothèse d'un journal d'émission fidèle |
| Une émission antérieure correspondante et l'unicité des compteurs suivent de deux hypothèses explicites | `authenticated_once_per_counter` |

**Deux hypothèses d'authentification.** Le journal `Sent` associe à chaque instant les enregistrements envoyés par l'émetteur légitime. `SenderSound` suppose que les enregistrements envoyés ont le tag correct. `NoFreshForgery` exclut, parmi les tentatives considérées, une paire compteur et en-tête munie d'un tag valide sans émission antérieure correspondante. Ces deux définitions sont indépendantes de la fonction d'acceptation. Le second prédicat est une hypothèse cryptographique. Le calcul de la probabilité de falsification et la sécurité de BLAKE2s ne sont pas prouvés.

**Limites des doublons.** La non-répétition d'un compteur est inconditionnelle dans le modèle. L'exclusion de toute répétition des mêmes octets à distance requiert une hypothèse locale supplémentaire sur le tag. Les exemples utilisent une fonction synthétique constante et deux exécutions distinctes pour illustrer pourquoi une preuve sur une trace continue ne suffit pas à couvrir ces situations. Aucun de ces exemples ne décrit une collision observée dans BLAKE2s.

**Origine au début de la trace.** Le prédicat `Origin` exige une émission à un instant strictement antérieur à la réception. À l’indice zéro, le journal ne contient aucun instant antérieur. Les hypothèses du théorème conditionnel excluent donc une acceptation dès la première tentative. Cette limite du modèle temporel laisse intact le résultat sur l’unicité des compteurs.

## Raccordement au C++ public

Le lanceur vérifie les empreintes puis extrait les corps C++ sans les modifier dans un répertoire temporaire.

| Vérification | Fragments du fichier public `cpp/include/SecureLRS.cpp` | Abstractions |
|---|---|---|
| C01 à C08 | `verifyPacket`, `constantTimeEqual`, `wipe` | Les préconditions de session sont symboliques. Le calcul renvoie huit octets quelconques ou un échec. Une assertion vérifie qu'il est appelé au plus une fois. |
| B01 à B10 | `calculatePacketTag`, `keyForDirection`, `store32`, `updateByte`, `updateLiteral` | Un observateur remplace les appels à la primitive cryptographique et contrôle les arguments, l'ordre, les tailles et la propagation des erreurs. |

Le premier contrôle compare la boucle du C++ à la formule directe aussi écrite dans Lean. Le second vérifie notamment que le compteur complet et l'en-tête sont fournis au calcul du tag. Les essais gardent les assertions de déroulement actives avec la borne 34. La correspondance entre la spécification C++ du harnais et sa formulation Lean est relue au niveau source. Aucune traduction intégrale C++ vers Lean n'est certifiée par machine.

## Rejeu depuis la racine du dépôt

Sur Linux x86-64, installer les outils une fois avec `python3 scripts/install_tools.py`. Les vérifications suivantes fonctionnent ensuite hors ligne.

```bash
./scripts/check_integrity.sh
./auth-replay/replay.sh
```

Le [résumé d’exécution](evidence/summary.txt), les [axiomes](evidence/axioms.txt) et les [exemples](proofs/Examples.lean) permettent de contrôler le périmètre. Les extraits [B](evidence/B-negative-excerpt.txt) et [C](evidence/C-negative-excerpt.txt) affichent volontairement un échec. Le lanceur exige le rejet des deux affirmations fausses.

Une réserve de traduction de direction a été signalée lors d’un essai bidirectionnel complémentaire avec ESBMC. Cette variante reste hors des 18 assertions publiées.

## Rejeu manuel depuis le sous-dossier auth-replay

Environnement de référence Linux x86-64, Python 3.10 ou plus récent. Les exécutables utilisés sont identifiés par SHA-256 selon le [registre des outils](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/blob/4ac04fcee057b7a7dd86b521c52db933c2055ecb/scripts/TOOLCHAIN.json). Indiquer les exécutables réels, par exemple celui de la distribution Lean et non le lanceur elan.

Pour rejouer uniquement les preuves et les contrôles Lean avec le binaire de référence dans le PATH, exécuter `python3 -B replay.py`. Le résultat affichera explicitement `C++: NOT_RUN` dans ce mode.

Pour la campagne complète, `LEAN` et `ESBMC` désignent les exécutables de référence et `PUBLIC` la racine du dépôt contenant les deux fichiers C++ de référence. Les journaux sont facultatifs. Choisir un nouveau répertoire hors du paquet.

```bash
sha256sum -c SHA256SUMS
python3 -B replay.py --lean "$LEAN" --esbmc "$ESBMC" \
  --public-include "$PUBLIC/cpp/include" --logs ../rejeu-auth-c2lrs
```

Le lanceur ne télécharge rien. Il s'arrête si une empreinte de source ou d'outil diffère ou si un contrôle négatif échoue pour une autre raison. Le dossier `evidence` fournit les résultats du contrôle effectué ici. Les journaux des tests négatifs contiennent les échecs intentionnels attendus.

## Comparaison en lecture seule avec le dépôt autonome

```bash
python3 -B compare_snapshot.py "$DEPOT_AUTONOME"
```

La commande lit deux fichiers au commit autonome indiqué, sans changer de branche, sans compilation et sans récupération distante. Le code de sortie vaut 0 pour deux fichiers identiques, 1 pour une différence et 2 pour une absence ou une ambiguïté. Ce contrôle a été testé ici sur des copies de test. L'original autonome n'était pas disponible.

Même si les fichiers sont identiques, il reste à établir que les corps sont bien ceux compilés, liés et appelés dans la livraison, que les préconditions de session sont satisfaites et que la commande complète conserve les garanties. Une différence documentaire seule ne réfute aucune propriété.
