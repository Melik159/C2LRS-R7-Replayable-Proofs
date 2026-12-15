-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import UniversalProgressImpossibilityR7

/-!
Final focused classification for SW-03 and SW-10.

No production transition or requirement is changed.  The definitions below
only name the already-admitted coherent-storage restoration and distinguish a
safety invariant, existence of one finite successful schedule, universal
eventual progress, and universal bounded progress.
-/

namespace R7FinalVerdicts

def AllowedCoherentRestoration (before after : R7.State) : Prop :=
  before.persistence = .committed ∧ after = R7.initial

def GlobalSoftwareAntiRollback : Prop :=
  ∀ before after, AllowedCoherentRestoration before after →
    R7.softwareRevocationEffective (R7.step .reboot after)

theorem retained_committed_record_reconstructs_safe_state
    (state : R7.State) (hCommitted : state.persistence = .committed) :
    R7.softwareRevocationEffective (R7.step .reboot state) := by
  exact R7Residual.committed_reboot_reconstructs_software_effective
    state hCommitted

theorem coherent_restoration_is_admitted :
    AllowedCoherentRestoration R7.hardwarePendingWitness R7.initial := by
  unfold AllowedCoherentRestoration
  decide

theorem restored_clear_state_reboots_authorized :
    (R7.step .reboot R7.initial).sessionAuthorized = true := by
  decide

theorem global_software_anti_rollback_is_not_satisfied :
    ¬ GlobalSoftwareAntiRollback := by
  intro hRollback
  have hEffective := hRollback R7.hardwarePendingWitness R7.initial
    coherent_restoration_is_admitted
  have hNotEffective : ¬ R7.softwareRevocationEffective R7.initial := by
    decide
  exact hNotEffective (by simpa [R7.step] using hEffective)

def EventuallyEffective (trajectory : Nat → R7.State) : Prop :=
  ∃ index, R7.softwareRevocationEffective (trajectory index)

def allLossTrajectory (ticks : Nat) : R7.State :=
  (R7ProgressImpossibility.allLossThenIdle ticks).receiver

def acceptedUnscheduledTrajectory (ticks : Nat) : R7.State :=
  (R7ProgressImpossibility.acceptedButUnscheduled ticks).receiver

def UniversalEventualProgress : Prop :=
  EventuallyEffective allLossTrajectory ∧
  EventuallyEffective acceptedUnscheduledTrajectory

theorem all_loss_execution_never_eventually_effective
    (ticks : Nat) :
    ¬ R7.softwareRevocationEffective (allLossTrajectory ticks) := by
  simpa [allLossTrajectory, R7ProgressImpossibility.allLossThenIdle] using
    R7Progress.no_bound_without_rf_delivery ticks

theorem unscheduled_execution_never_eventually_effective
    (ticks : Nat) :
    ¬ R7.softwareRevocationEffective
      (acceptedUnscheduledTrajectory ticks) := by
  simpa [acceptedUnscheduledTrajectory,
    R7ProgressImpossibility.acceptedButUnscheduled] using
    R7Progress.no_bound_without_receiver_scheduling ticks

theorem universal_eventual_progress_is_not_satisfied :
    ¬ UniversalEventualProgress := by
  rintro ⟨⟨index, hEffective⟩, _⟩
  exact all_loss_execution_never_eventually_effective index hEffective

theorem successful_schedule_has_finite_completion :
    ∃ events : List R7.Event,
      events.length = 3 ∧
      R7.softwareRevocationEffective
        (R7.run events R7Progress.acceptedAtReceiver) := by
  exact ⟨R7Residual.postAcceptanceCompletionTrace,
    R7Residual.post_acceptance_completion_has_three_events,
    R7Residual.post_acceptance_three_event_completion⟩

theorem effective_state_is_a_safety_invariant
    (state : R7.State) (events : List R7.Event)
    (hEffective : R7.softwareRevocationEffective state) :
    R7.softwareRevocationEffective (R7.run events state) ∧
    (R7.run events state).softwareHandoffs = state.softwareHandoffs := by
  exact ⟨R7Residual.effective_is_sticky_over_every_finite_suffix
      state events hEffective,
    R7.no_software_handoff_after_effective_trace state events hEffective⟩

theorem universal_temporally_bounded_progress_is_not_satisfied :
    ¬ R7ProgressImpossibility.UniversalRequestToEffectiveBound := by
  exact R7ProgressImpossibility.universal_request_to_effective_bound_is_impossible

end R7FinalVerdicts
