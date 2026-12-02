<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Licensing and redistribution boundary

The original C2Spectrum contributions exported here are licensed under
Apache-2.0. SPDX headers identify the applicable license at file level. The
included `cpp/include/` component was already distributed under Apache-2.0 in
the private scientific baseline; its license and notice are preserved.

This package deliberately excludes the ExpressLRS-derived firmware tree and
the direct RC-output harnesses that depend on private or GPLv3-derived
production bodies. Nothing here relicenses GPLv3 material under Apache-2.0.

The pinned Lean and ESBMC executables are downloaded from their upstream
release locations and are not redistributed in this repository. Their own
licenses apply. The Docker base image is referenced by immutable digest.

If a later publication adds firmware-derived files, their provenance and
license must be reviewed separately before they are merged.

