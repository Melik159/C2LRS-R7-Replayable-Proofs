<!-- SPDX-License-Identifier: Apache-2.0 -->

# Remaining obligations and impossibility results

[Home](../../README.md) · [Français](../fr/remaining.md) · [Українська](../uk/remaining.md) · [SEC-REVOKE](matrix.md)

Both verdicts retain the original assumptions. [SW03SW10FinalVerdictsR7](../../final/models/SW03SW10FinalVerdictsR7.lean) contains the definitions and ten theorems.

## SW-03 · OPEN · Resistance to restoration

**Positive guarantee.** When the committed record is retained, the complete model reboot reconstructs refusal. [Residual guarantees](../../final/models/ResidualGuaranteesR7.lean) extend this result to every finite software suffix.

**Counterexample.** The external relation `AllowedCoherentRestoration` admits a pair whose first state has committed persistence and whose second state is `R7.initial`. The witness uses `hardwarePendingWitness`. Rebooting the second state gives `sessionAuthorized = true`. One such pair refutes `GlobalSoftwareAntiRollback`. The model admits coherent restoration. It establishes neither a physical restoration procedure nor reachability of the witness through software events alone.

Two consistent mirrors and their integrity checks cannot distinguish newer history if all local state rolls back. Closure depends on a trusted monotonic reference outside both copies, authenticated boot and version policy, and qualification of physical storage. These conditions remain external.

## SW-10 · PARTIAL · Bounded progress

| Proposition | Result and quantification |
|---|---|
| Safety | For every effective state and finite suffix, effectiveness persists and the handoff count stays constant. |
| Possibility | From the example RX acceptance state, a successful three-event trace exists. The owner releases publication, withdrawal succeeds, then storage commits. |
| Universal eventual progress | Refuted. Losing all 16 attempts followed by idle time, or accepting a request without scheduling RX service again, leaves the state ineffective at every index. |
| Universal bound | Refuted. Permanent driver refusal or persistent storage failure also rules out a bound on attempts. |

`UniversalEventualProgress` conjoins two necessary consequences on witness trajectories. The [progress model](../../final/models/UniversalProgressImpossibilityR7.lean) defines four necessary bound conditions over steps or attempts. Refuting a necessary condition suffices. These propositions do not quantify directly over a physical clock. Three events do not imply three milliseconds.

Bounds on delivery, loop recurrence, interrupts, driver execution and storage commitment or recovery remain unestablished. Unbounded fairness cannot supply a deadline. The time to reach failsafe after link loss is a separate question.
