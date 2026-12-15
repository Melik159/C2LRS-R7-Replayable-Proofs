<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS et la chaîne de commande

[Accueil](../../README.fr.md) · [English](../en/presentation.md) · [Français](../fr/presentation.md) · [Українська](../uk/presentation.md)

Un mouvement de manche devient une suite d’octets. Un récepteur qui reconnaît le format d’une trame doit encore décider si la source a le droit de commander, si le message est intact et s’il est encore admissible. Une répétition exacte peut conserver une marque d’authentification correcte. Le récepteur garde donc un état entre les messages. [Spécification et hypothèses](modele-de-menace.md) · D3, T2.

**Émetteur → canal radio non fiable → contrôle du message → autorisation de publier → pilote → périphérique**

Publier signifie rendre une commande disponible au logiciel de sortie. Une remise se produit quand ce logiciel confie le travail au pilote. La fin de l’émission physique est un troisième événement. [Exemple de retrait](results.md).

| Besoin | Question concrète | Portée |
|---|---|---|
| Authentification | Un membre de la paire a-t-il émis ce message ? | Origine conditionnelle, secret partagé. T2, D3. |
| Intégrité | Les données protégées ont-elles changé ? | Marque calculée avec une clé. D3, D4. |
| Anti-rejeu | Ce compteur a-t-il déjà servi ? | État de session continu. [Preuve](../../auth-replay/README.fr.md). |
| Autorisation | La commande est-elle encore permise ? | Décision distincte à la publication. D1, D8. |
| Confidentialité | Un tiers peut-il lire le trafic ? | Aucun secret radio revendiqué. T2. |
| Disponibilité | Une commande arrivera-t-elle à temps ? | Perte totale admise. T1, [progression](remaining.md). |

## Choisir le bon périmètre

**Intégration.** ExpressLRS 4.1.0 fournit l’environnement de communication de la branche intégrée. La recherche R7 étudie la révocation pour quatre configurations SX127x, en émission et réception sur ESP32 et ESP32-S3. D8 décrit une étape antérieure. [Évolution de la campagne](changelog.md).

**Autonome.** La chaîne indépendante emploie le cœur C++ et ses propres entrées et sorties. La réutilisation dépend du modèle exact, du rôle, de la bande et de l’interface. La compilation de neuf images et six paires simulées ne valident pas un exemplaire. Le protocole radio autonome ne communique pas directement avec ExpressLRS. D1, D2, L1.

**Intégration technique** · [Fonctions](fonctionnalites.md) → [Écarts par version](ecarts-versions.md) → [Limites](limites.md).

**Évaluation scientifique** · [Exigences](matrice-de-tracabilite.md) → [Méthodes](verification-formelle.md) → [Pièces historiques](../PROOF_INDEX.fr.md).

[Documents et empreintes](../science/references.csv) · [Reproduction](reproduction.md)
