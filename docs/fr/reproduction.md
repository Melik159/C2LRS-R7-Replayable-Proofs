<!-- SPDX-License-Identifier: Apache-2.0 -->

# Reproduire les résultats

[Accueil](../../README.fr.md) · [English](../en/reproduction.md) · [Українська](../uk/reproduction.md) · [SEC-REVOKE](matrix.md)

## Rejouer les trois expériences

Prévoir Linux x86-64, Git, Bash, Python 3.10 ou ultérieur, les utilitaires GNU dont `sha256sum` et `diff`, `tar`, `zstd`, `unzip`, un compilateur C++ et de la mémoire pour la limite de 4 Gio du vérificateur. Une connexion est requise pour le clone et le téléchargement initial. Le calcul ne nécessite ni firmware privé ni carte.

```bash
git clone https://github.com/Melik159/C2LRS-R7-Replayable-Proofs.git
cd C2LRS-R7-Replayable-Proofs
git rev-parse HEAD
```

Conserver l’identifiant affiché et le comparer à la version examinée. Éviter de créer des journaux à la racine, car le contrôle d’intégrité signale les fichiers supplémentaires. Exécuter chaque ligne après le succès de la précédente.

```bash
python3 scripts/install_tools.py
./scripts/check_integrity.sh
./auth-replay/replay.sh
./scripts/verify.sh
./final/replay.sh
```

Le [registre des outils](../../scripts/TOOLCHAIN.json) fixe Lean 4.19.0 et ESBMC 8.6.0. L’installateur vérifie les archives et exécutables dans `.tools/`. Une fois installés, les contrôles fonctionnent hors connexion. Attendre `INTEGRITY: PASS` puis les [résultats par expérience](verification-formelle.md). Les échecs attendus des contrôles négatifs sont interprétés par les lanceurs. Un code de sortie non nul du lanceur exige d’examiner son journal.

## Mesure indépendante du 15 décembre 2026

Relevé communiqué par l’évaluateur sur un ordinateur Linux x86-64, 16 Go de mémoire vive, Python 3.10.12. Ce sont des observations sur cette machine, hors installation. Les journaux chronométriques bruts de cette mesure ne sont pas fournis ici.

| Lanceur | Durée observée |
|---|---|
| P1 · `./auth-replay/replay.sh` | 28,878 s |
| P2 · `./scripts/verify.sh` | 56,011 s |
| P3 · `./final/replay.sh` | 7,246 s |
| **Total des trois rejeux** | **92,135 s** |

Les durées varient avec le processeur, la mémoire disponible, les accès disque et la charge. Aucun délai maximal ne s’en déduit. [P1 en détail](../../auth-replay/README.fr.md) · [Matrice de traçabilité](matrice-de-tracabilite.md).

## Choisir le résultat à vérifier

Exécutez les commandes à la racine d’une copie propre sous Linux x86-64. Utilisez un terminal Bash, Python 3.10 ou ultérieur, les outils GNU usuels dont `sha256sum`, et `diff`. Vérifiez la provenance du dépôt ou de l’archive par un canal de confiance. Un manifeste inclus détecte une modification accidentelle sans authentifier l’éditeur.

### A · Dix déclarations finales SW-03 et SW-10

Installez la distribution [Lean 4.19.0](https://github.com/leanprover/lean4/releases/tag/v4.19.0). Comparez le SHA-256 de l’archive à [TOOLCHAIN.json](../../scripts/TOOLCHAIN.json), puis adaptez le chemin absolu. Les deux commandes fonctionnent sans réseau après installation.

```bash
./scripts/check_integrity.sh
LEAN=/opt/lean-4.19.0-linux/bin/lean ./final/replay.sh
```

Le [script](../../final/replay.sh) vérifie son propre manifeste et l’exécutable, compile six modules dans un répertoire temporaire neuf et lance le septième fichier, l’[audit](../../final/models/SW03SW10FinalVerdictsAudit.lean). Il compare la sortie intégrale aux [dix lignes attendues](../../final/expected.txt) et affiche le chemin des journaux. Le succès se termine par `PASS — SW-03 / SW-10 · 10 Lean declarations`. Un outil absent ou d’empreinte différente donne `BLOCKED`. Toute divergence de compilation ou d’audit interrompt le rejeu. La distribution complète et le système hôte font partie de l’environnement de confiance.

### B · Premier export, figé à sa référence

Pour installer les deux outils depuis leurs distributions amont, prévoyez aussi `tar`, `zstd`, `unzip`, un compilateur C++ et la mémoire requise par la limite ESBMC de 4 Gio. Le téléchargement initial nécessite le réseau.

```bash
python3 scripts/install_tools.py
./scripts/verify.sh
```

Les vérifications séparées sont `./scripts/verify_lean.sh` et `./scripts/verify_cpp.sh`. Après installation, `./final/replay.sh` trouve aussi Lean sous `.tools/`. Le [rapport historique](../../results/reference/summary.json) consigne 25 théorèmes R7, 3 témoins, 5 négatifs rejetés, 30 contrats sous deux modèles et un mutant détecté. Le [second rapport](../../results/restoration/summary.json) conserve la restauration. La dépendance R6 reste hors compteur. Le vérificateur historique écrit dans `results/runs/` et ne lance pas A. Le nombre de fichiers scellés évolue avec cette édition.

La variante Docker du premier export exécute uniquement le volet B. La construction télécharge les dépendances. Le répertoire monté doit être accessible en écriture pour les journaux.

```bash
docker build -t c2lrs-r7-proofs .
docker run --rm -v "$PWD:/work" c2lrs-r7-proofs
```

### C · Résultats rapportés

Les 21 contrats directs de sortie, l’inventaire complet, les tests natifs et mutants de campagne, les remontages, la chaîne SDK et les images SW-12, les lemmes de composition et les bancs complets SW-13 ne sont pas intégralement disponibles ici. L’[index](../../final/provenance.csv) donne des empreintes de référence relatives à chaque étude sous `research/formal-verification/`. `REFERENCE_ONLY` indique une pièce non fournie. Une empreinte ne remplace pas ses octets.

Aucune de ces commandes n’atteste la matrice entière, les effets physiques ou le firmware autonome. Ne mélangez pas les fichiers portant le même nom entre `lean/Proofs/` et `final/models/`.
