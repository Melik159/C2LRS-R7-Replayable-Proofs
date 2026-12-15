<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS R7 · Révocation et limites de progression

[Accueil](../../README.fr.md) · [English](../en/release.md) · [Українська](../uk/release.md) · [SEC-REVOKE](matrix.md)

Édition proposée `R7-public-evidence-2` · Référence scientifique `c21ef5eca982145a07d7a39334fa54f619b93111`.

Cette édition présente les résultats finaux de SEC-REVOKE sur quatre configurations ESP32 et ESP32-S3 avec SX127x. La matrice passe de 9 à **13/15 CLOSED**. SW-05, SW-09, SW-12 et SW-13 sont closes. Le raffinement de traces coexiste avec 12/12 témoins historiques résolus dans leurs domaines et 1/15 égalité universelle stricte établie.

**SW-03 OPEN.** Une restauration cohérente admise peut ramener le modèle à un état autorisé au redémarrage.

**SW-10 PARTIAL.** Une trace de succès existe. Certaines exécutions admises n’atteignent jamais la révocation effective. Aucune borne universelle ne suit des hypothèses initiales.

## Évaluer cette édition

Après extraction de la distribution source et installation de Lean 4.19.0 Linux x86-64, exécutez `./scripts/check_integrity.sh` puis `LEAN=/opt/lean-4.19.0-linux/bin/lean ./final/replay.sh` en adaptant le chemin. Le rejeu vérifie dix déclarations. Le corpus historique et son vérificateur restent disponibles séparément.

La distribution comprend les sources, les documents et les journaux sélectionnés. Elle exclut l’archive interne, les exécutables tiers et les images de firmware. Les campagnes de production SW-12 et SW-13 sont documentées sans rejeu intégral public. Aucun taux global de sécurité, aucune qualification matérielle et aucune extension au firmware autonome Heltec ne sont revendiqués.

[Matrice](matrix.md) · [Reproduction](reproduction.md) · [Limites](remaining.md) · [Historique](changelog.md)
