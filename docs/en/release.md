<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS R7 · Revocation and progress limits

[Home](../../README.md) · [Français](../fr/release.md) · [Українська](../uk/release.md) · [SEC-REVOKE](matrix.md)

Proposed edition `R7-public-evidence-2` · Scientific reference `c21ef5eca982145a07d7a39334fa54f619b93111`.

This edition reports final SEC-REVOKE results on four ESP32 and ESP32-S3 configurations with SX127x. The matrix advances from 9 to **13/15 CLOSED**. SW-05, SW-09, SW-12 and SW-13 are closed. Trace refinement coexists with 12/12 historical witnesses resolved in their domains and 1/15 strict universal equality established.

**SW-03 OPEN.** An admitted coherent restoration can return the model to an authorized state at reboot.

**SW-10 PARTIAL.** A successful trace exists. Some admitted executions never reach effective revocation. No universal bound follows from the original assumptions.

## Evaluate this edition

After extracting the source distribution and installing Linux x86-64 Lean 4.19.0, run `./scripts/check_integrity.sh` then `LEAN=/opt/lean-4.19.0-linux/bin/lean ./final/replay.sh`, adjusting the path. The replay checks ten declarations. The historical corpus and verifier remain separately available.

This distribution includes sources, documents and selected logs. It excludes the internal archive, third-party executables and firmware images. Production campaigns for SW-12 and SW-13 are documented without full public replay. No global security score, hardware qualification or extension to standalone Heltec firmware is claimed.

[Matrix](matrix.md) · [Reproduction](reproduction.md) · [Limits](remaining.md) · [History](changelog.md)
