<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS R7 · Verifying revocation

[English](README.md) · [Français](README.fr.md) · [Українська](README.uk.md)

[Authentication and replay protection](auth-replay/README.md) · In a continuous session with a fixed key and direction, the model accepts each full counter at most once. This separate study includes 21 Lean theorems and lemmas and 18 C++ assertions per word size. Authentication depends on explicit cryptographic assumptions.

**13 of 15 SEC-REVOKE software obligations are closed.** This count covers pairing revocation on four ESP32 and ESP32-S3 TX/RX configurations with SX127x. It is neither a firmware security score nor an assessment of the standalone Heltec pair.

What can the receiver still publish after accepting a request? It blocks new command publications. The current owner may finish. Once revocation is effective, the model guarantees that the software handoff count never increases. Bytes already handed to a peripheral can still be emitted.

| Finding | What a reader can check |
|---|---|
| **SW-12 CLOSED** · Production storage path | The campaign reports two synchronized, closed and reread copies. Rebuilds and SDK checks are documented campaign results. |
| **SW-13 CLOSED** · Admissible trace refinement | The campaign resolves 12/12 witnesses in their domains. Only one of fifteen strict equalities was proved. Full simulation and production harnesses remain outside this export. |
| **SW-03 OPEN** · Restoration | Lean shows why reboot refusal depends on retaining a committed record. |
| **SW-10 PARTIAL** · Bounded progress | Lean exhibits a successful run and admitted executions that defeat a universal guarantee. |

## Two separate experiments

With the Linux x86-64 Lean 4.19.0 distribution, the [focused replay](docs/en/reproduction.md) checks ten declarations on SW-03 and SW-10. Final model inputs are isolated from the historical corpus.

```bash
./scripts/check_integrity.sh
LEAN=/opt/lean-4.19.0-linux/bin/lean ./final/replay.sh
```

Adjust the path for your installation. The [first export](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb) remains available through `./scripts/verify.sh` with the pinned tools. It covers 25 R7 theorems, 3 witnesses, 5 false claims and 30 bounded C++ contracts. Neither replay recomputes the thirteen closure decisions.

## Reading guide

- [Scientific results](docs/en/results.md)
- [Methods](docs/en/methods.md)
- [Annotated matrix](docs/en/matrix.md)
- [Assumptions and limits](docs/en/limits.md)
- [Remaining obligations](docs/en/remaining.md)
- [Reproduction](docs/en/reproduction.md)
- [Changes since the first publication](docs/en/changelog.md)
- [Release notes](docs/en/release.md)

Frozen scientific reference `c21ef5eca982145a07d7a39334fa54f619b93111` · `c2lrs-r7-scientific-final-c21ef5e` (local research tag).

The [provenance index](final/provenance.csv) separates included files from internal references. Legacy guides directly under `docs/` and reference logs under `results/` describe the first edition. Both editions exclude hardware and RF qualification and semantic binary proof.

Mélik Lemariey · C2Spectrum · [Apache-2.0](LICENSE) · [Notices](NOTICE) · [First export licensing](docs/LICENSING.md)
