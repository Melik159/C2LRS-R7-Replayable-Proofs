#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mélik Lemariey
# SPDX-License-Identifier: Apache-2.0
"""Fail closed on common publication leaks, broken links, and license gaps."""

from __future__ import annotations

import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
ERRORS: list[str] = []
SKIP_ROOTS = {".git", ".tools", ".work", "results", "__pycache__"}
TEXT_SUFFIXES = {".md", ".txt", ".json", ".csv", ".cff", ".py", ".sh",
                 ".cpp", ".h", ".lean", ".toml", ".yml", ".yaml"}
SECRET_PATTERNS = {
    "private key": re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
    "GitHub token": re.compile(r"\b(?:ghp|github_pat)_[A-Za-z0-9_]{20,}\b"),
    "AWS key": re.compile(r"\bAKIA[0-9A-Z]{16}\b"),
    "private filesystem path": re.compile(r"/(?:srv|home)/ubuntu/"),
}


files = []
for path in ROOT.rglob("*"):
    if any(part in SKIP_ROOTS for part in path.relative_to(ROOT).parts):
        continue
    if path.is_symlink():
        ERRORS.append(f"symlink is not allowed: {path.relative_to(ROOT)}")
    if path.is_file():
        files.append(path)

for path in files:
    if path.suffix not in TEXT_SUFFIXES and path.name not in {
            "Dockerfile", "LICENSE", "NOTICE", ".gitignore", ".dockerignore"}:
        continue
    text = path.read_text(errors="replace")
    for label, pattern in SECRET_PATTERNS.items():
        if pattern.search(text):
            ERRORS.append(f"{label} pattern in {path.relative_to(ROOT)}")
    if path.suffix == ".md":
        for target in re.findall(r"\[[^]]+\]\(([^)]+)\)", text):
            if target.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = target.split("#", 1)[0].strip("<>")
            if target and not (path.parent / target).resolve().is_file():
                ERRORS.append(
                    f"broken relative link in {path.relative_to(ROOT)}: {target}")

source_files = [path for path in files if path.suffix in {
    ".cpp", ".h", ".lean", ".py", ".sh", ".yml", ".yaml"}]
for path in source_files:
    head = path.read_text(errors="replace")[:500]
    if "SPDX-License-Identifier: Apache-2.0" not in head:
        ERRORS.append(f"missing Apache-2.0 SPDX identifier: {path.relative_to(ROOT)}")

for name in ("provenance/PROPERTIES.json", "provenance/SOURCE_ORIGINS.json",
             "provenance/EXPORT_MAP.json", "provenance/DOCUMENT_TRACEABILITY.json",
             "scripts/TOOLCHAIN.json"):
    try:
        json.loads((ROOT / name).read_text())
    except (OSError, json.JSONDecodeError) as error:
        ERRORS.append(f"invalid JSON {name}: {error}")

origins = json.loads((ROOT / "provenance/SOURCE_ORIGINS.json").read_text())
for item in origins["files"]:
    if item["license"] != "Apache-2.0":
        ERRORS.append(f"unexpected exported source license: {item['public']}")

result = {
    "status": "PASS" if not ERRORS else "FAIL",
    "files_reviewed": len(files),
    "source_files_with_spdx_checked": len(source_files),
    "errors": ERRORS,
    "scope": "Heuristic publication audit; not legal advice or a substitute for human review."
}
print(json.dumps(result, indent=2, ensure_ascii=False))
raise SystemExit(0 if not ERRORS else 1)

