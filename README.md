<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS · Protecting radio commands

[English](README.md) · [Français](README.fr.md) · [Українська](README.uk.md)

**Should a receiver act on a valid command it has already received?** A frame recorded yesterday can still be intact. The receiver needs to know who sent it, whether it belongs to the current session and whether it has already been used.

C2LRS is firmware designed to protect commands on consumer digital radio control links. Existing equipment may be reusable after checking the board and profile. This repository provides proofs and software experiments you can reproduce.

**Authentication** checks origin, **integrity** detects changes and **replay protection** rejects repeats. **Confidentiality** would hide the content. **Availability** would keep the service running. C2LRS claims neither radio confidentiality nor resistance to jamming.

[Two versions](docs/en/presentation.md) are studied. The R7 campaign covers the ExpressLRS integration. The standalone firmware has its own command paths. [Read their guarantees separately](docs/en/version-differences.md).

## Which threats?

The [threat model](docs/en/threat-model.md) considers a **radio** adversary who listens, delays or injects packets without initially knowing the key, a **software** adversary who exploits defects and a **physical** adversary who can restore memory or compromise a key. Coverage is partial.

## What protections exist?

The two devices establish a session using a shared secret. The receiver checks the authentication tag and counter before deciding whether to release a command. R7 adds a path to revoke the pairing. [Inventory of eleven feature families](docs/en/features.md).

## What has been proved?

| Question | Result and boundary |
|---|---|
| [Replay](auth-replay/README.md) | For a fixed session, key and direction, the model accepts each full counter at most once. The origin proof assumes, among other things, that a third party cannot forge a valid tag. |
| [R7 revocation](docs/en/results.md) | When the receiver accepts a request it blocks new commands. A publication in progress may finish. Once revocation takes effect the model rules out further command handoffs to the software driver. |

[Guarantees and assumptions](docs/en/security-guarantees.md) · [Threats and evidence matrix](docs/en/traceability-matrix.md)

## How should I read the evidence?

Lean checks mathematical reasoning. ESBMC, a bounded program verifier, checks parts of the C++ code. The [three public experiments](docs/en/formal-verification.md) are separate.

The [revocation campaign](docs/en/matrix.md) closed **13 of 15 software obligations** for four research configurations only. This assessment includes internal work. It does not measure overall security.

## Where are the limits?

Restoring old state can restore authorization. If every message is lost, revocation may never take effect. The proofs do not certify the cryptography, hardware or physical effects. [Limits and counterexamples](docs/en/limitations.md).

## Verify it yourself

On Linux x86-64, start at the root of a clean clone, check the [prerequisites and expected results](docs/en/reproduction.md), then run these commands.

```bash
python3 scripts/install_tools.py
./scripts/check_integrity.sh
./auth-replay/replay.sh
./scripts/verify.sh
./final/replay.sh
```

[Scientific methods](docs/en/methods.md) · [History](docs/en/changelog.md) · [Release](docs/en/release.md) · [Provenance](final/provenance.csv)

[R7 assumptions](docs/en/limits.md) · [Remaining obligations](docs/en/remaining.md) · [First export](https://github.com/Melik159/C2LRS-R7-Replayable-Proofs/tree/4ac04fcee057b7a7dd86b521c52db933c2055ecb)

Mélik Lemariey · C2Spectrum · [Apache-2.0](LICENSE) · [NOTICE](NOTICE) · [Licensing](docs/LICENSING.md)
