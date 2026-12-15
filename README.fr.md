<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS · Protéger les commandes radio

[English](README.md) · [Français](README.fr.md) · [Українська](README.uk.md)

**Un récepteur doit-il exécuter une commande valide qu’il a déjà reçue ?** Un message enregistré hier peut être intact. Le récepteur doit vérifier son origine, sa session et son éventuelle réutilisation.

C2LRS vise à sécuriser les radiocommandes numériques grand public. Son micrologiciel peut réutiliser certains équipements existants, sous réserve de vérifier la carte et son profil. Ce dépôt rassemble les preuves et les expériences logicielles reproductibles.

L’**authentification** vérifie l’origine, l’**intégrité** détecte les modifications et l’**anti-rejeu** écarte les répétitions. La **confidentialité** masquerait le contenu. La **disponibilité** maintiendrait le service. C2LRS ne revendique ni le secret des échanges radio ni une protection contre le brouillage.

[Deux versions](docs/fr/presentation.md) sont étudiées. La campagne R7 porte sur l’intégration à ExpressLRS. La version autonome utilise ses propres chemins de commande. [Leurs garanties se lisent séparément](docs/fr/ecarts-versions.md).

## Quelles menaces ?

Le [modèle de menace](docs/fr/modele-de-menace.md) envisage un adversaire **radio** qui écoute, retarde ou injecte des paquets sans connaître la clé au départ, un adversaire **logiciel** qui exploite des défauts, et un adversaire **physique** qui peut restaurer la mémoire ou compromettre une clé. Ces capacités ne sont que partiellement couvertes.

## Quelles protections ?

Les deux appareils établissent une session à partir d’un secret partagé. Le récepteur contrôle la marque d’authentification et le compteur avant de transmettre la commande. L’intégration R7 permet aussi de demander la révocation de l’appairage. [Inventaire des onze familles de fonctions](docs/fr/fonctionnalites.md).

## Qu’a-t-on démontré ?

| Question | Résultat et frontière |
|---|---|
| [Rejeu](auth-replay/README.fr.md) | À session, clé et sens fixes, le modèle accepte chaque compteur complet au plus une fois. La preuve d’origine suppose notamment qu’un tiers ne peut pas forger une marque valide. |
| [Révocation R7](docs/fr/results.md) | Dès que le récepteur accepte la demande, il bloque les nouvelles commandes. Une publication en cours peut finir. Une fois la révocation effective, le modèle exclut toute nouvelle transmission de commande au pilote logiciel. |

[Garanties et hypothèses](docs/fr/garanties-de-securite.md) · [Matrice des menaces et des preuves](docs/fr/matrice-de-tracabilite.md)

## Comment lire les preuves ?

Lean vérifie les raisonnements mathématiques. ESBMC, un vérificateur borné de programmes, contrôle des portions de C++. Les [trois expériences publiques](docs/fr/verification-formelle.md) sont distinctes.

Pour la [révocation](docs/fr/matrix.md), **13 obligations logicielles sur 15** sont closes sur quatre configurations de recherche. Ce bilan inclut des travaux internes. Il ne mesure pas la sécurité globale.

## Quelles limites ?

Restaurer un ancien état peut rétablir une autorisation. Si tous les messages se perdent, la révocation peut ne jamais aboutir. Les preuves ne qualifient ni la cryptographie, ni le matériel, ni les effets physiques. [Limites et contre-exemples](docs/fr/limites.md).

## Vérifier soi-même

Sous Linux x86-64, consultez les [prérequis et résultats attendus](docs/fr/reproduction.md), puis lancez ces commandes à la racine d’un clone propre.

```bash
python3 scripts/install_tools.py
./scripts/check_integrity.sh
./auth-replay/replay.sh
./scripts/verify.sh
./final/replay.sh
```

[Parcours scientifique](docs/fr/methods.md) · [Historique](docs/fr/changelog.md) · [Version](docs/fr/release.md) · [Provenance](final/provenance.csv)

[Hypothèses R7](docs/fr/limits.md) · [Obligations restantes](docs/fr/remaining.md) · [Premier export](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb)

Mélik Lemariey · C2Spectrum · [Apache-2.0](LICENSE) · [NOTICE](NOTICE) · [Licences](docs/LICENSING.md)
