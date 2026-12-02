<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Reproductibilité

[English](REPRODUCIBILITY.md) · [Français](REPRODUCIBILITY.fr.md) ·
[Українська](REPRODUCIBILITY.uk.md)

## Prérequis

- Linux x86-64.
- Python 3, un compilateur C++, `tar`, `zstd` et `unzip`.
- Environ 4 Gio de mémoire disponible pour la limite ESBMC configurée.
- Un accès réseau initial, uniquement pour télécharger les archives officielles
  verrouillées des outils.

Installer les versions exactes :

```bash
python3 scripts/install_tools.py
```

L'installateur vérifie les SHA-256 des archives et exécutables indiqués dans
`scripts/TOOLCHAIN.json`. Des outils existants peuvent être fournis via
`LEAN=...` et `ESBMC=...`, mais leurs empreintes doivent correspondre.

## Commande principale

```bash
./scripts/verify.sh
```

Phases séparées :

```bash
./scripts/check_integrity.sh
./scripts/verify_lean.sh
./scripts/verify_cpp.sh
```

Chaque exécution crée un répertoire horodaté sous `results/runs/`. Les sources
ne sont pas modifiées. Le code de sortie est `0` pour `PASS`, `1` pour `FAIL`
et `2` pour `BLOCKED`.

## Contrôles effectués

1. Chaque entrée scellée correspond à `SHA256SUMS` ; tout fichier persistant
   inattendu est refusé.
2. Lean compile la dépendance R6 et les deux modèles R7.
3. Les deux audits d'axiomes sont exécutés et les noms exacts sont vérifiés.
4. Les cinq propositions Lean fausses sont rejetées.
5. ESBMC vérifie les 30 contrats dans les modèles 32 et 64 bits.
6. Une mutation temporaire qui neutralise la demande de publication est
   détectée.
7. Le résumé conserve la qualification globale à `NOT_ESTABLISHED`.

## Vérification dans une copie vierge

Copier le dépôt sans `.git`, `.tools` ni `results/runs`, installer les outils
verrouillés dans la copie et lancer `./scripts/verify.sh`. Aucun script ne
dépend d'un chemin source privé.

## Docker

Le Dockerfile verrouille l'image de base par digest et installe les mêmes
outils vérifiés. Docker améliore la répétabilité de l'environnement ; il ne
constitue pas une preuve supplémentaire.

