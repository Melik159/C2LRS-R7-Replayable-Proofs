-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import RevocationEndToEndR7

/-!
Focused SW-10 model.  It does not change the R7 request or effective-state
definitions.  It adds only the finite transmitter budget and explicit idle
ticks needed to ask whether a wall-clock-independent progress bound follows
from the existing transition system.

The positive result reuses R7's four-event conditional completion theorem.
The negative results retain admissible executions in which all sixteen RF
attempts are lost, the receiver task is not scheduled, or a required driver
keeps rejecting retirement.  Those executions are sufficient to refute an
unconditional request-to-effective bound in the current design.
-/

namespace R7Progress

def transmitterFrameBudget : Nat := 16

structure TransportState where
  framesRemaining : Nat
  receiver : R7.State
  ticks : Nat
  deriving DecidableEq, Repr

inductive Tick where
  | transmit (delivered : Bool)
  | idle
  deriving DecidableEq, Repr

def initial : TransportState := {
  framesRemaining := transmitterFrameBudget
  receiver := R7.initial
  ticks := 0
}

def step (event : Tick) (s : TransportState) : TransportState :=
  match event with
  | .idle => { s with ticks := s.ticks + 1 }
  | .transmit delivered =>
      if s.framesRemaining = 0 then
        { s with ticks := s.ticks + 1 }
      else
        { s with
          framesRemaining := s.framesRemaining - 1
          receiver := if delivered then
            R7.step (.management R7.honestRequest) s.receiver
          else s.receiver
          ticks := s.ticks + 1 }

def run : List Tick -> TransportState -> TransportState
  | [], s => s
  | event :: rest, s => run rest (step event s)

def idleFor : Nat -> TransportState -> TransportState
  | 0, s => s
  | n + 1, s => idleFor n (step .idle s)

def retryFailedDriver : Nat -> R7.State -> R7.State
  | 0, s => s
  | n + 1, s => retryFailedDriver n
      (R7.step (.retireOutputs true false true) s)

def allLost : List Tick :=
  List.replicate transmitterFrameBudget (.transmit false)

def exhaustedWithoutDelivery : TransportState := run allLost initial

def acceptedAtReceiver : R7.State :=
  R7.step (.management R7.honestRequest) R7.initial

def requestedTransport : TransportState := {
  framesRemaining := 0
  receiver := acceptedAtReceiver
  ticks := 0
}

theorem transmitter_budget_is_sixteen : transmitterFrameBudget = 16 := by
  rfl

theorem sixteen_losses_exhaust_queue_without_receiver_request :
    exhaustedWithoutDelivery.framesRemaining = 0 /\
    exhaustedWithoutDelivery.receiver = R7.initial := by
  decide

theorem initial_is_not_effectively_revoked :
    not (R7.softwareRevocationEffective R7.initial) := by
  decide

theorem idle_preserves_receiver (n : Nat) (s : TransportState) :
    (idleFor n s).receiver = s.receiver := by
  induction n generalizing s with
  | zero => rfl
  | succ n ih =>
      simp [idleFor, step, ih]

theorem no_bound_without_rf_delivery (additionalTicks : Nat) :
    not (R7.softwareRevocationEffective
      (idleFor additionalTicks exhaustedWithoutDelivery).receiver) := by
  rw [idle_preserves_receiver]
  have h := sixteen_losses_exhaust_queue_without_receiver_request
  rw [h.2]
  exact initial_is_not_effectively_revoked

theorem accepted_request_is_not_yet_effective :
    not (R7.softwareRevocationEffective acceptedAtReceiver) := by
  decide

theorem no_bound_without_receiver_scheduling (additionalTicks : Nat) :
    not (R7.softwareRevocationEffective
      (idleFor additionalTicks requestedTransport).receiver) := by
  rw [idle_preserves_receiver]
  exact accepted_request_is_not_yet_effective

theorem one_required_driver_failure_stutters :
    R7.step (.retireOutputs true false true) acceptedAtReceiver =
      acceptedAtReceiver := by
  decide

theorem repeated_required_driver_failure_stutters (attempts : Nat) :
    retryFailedDriver attempts acceptedAtReceiver = acceptedAtReceiver := by
  induction attempts with
  | zero => rfl
  | succ attempts ih =>
      simp [retryFailedDriver, one_required_driver_failure_stutters, ih]

theorem no_bound_while_required_driver_keeps_failing (attempts : Nat) :
    not (R7.softwareRevocationEffective
      (retryFailedDriver attempts acceptedAtReceiver)) := by
  rw [repeated_required_driver_failure_stutters]
  exact accepted_request_is_not_yet_effective

def conditionalCompletionTrace : List R7.Event :=
  [.management R7.honestRequest, .releasePublication,
   .retireOutputs true true true, .persist .commit]

theorem conditional_completion_trace_has_four_events :
    conditionalCompletionTrace.length = 4 := by
  decide

theorem conditional_four_event_completion :
    R7.softwareRevocationEffective
      (R7.run conditionalCompletionTrace R7.initial) := by
  exact R7.scheduled_release_retirement_and_commit
    R7.initial R7.honestRequest (by decide) (by decide)

end R7Progress
