<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS R7 · Vérification de la révocation

[English](README.md) · [Français](README.fr.md) · [Українська](README.uk.md)

[Authentification et protection contre le rejeu](auth-replay/README.fr.md) · Dans une session continue, à clé et sens de communication fixes, le modèle accepte chaque compteur complet au plus une fois. Cette étude distincte réunit 21 théorèmes et lemmes Lean et 18 assertions C++ par taille de mot. L’authentification dépend d’hypothèses cryptographiques explicites.

**13 des 15 obligations logicielles de SEC-REVOKE sont closes.** Ce décompte porte sur la révocation d’un appairage dans quatre configurations TX/RX ESP32 et ESP32-S3 avec SX127x. Il ne mesure ni la sécurité globale du firmware ni celle de la paire autonome Heltec.

Que peut encore publier un récepteur après une demande acceptée ? Il refuse toute nouvelle publication de commande. Une publication déjà engagée peut se terminer. Une fois la révocation effective, le modèle garantit que le nombre de remises logicielles au pilote ne croît plus. Des octets déjà confiés au périphérique peuvent encore sortir.

| Résultat | Ce que le lecteur peut vérifier |
|---|---|
| **SW-12 CLOSED** · Chemin de stockage de production | La campagne documente deux copies synchronisées, fermées et relues. Les reconstructions et les contrôles SDK restent des résultats rapportés. |
| **SW-13 CLOSED** · Raffinement des traces admissibles | La campagne résout 12/12 témoins dans leurs domaines. Une seule égalité stricte sur quinze est prouvée. La simulation complète et les bancs de production restent hors de cet export. |
| **SW-03 OPEN** · Restauration | Lean montre pourquoi le refus au démarrage dépend de la conservation d’un enregistrement engagé. |
| **SW-10 PARTIAL** · Progression bornée | Lean donne une exécution réussie et des exécutions admises qui empêchent la garantie universelle. |

## Deux expériences séparées

Avec la distribution Linux x86-64 de Lean 4.19.0, [le rejeu ciblé](docs/fr/reproduction.md) vérifie dix déclarations sur SW-03 et SW-10. Les entrées du modèle final sont isolées du corpus historique.

```bash
./scripts/check_integrity.sh
LEAN=/opt/lean-4.19.0-linux/bin/lean ./final/replay.sh
```

Adaptez le chemin à votre installation. Le [premier export](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb) reste disponible via `./scripts/verify.sh` avec les outils verrouillés. Il porte sur 25 théorèmes R7, 3 témoins, 5 assertions fausses et 30 contrats C++ bornés. Aucun des deux rejeux ne recalcule les treize clôtures.

## Lire les résultats

- [Résultats scientifiques](docs/fr/results.md)
- [Méthode](docs/fr/methods.md)
- [Matrice commentée](docs/fr/matrix.md)
- [Hypothèses et limites](docs/fr/limits.md)
- [Obligations restantes](docs/fr/remaining.md)
- [Reproduction](docs/fr/reproduction.md)
- [Évolution depuis la première publication](docs/fr/changelog.md)
- [Notes de version](docs/fr/release.md)

Référence scientifique figée `c21ef5eca982145a07d7a39334fa54f619b93111` · `c2lrs-r7-scientific-final-c21ef5e` (tag local de recherche).

L’index [de provenance](final/provenance.csv) distingue les fichiers fournis des références internes. Les anciens guides à la racine de `docs/` et les journaux de référence sous `results/` décrivent la première édition. Aucune édition ne qualifie le matériel ou la liaison radio, ni ne prouve la sémantique du binaire.

Mélik Lemariey · C2Spectrum · [Apache-2.0](LICENSE) · [Mentions](NOTICE) · [Licences du premier export](docs/LICENSING.md)
