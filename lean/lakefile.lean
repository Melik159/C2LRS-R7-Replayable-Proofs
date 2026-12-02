-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import Lake
open Lake DSL

package "c2lrs-r7-replayable-proofs" where
  version := v!"0.1.0"

lean_lib Proofs where
  srcDir := "Proofs"
  roots := #[
    `RevocationEndToEnd,
    `RevocationEndToEndR7,
    `RcOutputCoverageR7
  ]

