<!-- SPDX-License-Identifier: Apache-2.0 -->

# C2LRS · Data authentication and replay protection

[English](README.md) · [Français](README.fr.md) · [Українська](README.uk.md) · [Back to R7](../README.md)

Within one continuous session, for a fixed key and direction, the [Lean model](proofs/AuthReplay.lean) proves that accepted full counters strictly increase. It also rules out accepting an immediate duplicate. Excluding later acceptance of identical bytes requires an additional assumption about authentication tags. The [examples](proofs/Examples.lean) illustrate the difference using a synthetic function.

The origin theorem assumes a sound sender log and no fresh forgery. At index zero there is no earlier log entry, so those assumptions exclude acceptance on the first attempt. The cryptographic primitive is abstract. These checks cover individual data records. They do not qualify complete commands, session changes, reboots, hardware or a firmware binary. The R7 revocation count remains separate.

## Reproduce from the repository root

Use Linux x86-64, Python 3.10 or later, GNU core utilities, a C++ compiler, tar, unzip and zstd. The first command installs the [pinned tools](../scripts/TOOLCHAIN.json). The remaining steps run offline.

```bash
python3 scripts/install_tools.py
./scripts/check_integrity.sh
./auth-replay/replay.sh
```

| Check | Expected result |
|---|---|
| Lean 4.19.0 | 21 theorems and lemmas, 12 examples, 5 false claims rejected |
| ESBMC 8.6.0 | 8 decision checks and 10 checks of inputs to the tag computation, each in 32 and 64 bits |
| ESBMC negative controls | Both false claims rejected in 64 bits |

The [extractor](checks/extract.py) verifies the two public C++ source hashes before reading selected functions into temporary verification units. The [decision harness](checks/template.cpp) and [input tracer](checks/binding.cpp) use bounded checks. A separate experimental bidirectional harness raised a direction translation concern in ESBMC and is outside these 18 assertions.

[Replay summary](evidence/summary.txt) · [Axiom report](evidence/axioms.txt) · [Detailed scope in French](README.fr.md) · [Checksums](SHA256SUMS)
