<!-- SPDX-License-Identifier: Apache-2.0 -->

# Scientific results

[Home](../../README.md) · [Français](../fr/results.md) · [Українська](../uk/results.md) · [SEC-REVOKE](matrix.md)

## When does revocation become effective?

Accepting a valid request prevents new publications. A publication already holding ownership may finish. In the [final model](../../final/models/RevocationEndToEndR7.lean), `softwareRevocationEffective` requires quiescent publication, retired outputs, committed storage and denied session authorization. Channel data must be invalid, serial and PWM notifications clear and PWM failsafe invoked. Invocation does not establish a physical position.

The theorem `effective_state_is_a_safety_invariant` preserves this property and the software handoff count over every finite suffix of model events. The external restoration considered in SW-03 lies outside that event sequence.

## SW-12 · Production bodies

The campaign traces descriptor calls to target archives, file callbacks and the 52-byte readback. Only absence confirmed by `ENOENT` yields `Missing`. A failed read yields `ReadFailed`. Commitment requires synchronization, close and matching valid readback of both mirrors. Failure blocks admission for the current boot. Erasing volatile secrets does not establish revocation.

At integration `16ac136`, the campaign reports 14 successful storage and remount scenarios, 4 recovery tests and 5 R7 tests. Software remount returns `Revoked`. Four clean builds each contain the 28 expected calls. The 15 bodies, 11 wrappers, 20 selected SDK objects and 162 conditional properties belong to earlier studies. The counts describe different checks. Public replay does not rebuild those images.

## SW-13 · What the counts measure

- **1/15**. Strict equality requires that for every event in a family and every concrete state, including unreachable ones, the implementation produce exactly the final state of a single official edge. Only `releasePublication` has that historical proof. This does not imply fourteen failures on real executions.
- **12/12**. Each historical witness has an explanation or validated correction within its stated domain. The result stays local to those cases.
- **CLOSED**. The refinement criterion covers mapped production transitions from related states, including errors and concurrency. An admissible call can correspond to several official events or to a silent step preserving observations. Closure draws on composition and source correspondence. [Method details](methods.md).

The first eight cases cover publication start, channel commit, the three notifications, Serial1 and PWM handoffs and authenticated management. The remaining four distinguish Serial0 consumption without handoff, persistence, final cleanup and reboot. In particular, a boot prefix may deny admission and request withdrawal without acknowledging it. The complete reboot event includes the required acknowledgements. Physical consumption by a peripheral lies outside C++ bodies.

Partial cleanup illustrates the distinction. If a driver refuses withdrawal, code may already have cleared a queue. The call returns false, admission remains closed and `Retired` remains false. Internal cleanup can repeat without changing these observations. An attempt in which all required drivers and then the barrier succeed rejoins the official state. Later success remains an assumption.

After transport loss and authenticated readmission into generation 8, consuming a generation 7 Serial1 notification delivers nothing. The next valid notification yields one handoff. Readmission of a revoked pairing remains denied. These composition results are reported from `fabfdaf`.

## Two demonstrated limits

[SW-03 and SW-10](remaining.md) explain why maintaining a safe state and exhibiting a successful execution guarantee neither resistance to every restoration nor an upper time bound. The [replay](reproduction.md) covers the corresponding ten final declarations.
