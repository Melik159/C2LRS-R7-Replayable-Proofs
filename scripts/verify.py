#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mélik Lemariey
# SPDX-License-Identifier: Apache-2.0
"""Replay the public R7 Lean and C++ evidence without claiming firmware qualification."""

from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import time


ROOT = Path(__file__).resolve().parents[1]
LOCK = json.loads((ROOT / "scripts/TOOLCHAIN.json").read_text())
PROPERTIES = json.loads((ROOT / "provenance/PROPERTIES.json").read_text())
ORIGINS = json.loads((ROOT / "provenance/SOURCE_ORIGINS.json").read_text())


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def relative(path: Path) -> str:
    try:
        return str(path.resolve().relative_to(ROOT))
    except ValueError:
        return path.name


def integrity() -> dict[str, object]:
    manifest = ROOT / "SHA256SUMS"
    errors: list[str] = []
    checked: set[str] = set()
    if not manifest.is_file():
        return {"status": "FAIL", "verified": 0,
                "errors": ["SHA256SUMS is missing"]}

    for raw in manifest.read_text().splitlines():
        if not raw.strip():
            continue
        try:
            expected, name = raw.split("  ", 1)
            item = Path(name)
            path = ROOT / item
            safe = (not item.is_absolute() and ".." not in item.parts and
                    not path.is_symlink() and path.is_file())
            if not safe or sha256(path) != expected:
                raise ValueError
            checked.add(name)
        except (ValueError, OSError):
            errors.append(f"missing, unsafe, or changed manifest entry: {raw}")

    ignored_roots = {".git", ".tools", ".work", "__pycache__"}
    for path in ROOT.rglob("*"):
        if not path.is_file():
            continue
        item = path.relative_to(ROOT)
        parts = set(item.parts)
        name = str(item)
        if (item.parts[0] in ignored_roots or "__pycache__" in parts or
                ".lake" in parts or name.startswith("results/runs/") or
                name == "lean/lake-manifest.json" or name == "SHA256SUMS"):
            continue
        if name not in checked:
            errors.append(f"unmanifested persistent file: {name}")

    for entry in ORIGINS["files"]:
        path = ROOT / entry["public"]
        if not path.is_file() or sha256(path) != entry["sha256"]:
            errors.append(f"source provenance seal mismatch: {entry['public']}")

    return {"status": "PASS" if not errors else "FAIL",
            "verified": len(checked), "errors": errors}


def verification_tool(name: str) -> tuple[Path | None, str | None]:
    override = os.environ.get(name.upper())
    if override:
        candidate = Path(override).expanduser()
    else:
        candidate = ROOT / ".tools" / LOCK["downloads"][name]["executable"]
    if not candidate.is_file():
        discovered = shutil.which(override or name)
        if not discovered:
            return None, (f"BLOCKED: {name} executable missing; run "
                          "python3 scripts/install_tools.py")
        candidate = Path(discovered)
    expected = LOCK["downloads"][name]["binary_sha256"]
    if sha256(candidate) != expected:
        return None, f"BLOCKED: {name} executable SHA-256 does not match the pinned tool"
    return candidate.resolve(), None


class Runner:
    def __init__(self, output: Path):
        self.output = output
        self.records: list[dict[str, object]] = []

    def command(self, name: str, arguments: list[object], *, cwd: Path = ROOT,
                environment: dict[str, str] | None = None,
                timeout: int = 360) -> tuple[dict[str, object], str]:
        log = self.output / f"{name}.log"
        log.parent.mkdir(parents=True, exist_ok=True)
        started = time.monotonic()
        try:
            with log.open("wb") as stream:
                process = subprocess.run(
                    list(map(str, arguments)), cwd=cwd,
                    env=dict(os.environ, **(environment or {})),
                    stdout=stream, stderr=subprocess.STDOUT, timeout=timeout)
            code = process.returncode
        except subprocess.TimeoutExpired:
            code = 124
        except OSError as error:
            log.write_text(f"{type(error).__name__}: required executable unavailable\n")
            code = 127
        text = log.read_text(errors="replace")
        display: list[str] = []
        for index, value in enumerate(map(str, arguments)):
            path = Path(value)
            if index == 0 and path.is_absolute():
                display.append(path.name)
            elif path.is_absolute():
                display.append(relative(path))
            else:
                display.append(value)
        record: dict[str, object] = {
            "name": name,
            "status": "PASS" if code == 0 else "FAIL",
            "exit_code": code,
            "command": display,
            "log": relative(log),
            "log_sha256": sha256(log),
            "elapsed_seconds": round(time.monotonic() - started, 3),
        }
        self.records.append(record)
        return record, text

    def write_report(self, value: dict[str, object]) -> dict[str, object]:
        (self.output / "report.json").write_text(
            json.dumps(value, indent=2, ensure_ascii=False) + "\n")
        return value


def strip_lean_comments(source: str) -> str:
    source = re.sub(r"/-.*?-/", "", source, flags=re.S)
    return re.sub(r"--[^\n]*", "", source)


def parse_axiom_names(text: str) -> set[str]:
    return set(re.findall(r"'(R7(?:\.[^']+)*)'", text))


def verify_lean(output: Path) -> dict[str, object]:
    runner = Runner(output)
    lean, error = verification_tool("lean")
    expected_theorems = set(PROPERTIES["lean"]["property_theorems"])
    expected_witnesses = set(PROPERTIES["lean"]["witnesses"])
    base: dict[str, object] = {
        "theorems_expected": len(expected_theorems),
        "theorems_verified": 0,
        "witnesses_expected": len(expected_witnesses),
        "witnesses_verified": 0,
        "negative_claims_expected": PROPERTIES["lean"]["negative_claims"],
        "negative_claims_rejected": 0,
    }
    if error:
        return runner.write_report(dict(base, status="BLOCKED", reason=error))
    assert lean is not None
    lake = lean.parent / "lake"
    if (not lake.is_file() or
            sha256(lake) != LOCK["lake_binary_sha256"]):
        return runner.write_report(dict(
            base, status="BLOCKED",
            reason="BLOCKED: Lake is missing or does not match the pinned Lean distribution"))

    all_sources = "\n".join(
        path.read_text(errors="replace")
        for path in (ROOT / "lean/Proofs").glob("*.lean*"))
    forbidden = re.search(
        r"\b(sorry|admit|axiom|unsafe|native_decide)\b",
        strip_lean_comments(all_sources))
    if forbidden:
        return runner.write_report(dict(
            base, status="FAIL",
            reason=f"forbidden Lean construct: {forbidden.group(1)}"))

    project = output / "project"
    shutil.copytree(ROOT / "lean", project,
                    ignore=shutil.ignore_patterns(".lake", "*.olean",
                                                  "lake-manifest.json"))
    environment = {
        "PATH": str(lean.parent) + os.pathsep + os.environ.get("PATH", ""),
        "LEAN_PATH": str(project / "Proofs"),
    }
    build, _ = runner.command("lake-build", [lake, "build"], cwd=project,
                              environment=environment)
    proofs = project / "Proofs"
    compile_steps = [
        ("lean-r6-dependency", "RevocationEndToEnd.lean",
         "RevocationEndToEnd.olean"),
        ("lean-r7-model", "RevocationEndToEndR7.lean",
         "RevocationEndToEndR7.olean"),
        ("lean-r7-rc-output-model", "RcOutputCoverageR7.lean",
         "RcOutputCoverageR7.olean"),
    ]
    for name, source, object_name in compile_steps:
        runner.command(name, [lean, "-o", object_name, source], cwd=proofs,
                       environment=environment)

    core_audit, core_text = runner.command(
        "lean-r7-axiom-audit", [lean, "Audit.lean"], cwd=proofs,
        environment=environment)
    output_audit, output_text = runner.command(
        "lean-r7-rc-output-axiom-audit",
        [lean, "RcOutputCoverageAudit.lean"], cwd=proofs,
        environment=environment)
    audit_text = core_text + "\n" + output_text
    observed_names = parse_axiom_names(audit_text)
    exact_names = observed_names == expected_theorems | expected_witnesses
    forbidden_axioms = [name for name in ("sorryAx", "Classical.choice")
                        if name in audit_text]
    observed_axioms = sorted(set(re.findall(
        r"\b(?:propext|Quot\.sound)\b", audit_text)))
    allowed_axioms = set(PROPERTIES["lean"]["allowed_standard_axioms"])
    unknown_axiom_lines = [
        line for line in audit_text.splitlines()
        if "depends on axioms:" in line and any(
            token not in allowed_axioms
            for token in re.findall(r"[A-Za-z][A-Za-z0-9_.]*", line.split("[", 1)[-1]))
    ]
    audit_ok = (core_audit["exit_code"] == 0 and
                output_audit["exit_code"] == 0 and exact_names and
                not forbidden_axioms and not unknown_axiom_lines)

    shutil.copyfile(proofs / "Negative.lean.txt", proofs / "Negative.lean")
    negative, negative_text = runner.command(
        "lean-r7-negative-controls", [lean, "Negative.lean"], cwd=proofs,
        environment=environment)
    rejected = negative_text.count("tactic 'decide' proved that the proposition")
    negative_ok = (negative["exit_code"] not in (0, 124, 127) and
                   rejected == PROPERTIES["lean"]["negative_claims"])
    negative["status"] = "PASS" if negative_ok else "FAIL"
    negative["expected_failure"] = True

    compile_ok = (build["status"] == "PASS" and all(
        item["status"] == "PASS" for item in runner.records
        if item["name"] in {step[0] for step in compile_steps}))
    if compile_ok and audit_ok:
        base["theorems_verified"] = len(expected_theorems)
        base["witnesses_verified"] = len(expected_witnesses)
    base["negative_claims_rejected"] = rejected
    status = "PASS" if compile_ok and audit_ok and negative_ok else "FAIL"
    return runner.write_report(dict(
        base, status=status,
        observed_declarations=sorted(observed_names),
        exact_declaration_set=exact_names,
        observed_standard_axioms=observed_axioms,
        dependency_declarations_not_counted=PROPERTIES["lean"][
            "dependency_declarations_not_counted"],
        checks=runner.records,
        scope=("Kernel-checked model properties only; no whole-program "
               "Lean-to-C++ refinement is established.")))


def extract_contract_labels(path: Path) -> set[str]:
    return set(re.findall(
        r'__ESBMC_assert\([^;]+?"([^"]+)"\)', path.read_text(), re.S))


def verify_cpp(output: Path) -> dict[str, object]:
    runner = Runner(output)
    esbmc, error = verification_tool("esbmc")
    groups = PROPERTIES["cpp"]["groups"]
    expected_labels = {label for group in groups for label in group["labels"]}
    base: dict[str, object] = {
        "contracts_expected": len(expected_labels),
        "contracts_verified": 0,
        "word_models": PROPERTIES["cpp"]["word_models"],
        "direct_rc_output_contracts_not_exported":
            PROPERTIES["cpp"]["direct_rc_output_contracts_not_exported"],
    }
    if error:
        return runner.write_report(dict(base, status="BLOCKED", reason=error))
    assert esbmc is not None

    source_sets_ok = True
    coverage: dict[str, list[int]] = {label: [] for label in expected_labels}
    for group in groups:
        harness = ROOT / group["harness"]
        actual = extract_contract_labels(harness)
        expected = set(group["labels"])
        if actual != expected:
            source_sets_ok = False
        for word in PROPERTIES["cpp"]["word_models"]:
            command: list[object] = [
                esbmc, group["harness"], *group["extra_sources"],
                "-I", "cpp/include", "-D__STDC_HOSTED__=0",
                "-DATOMIC_INT_LOCK_FREE=2", "--std", "c++17",
                f"--{word}", "--unwind", "260", "--timeout", "180",
                "--memlimit", "4g", "--multi-property",
            ]
            record, text = runner.command(
                f"esbmc-{group['name']}-{word}", command, timeout=360)
            successful = (record["exit_code"] == 0 and
                          "VERIFICATION SUCCESSFUL" in text)
            missing = sorted(label for label in expected if not any(
                "PASSED" in line and line.rstrip().endswith(label)
                for line in text.splitlines()))
            record["status"] = "PASS" if successful and not missing else "FAIL"
            record["named_contracts_expected"] = len(expected)
            record["named_contracts_missing"] = missing
            if record["status"] == "PASS":
                for label in expected:
                    coverage[label].append(word)

    expected_words = set(PROPERTIES["cpp"]["word_models"])
    verified = sum(set(words) == expected_words for words in coverage.values())
    base["contracts_verified"] = verified

    # Controlled negative mutation in an isolated output directory. Disabling
    # the request bit must be detected by the unchanged runtime harness.
    mutant = output / "mutant-include"
    shutil.copytree(ROOT / "cpp/include", mutant)
    publication = mutant / "SecureLRSPublication.h"
    source = publication.read_text()
    old = "state_.fetch_or(2U);"
    new = "state_.fetch_or(0U);"
    mutation_precondition = source.count(old) == 1
    if mutation_precondition:
        publication.write_text(source.replace(old, new))
        mutant_include = relative(mutant)
        record, text = runner.command(
            "esbmc-negative-disabled-request",
            [esbmc, "cpp/harness/runtime_persistence.cpp", "-I",
             mutant_include, "-D__STDC_HOSTED__=0",
             "-DATOMIC_INT_LOCK_FREE=2", "--std", "c++17", "--64",
             "--unwind", "260", "--timeout", "180", "--memlimit", "4g",
             "--multi-property"], timeout=360)
        mutation_detected = (record["exit_code"] not in (0, 124, 127) and
                             "VERIFICATION FAILED" in text and
                             "FAILED" in text)
        record["status"] = "PASS" if mutation_detected else "FAIL"
        record["expected_failure"] = True
    else:
        mutation_detected = False

    status = "PASS" if (source_sets_ok and verified == len(expected_labels) and
                         mutation_detected and
                         all(item["status"] == "PASS"
                             for item in runner.records)) else "FAIL"
    return runner.write_report(dict(
        base, status=status, exact_contract_source_sets=source_sets_ok,
        negative_mutation_detected=mutation_detected,
        coverage={key: sorted(value) for key, value in sorted(coverage.items())},
        checks=runner.records,
        scope=("Local bounded source contracts under explicit atomic and "
               "environment assumptions; not a whole-firmware or binary proof.")))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", nargs="?", default="all",
                        choices=("all", "lean", "cpp", "integrity"))
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()

    seal = integrity()
    print(f"INTEGRITY: {seal['status']}", flush=True)
    if args.mode == "integrity":
        print(json.dumps(seal, indent=2, ensure_ascii=False))
        return 0 if seal["status"] == "PASS" else 1
    if seal["status"] != "PASS":
        print(json.dumps(seal, indent=2, ensure_ascii=False))
        return 1

    default_name = datetime.datetime.now(datetime.timezone.utc).strftime(
        "%Y%m%dT%H%M%S.%fZ")
    output = (args.output or ROOT / "results/runs" / default_name).resolve()
    runs = (ROOT / "results/runs").resolve()
    if not output.is_relative_to(runs):
        raise SystemExit("Output must be a new directory below results/runs/")
    output.mkdir(parents=True, exist_ok=False)

    summary: dict[str, object] = {
        "campaign": PROPERTIES["campaign"],
        "source_commit": PROPERTIES["source_commit"],
        "integrity": seal,
        "historical_verdict": PROPERTIES["historical_verdict"],
        "global_firmware_qualification": "NOT_ESTABLISHED",
    }
    if args.mode in ("all", "lean"):
        phase = output / "lean"
        phase.mkdir()
        summary["lean"] = verify_lean(phase)
    if args.mode in ("all", "cpp"):
        phase = output / "cpp"
        phase.mkdir()
        summary["cpp"] = verify_cpp(phase)

    if "lean" in summary:
        result = summary["lean"]
        assert isinstance(result, dict)
        print(f"LEAN THEOREMS: {result['theorems_verified']}/"
              f"{result['theorems_expected']} VERIFIED; {result['status']}")
        print(f"LEAN WITNESSES: {result['witnesses_verified']}/"
              f"{result['witnesses_expected']} VERIFIED; {result['status']}")
        print(f"LEAN NEGATIVE CLAIMS: {result['negative_claims_rejected']}/"
              f"{result['negative_claims_expected']} REJECTED")
    if "cpp" in summary:
        result = summary["cpp"]
        assert isinstance(result, dict)
        print(f"CPP CONTRACTS: {result['contracts_verified']}/"
              f"{result['contracts_expected']} VERIFIED (32-bit and 64-bit); "
              f"{result['status']}")
        print("DIRECT RC-OUTPUT C++ CONTRACTS: NOT PUBLICLY REPRODUCED "
              f"({result['direct_rc_output_contracts_not_exported']})")

    summary["integrity_after"] = integrity()
    statuses = [value["status"] for value in summary.values()
                if isinstance(value, dict) and "status" in value]
    summary["status"] = ("FAIL" if "FAIL" in statuses else
                         "BLOCKED" if "BLOCKED" in statuses else "PASS")
    (output / "summary.json").write_text(
        json.dumps(summary, indent=2, ensure_ascii=False) + "\n")
    print(f"FINAL INTEGRITY: {summary['integrity_after']['status']}")
    print("GLOBAL FIRMWARE QUALIFICATION: NOT ESTABLISHED")
    print(f"REPORT: {relative(output / 'summary.json')}")
    return {"PASS": 0, "FAIL": 1, "BLOCKED": 2}[summary["status"]]


if __name__ == "__main__":
    raise SystemExit(main())

