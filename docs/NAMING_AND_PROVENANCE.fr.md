<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Nommage et provenance

[English](NAMING_AND_PROVENANCE.md) ·
[Français](NAMING_AND_PROVENANCE.fr.md) ·
[Українська](NAMING_AND_PROVENANCE.uk.md)

Le nom public du projet et du dépôt est **C2LRS**.

Les preuves ont été extraites du commit scientifique
`980fb0c50a32862d75b2fddb0946764da2ad01fc`. Plusieurs sources vérifiées,
symboles C++, espaces de noms, identifiants filaires et journaux de référence
contiennent l'ancien identifiant `SecureLRS`. Ces éléments sont conservés sans
modification : les renommer casserait la provenance octet par octet et ferait
de l'export une adaptation plutôt que la preuve authentique vérifiée.

En conséquence :

- `C2LRS` est le nom public actuel du projet ;
- les identifiants `SecureLRS*` présents dans les sources exactes sont des
  identifiants historiques d'implémentation ;
- leur présence ne renomme pas le projet public ;
- `provenance/SOURCE_ORIGINS.json` et `provenance/EXPORT_MAP.json` relient
  chaque source exportée à son chemin original et à son SHA-256.

Tout futur renommage dans le code source constituera une nouvelle baseline à
vérifier et devra être rejoué avant de remplacer les résultats présents.

