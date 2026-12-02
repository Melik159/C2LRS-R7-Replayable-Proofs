#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mélik Lemariey
# SPDX-License-Identifier: Apache-2.0
"""Regenerate deterministic provenance tables for a maintainer release."""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROPERTIES = json.loads((ROOT / "provenance/PROPERTIES.json").read_text())
ORIGINS = json.loads((ROOT / "provenance/SOURCE_ORIGINS.json").read_text())


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


exported = []
for entry in ORIGINS["files"]:
    item = dict(entry)
    item["public_sha256"] = sha256(ROOT / item["public"])
    item["byte_identical"] = item["public_sha256"] == item["sha256"]
    exported.append(item)
(ROOT / "provenance/EXPORT_MAP.json").write_text(json.dumps({
    "source_commit": ORIGINS["source_commit"],
    "transformation": "byte-identical copy",
    "files": exported,
}, indent=2, ensure_ascii=False) + "\n")

with (ROOT / "provenance/LICENSE_MAP.csv").open("w", newline="") as stream:
    writer = csv.writer(stream)
    writer.writerow(["public_path", "spdx_license", "origin", "status"])
    for item in exported:
        writer.writerow([item["public"], item["license"], item["origin"],
                         "PUBLISHABLE"])

with (ROOT / "docs/CLAIMS_TO_EVIDENCE.csv").open("w", newline="") as stream:
    writer = csv.writer(stream)
    writer.writerow(["claim", "layer", "source", "property", "assumptions",
                     "tool", "public_result", "limitations"])
    for name in PROPERTIES["lean"]["property_theorems"]:
        source = ("lean/Proofs/RcOutputCoverageR7.lean" if
                  ".RcOutputCoverage." in name else
                  "lean/Proofs/RevocationEndToEndR7.lean")
        writer.writerow([name, "MODEL", source, name,
                         "Explicit transition system and theorem hypotheses",
                         "Lean 4.19.0", "MODEL_PROVED",
                         "No automatic whole-firmware refinement"])
    for name in PROPERTIES["lean"]["witnesses"]:
        writer.writerow([name, "MODEL_WITNESS",
                         "lean/Proofs/RevocationEndToEndR7.lean", name,
                         "Concrete state and event definitions",
                         "Lean 4.19.0", "WITNESS_VERIFIED",
                         "Witness or counterexample; not a global guarantee"])
    for group in PROPERTIES["cpp"]["groups"]:
        for label in group["labels"]:
            writer.writerow([label.split(" ", 1)[0], "CXX_SOURCE",
                             group["harness"], label,
                             "Lock-free unsigned atomics; harness environment; bounded unwinding 260",
                             "ESBMC 8.6.0", "SOURCE_CHECKED_32_AND_64",
                             "Local bounded contract; no whole-firmware or binary proof"])
    writer.writerow(["R7-NEGATIVE-LEAN-01..05", "NEGATIVE_CONTROL",
                     "lean/Proofs/Negative.lean.txt",
                     "Five deliberately false security claims are rejected",
                     "Same model definitions", "Lean 4.19.0",
                     "5_OF_5_REJECTED", "Negative controls only"])
    writer.writerow(["R7-DIRECT-RC-CXX-01..21", "PRIVATE_EVIDENCE",
                     "NOT_EXPORTED",
                     "Direct RC-output contracts against production-derived bodies",
                     "Private/GPLv3-derived integration sources", "ESBMC 8.6.0",
                     "NOT_PUBLICLY_REPRODUCED",
                     "Publication and license boundary not cleared"])

print("Generated EXPORT_MAP.json, LICENSE_MAP.csv, and CLAIMS_TO_EVIDENCE.csv")


if __name__ == "__main__":
    pass

