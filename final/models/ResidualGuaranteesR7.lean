-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import BoundedProgressR7

/-!
EC2 residual guarantees for SW-03 and SW-10.

This file changes neither transition system nor closure criterion.  It derives
the strongest useful conditional guarantees already implied by the R7 model:
retained committed state reconstructs an effective software revocation at
reboot; a failed persistence attempt denies management for the current boot;
and, after receiver acceptance, three modeled service events suffice when all
existing success assumptions hold.  The unbounded RF, scheduling, driver and
rollback counterexamples remain valid and are not restated as positive claims.
-/

namespace R7Residual

def postAcceptanceCompletionTrace : List R7.Event :=
  [.releasePublication, .retireOutputs true true true, .persist .commit]

theorem committed_reboot_reconstructs_software_effective
    (s : R7.State) (hCommitted : s.persistence = .committed) :
    R7.softwareRevocationEffective (R7.step .reboot s) := by
  simp [R7.step, R7.softwareRevocationEffective, hCommitted]

theorem effective_is_sticky_over_every_finite_suffix
    (s : R7.State) (events : List R7.Event)
    (hEffective : R7.softwareRevocationEffective s) :
    R7.softwareRevocationEffective (R7.run events s) := by
  induction events generalizing s with
  | nil => exact hEffective
  | cons event rest ih =>
      simp only [R7.run]
      exact ih (R7.step event s) (R7.effective_is_sticky s event hEffective)

theorem committed_reboot_remains_effective_over_every_finite_suffix
    (s : R7.State) (events : List R7.Event)
    (hCommitted : s.persistence = .committed) :
    R7.softwareRevocationEffective (R7.run events (R7.step .reboot s)) := by
  exact effective_is_sticky_over_every_finite_suffix
    (R7.step .reboot s) events
    (committed_reboot_reconstructs_software_effective s hCommitted)

theorem committed_reboot_prevents_every_future_software_handoff
    (s : R7.State) (events : List R7.Event)
    (hCommitted : s.persistence = .committed) :
    (R7.run events (R7.step .reboot s)).softwareHandoffs =
      (R7.step .reboot s).softwareHandoffs := by
  exact R7.no_software_handoff_after_effective_trace
    (R7.step .reboot s) events
    (committed_reboot_reconstructs_software_effective s hCommitted)

theorem failed_persist_denies_management_for_current_boot
    (s : R7.State) (request : R7.ManagementEvent)
    (hPending : s.persistence = .pending) :
    R7.step (.management request) (R7.step (.persist .fail) s) =
      R7.step (.persist .fail) s := by
  apply R7.invalid_management_stutters
  simp [R7.validManagement, R7.step, hPending]

theorem first_delivered_attempt_reaches_receiver_request :
    (R7Progress.step (.transmit true) R7Progress.initial).receiver =
      R7Progress.acceptedAtReceiver := by
  decide

theorem first_delivered_attempt_consumes_one_of_sixteen_frames :
    (R7Progress.step (.transmit true) R7Progress.initial).framesRemaining = 15 := by
  decide

theorem post_acceptance_completion_has_three_events :
    postAcceptanceCompletionTrace.length = 3 := by
  decide

theorem post_acceptance_three_event_completion :
    R7.softwareRevocationEffective
      (R7.run postAcceptanceCompletionTrace R7Progress.acceptedAtReceiver) := by
  decide

theorem post_acceptance_completion_remains_effective
    (events : List R7.Event) :
    R7.softwareRevocationEffective
      (R7.run events
        (R7.run postAcceptanceCompletionTrace R7Progress.acceptedAtReceiver)) := by
  exact effective_is_sticky_over_every_finite_suffix
    (R7.run postAcceptanceCompletionTrace R7Progress.acceptedAtReceiver)
    events post_acceptance_three_event_completion

theorem post_acceptance_completion_prevents_future_software_handoff
    (events : List R7.Event) :
    (R7.run events
      (R7.run postAcceptanceCompletionTrace R7Progress.acceptedAtReceiver)).softwareHandoffs =
    (R7.run postAcceptanceCompletionTrace
      R7Progress.acceptedAtReceiver).softwareHandoffs := by
  exact R7.no_software_handoff_after_effective_trace
    (R7.run postAcceptanceCompletionTrace R7Progress.acceptedAtReceiver)
    events post_acceptance_three_event_completion

end R7Residual
