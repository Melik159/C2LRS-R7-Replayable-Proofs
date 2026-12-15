<!-- SPDX-License-Identifier: Apache-2.0 -->

# Guarantee traceability matrix

[Home](../../README.md) · [English](../en/traceability-matrix.md) · [Français](../fr/matrice-de-tracabilite.md) · [Українська](../uk/traceability-matrix.md)

The [original formulations](../science/requirements.csv) come from registers T3 and T4. Their global verdicts agree on all eight rows. T4 explicitly covers secret erasure and ties revocation to effectiveness. Column two preserves historical verdicts. The results column adds scoped observations. Hardware remains `NOT_RUN` in T4. [Versions and references](version-differences.md).

**Versions** · P denotes public fragments, H and R historical and final R7, A standalone firmware. V3 and V3.1 are documented in the [inventory](features.md). SEC identifies security requirements and SW software obligations.

**[Replays](formal-verification.md)** · P1 authentication and replay, P2 historical revocation, P3 final declarations. I denotes internal evidence. Public commands cover only the specified elements. Test observations are labelled as such.

| Threat | Security objective | Feature | Version | Assumptions | Proved or tested result | Limits | Evidence | Reproducibility |
|---|---|---|---|---|---|---|---|---|
| Injection | **SEC-AUTH** · Authenticate admitted packets · `PARTIAL` | Keyed tag | P | Faithful log, `SenderSound`, `NoFreshForgery` | Matching prior send under assumptions | BLAKE2s security unproved | [`authenticated_once_per_counter`](../../auth-replay/proofs/AuthReplay.lean), B01–B10 | P1 |
| Unauthorized command | **SEC-AUTHZ** · Publish only authorized commands · `CONDITIONAL` | Publication gate | H / R / A | Atomic operations, consistent session state | H denies new acquisition after a request. A rechecks permission in host tests. | No proof for all standalone consumers | [R7R01, R7R04](../CLAIMS_TO_EVIDENCE.csv), E1–E2 | P2 + I |
| Old exchange | **SEC-FRESH** · Require fresh session evidence · `PARTIAL` | Challenges and confirmations | V3 / A | Trusted randomness and generation state | Stale exchanges rejected in tests, deferred reservation observed | Real age and full proof open | D3, D6, E2 | I |
| Duplicates, reordering | **SEC-REPLAY** · Reject consumed counters · `PARTIAL` | Window and advance | P / A | Continuous trace, fixed key, session and direction | Strictly increasing accepted counters in P. Immediate duplicate rejected. | Late byte replay conditional. Reboot excluded. | [`no_counter_twice`](../../auth-replay/proofs/AuthReplay.lean), C01–C08, E2 | P1 + I |
| Exposed or invalid key | **SEC-KEYS** · Load, isolate and wipe secrets · `PARTIAL` | Storage, directional derivation | V3 / A / P | Trusted provisioning and storage | Local key selection checked. Load refusal tested. | Physical extraction resistance and full erasure unverified | [B01–B10](../../auth-replay/README.md), D5, E2 | P1 + I |
| Reuse after failure | **SEC-GEN** · Reserve increasing generations · `CONDITIONAL` | Two copies and reservation | V3.1 / A | Recent state retained, trusted anchor against rollback | Reservation and recovery tested with simulated interruptions | Anchor adapter unselected in examined A path | D6, T4, E1 section 8, E2 | I |
| Tampering | **SEC-INTEGRITY** · Reject altered critical packets and records · `PARTIAL` | Tag and storage checksum | P / H / A | Same input and counter for the tag test | Changing only the tag causes rejection. A storage corruption case checked in H. | An unkeyed checksum cannot authenticate the writer | [`changed_tag_same_input_rejected`](../../auth-replay/proofs/AuthReplay.lean), [R7S01–04](../CLAIMS_TO_EVIDENCE.csv), E1 | P1 + P2 + I |
| Use after revocation | **SEC-REVOKE** · Prevent new software effects after effective revocation · `PARTIAL` | Denial, retirement and commit | H / R | Trusted management and effective state reached | Handoff count remains fixed in the model. 13/15 obligations closed in R. | SW-03 OPEN, SW-10 PARTIAL. [A](version-differences.md). | [R7R09](../CLAIMS_TO_EVIDENCE.csv), [SW-01–15](matrix.md), [Lean](../../final/expected.txt) | P2 + P3 + I |

`PARTIAL` records an established part and an outstanding goal. `CONDITIONAL` depends on explicit conditions. The [R7 matrix](matrix.md) details only SEC-REVOKE on four configurations. Its `CLOSED` statuses apply to the corresponding software criteria. No score combines these tables.

[Documents and hashes](../science/references.csv) · [Reproduction](reproduction.md)
