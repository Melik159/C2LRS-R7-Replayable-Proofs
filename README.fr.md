<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS R7 — Preuves formelles rejouables

**Recherche C2Spectrum — Sécurité des firmwares embarqués**

[English](README.md) · [Français](README.fr.md) ·
[Українська](README.uk.md)

> Ce dépôt contient des éléments de preuve pour certaines propriétés formelles
> et des contrats C++ locaux. Il ne démontre **ni** la correction complète du
> firmware, **ni** une assurance au niveau binaire, **ni** une qualification
> matérielle, **ni** la sûreté opérationnelle.

Ce paquet autonome exporte des éléments C2LRS R7 authentiques et publiables au
commit source `980fb0c50a32862d75b2fddb0946764da2ad01fc`. Certains noms de fichiers,
espaces de noms et enregistrements historiques conservent l'ancien identifiant
`SecureLRS` afin que les preuves restent identiques octet pour octet et
traçables. Ce sont des identifiants d'implémentation hérités, pas le nom public
du projet. Le paquet ne contient aucun firmware privé, aucune clé d'équipement,
aucune configuration de déploiement et aucune procédure RF.

## Éléments publiquement rejouables

- 25 théorèmes Lean R7 : 13 sur la révocation logicielle de bout en bout et 12
  sur la couverture des sorties RC.
- 3 témoins Lean R7, dont des témoins honnêtes de frontière et un
  contre-exemple de persistance conservé.
- 5 propositions volontairement fausses que Lean doit rejeter.
- 30 contrats C++ locaux nommés, vérifiés par ESBMC avec les modèles 32 et
  64 bits : 17 contrats runtime/persistance, 9 contrats de pipeline de
  raffinement et 4 contrats d'enregistrement persistant.
- Contrôle d'intégrité SHA-256 et outils verrouillés Lean 4.19.0 / ESBMC 8.6.0.

La dépendance de modèle R6 est également compilée. Ses 9 théorèmes de propriété
et ses 4 témoins ne sont pas ajoutés au décompte R7 ci-dessus.

La campagne R7 privée a aussi vérifié 21 contrats C++ portant directement sur
les sorties RC et des corps issus de la production. Ces corps ne sont pas
exportés, car leur frontière de publication GPLv3/sources privées n'est pas
encore validée. Ce paquet public ne prétend donc pas rejouer ces 21 contrats ni
le chemin complet du firmware.

## Reproduire

Sous Linux x86-64 :

```bash
python3 scripts/install_tools.py
./scripts/verify.sh
```

Ou avec Docker :

```bash
docker build -t c2lrs-r7-proofs .
docker run --rm -v "$PWD:/work" c2lrs-r7-proofs
```

Le vérificateur calcule les compteurs à partir des sorties réelles de Lean et
d'ESBMC. Un outil absent ou dont l'empreinte diffère produit `BLOCKED`, jamais
un faux `PASS`.

## Périmètre scientifique

Lean démontre des propriétés de machines de transition explicites. ESBMC
vérifie des contrats bornés sur les fonctions C++ incluses, sous les hypothèses
documentées. Le paquet n'établit pas un raffinement global Lean → C++ vérifié
par machine, la correction du compilateur, une preuve sémantique des binaires,
ni une qualification temporelle ou RF sur matériel.

Consulter le [périmètre scientifique](docs/SCIENTIFIC_SCOPE.fr.md),
l'[index des preuves](docs/PROOF_INDEX.fr.md), la
[restitution de référence](docs/RESULTS.fr.md), la
[note de nommage et provenance](docs/NAMING_AND_PROVENANCE.fr.md), la
[reproductibilité](docs/REPRODUCIBILITY.fr.md) et les
[obligations ouvertes](docs/OPEN_OBLIGATIONS.fr.md).

## Provenance et licences

Chaque source exportée possède une origine et une empreinte SHA-256. Les
contributions originales C2Spectrum présentes ici sont sous Apache-2.0. Le
firmware GPLv3 dérivé d'ExpressLRS est exclu et n'est pas requalifié sous une
autre licence. Voir [licences](docs/LICENSING.md) et `provenance/`.

Auteur scientifique : **Mélik Lemariey**, Founder — C2Spectrum  
Contact : `ceo@c2spectrum.com` · <https://c2spectrum.com>

