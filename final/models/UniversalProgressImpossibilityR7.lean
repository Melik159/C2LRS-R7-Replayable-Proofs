-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import ResidualGuaranteesR7

/-!
Quantified impossibility boundary for SW-10.

The existing model already contains concrete counterexamples for all-loss RF,
receiver-task starvation, and persistent driver refusal.  This file lifts
those witnesses to explicit universal-bound propositions and proves that each
proposition is false while the corresponding execution remains admissible.
It also makes the already-recorded persistence-success assumption explicit.

No transition, effective-state definition, threat assumption, or closure
criterion is changed.
-/

namespace R7ProgressImpossibility

def allLossThenIdle (ticks : Nat) : R7Progress.TransportState :=
  R7Progress.idleFor ticks R7Progress.exhaustedWithoutDelivery

def acceptedButUnscheduled (ticks : Nat) : R7Progress.TransportState :=
  R7Progress.idleFor ticks R7Progress.requestedTransport

def driverKeepsFailing (attempts : Nat) : R7.State :=
  R7Progress.retryFailedDriver attempts R7Progress.acceptedAtReceiver

def persistenceReady : R7.State :=
  R7.run [.management R7.honestRequest, .releasePublication,
    .retireOutputs true true true] R7.initial

def retryFailedPersistence : Nat → R7.State → R7.State
  | 0, state => state
  | attempts + 1, state => retryFailedPersistence attempts
      (R7.step (.persist .fail) state)

def persistenceKeepsFailing (attempts : Nat) : R7.State :=
  retryFailedPersistence (attempts + 1) persistenceReady

def UniversalLocalRequestBound : Prop :=
  ∃ bound, ∀ ticks, bound ≤ ticks →
    R7.softwareRevocationEffective (allLossThenIdle ticks).receiver

def UniversalAcceptedRequestBound : Prop :=
  ∃ bound, ∀ ticks, bound ≤ ticks →
    R7.softwareRevocationEffective (acceptedButUnscheduled ticks).receiver

def UniversalDriverCompletionBound : Prop :=
  ∃ bound, ∀ attempts, bound ≤ attempts →
    R7.softwareRevocationEffective (driverKeepsFailing attempts)

def UniversalPersistenceCompletionBound : Prop :=
  ∃ bound, ∀ attempts, bound ≤ attempts →
    R7.softwareRevocationEffective (persistenceKeepsFailing attempts)

def UniversalRequestToEffectiveBound : Prop :=
  UniversalLocalRequestBound ∧
  UniversalAcceptedRequestBound ∧
  UniversalDriverCompletionBound ∧
  UniversalPersistenceCompletionBound

theorem no_universal_local_request_bound :
    ¬ UniversalLocalRequestBound := by
  rintro ⟨bound, hBound⟩
  have hNo : ¬ R7.softwareRevocationEffective
      (allLossThenIdle bound).receiver := by
    simpa [allLossThenIdle] using
      R7Progress.no_bound_without_rf_delivery bound
  exact hNo (hBound bound (Nat.le_refl bound))

theorem no_universal_accepted_request_bound :
    ¬ UniversalAcceptedRequestBound := by
  rintro ⟨bound, hBound⟩
  have hNo : ¬ R7.softwareRevocationEffective
      (acceptedButUnscheduled bound).receiver := by
    simpa [acceptedButUnscheduled] using
      R7Progress.no_bound_without_receiver_scheduling bound
  exact hNo (hBound bound (Nat.le_refl bound))

theorem no_universal_driver_completion_bound :
    ¬ UniversalDriverCompletionBound := by
  rintro ⟨bound, hBound⟩
  have hNo : ¬ R7.softwareRevocationEffective
      (driverKeepsFailing bound) := by
    simpa [driverKeepsFailing] using
      R7Progress.no_bound_while_required_driver_keeps_failing bound
  exact hNo (hBound bound (Nat.le_refl bound))

theorem persistence_ready_is_pending :
    persistenceReady.persistence = .pending := by
  decide

theorem first_persistence_failure_is_not_effective :
    ¬ R7.softwareRevocationEffective
      (R7.step (.persist .fail) persistenceReady) := by
  decide

theorem persistence_failure_stutters (state : R7.State)
    (hFailed : state.persistence = .failed) :
    R7.step (.persist .fail) state = state := by
  simp [R7.step, hFailed]

theorem repeated_persistence_failure_stutters (attempts : Nat) :
    persistenceKeepsFailing attempts =
      R7.step (.persist .fail) persistenceReady := by
  induction attempts with
  | zero => rfl
  | succ attempts ih =>
      unfold persistenceKeepsFailing at ih ⊢
      simp only [retryFailedPersistence]
      rw [persistence_failure_stutters]
      · exact ih
      · simp [R7.step, persistence_ready_is_pending]

theorem no_bound_while_persistence_keeps_failing (attempts : Nat) :
    ¬ R7.softwareRevocationEffective (persistenceKeepsFailing attempts) := by
  rw [repeated_persistence_failure_stutters]
  exact first_persistence_failure_is_not_effective

theorem no_universal_persistence_completion_bound :
    ¬ UniversalPersistenceCompletionBound := by
  rintro ⟨bound, hBound⟩
  exact no_bound_while_persistence_keeps_failing bound
    (hBound bound (Nat.le_refl bound))

theorem universal_request_to_effective_bound_is_impossible :
    ¬ UniversalRequestToEffectiveBound := by
  intro hUniversal
  exact no_universal_local_request_bound hUniversal.1

theorem accepted_rx_three_successful_service_events_suffice :
    R7.softwareRevocationEffective
      (R7.run R7Residual.postAcceptanceCompletionTrace
        R7Progress.acceptedAtReceiver) := by
  exact R7Residual.post_acceptance_three_event_completion

end R7ProgressImpossibility
