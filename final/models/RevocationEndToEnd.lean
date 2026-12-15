-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import Std.Tactic

namespace R6

inductive Publication where
  | open | owned | draining | quiesced
  deriving DecidableEq, Repr

inductive OutputRetirement where
  | live | requested | retired
  deriving DecidableEq, Repr

structure State where
  publication : Publication
  output : OutputRetirement
  sessionAuthorized : Bool
  channelValid : Bool
  serialPending : Bool
  pwmFailsafeInvoked : Bool
  sessionCleaned : Bool
  softwareHandoffs : Nat
  hardwarePending : Bool
  physicalEffects : Nat
  deriving DecidableEq, Repr

inductive Event where
  | beginPublication
  | commitChannel
  | enqueueSerial
  | handoffToPeripheral
  | requestRevocation
  | releasePublication
  | retireSoftwareOutputs
  | cleanupSession
  | peripheralConsumes
  deriving DecidableEq, Repr

def publicationRequest : Publication → Publication
  | .open => .quiesced
  | .owned => .draining
  | .draining => .draining
  | .quiesced => .quiesced

def publicationRelease : Publication → Publication
  | .owned => .open
  | .draining => .quiesced
  | gate => gate

def outputRequest : OutputRetirement → OutputRetirement
  | .live => .requested
  | .requested => .requested
  | .retired => .retired

def ownerActive (gate : Publication) : Bool :=
  gate == .owned || gate == .draining

-- This is deliberately a software boundary.  A peripheral transfer already
-- accepted by UART/RMT/PWM is represented by hardwarePending and is not part of
-- the predicate.
def softwareRevocationEffective (s : State) : Prop :=
  s.publication = .quiesced ∧
  s.output = .retired ∧
  s.sessionAuthorized = false ∧
  s.channelValid = false ∧
  s.serialPending = false ∧
  s.pwmFailsafeInvoked = true

instance softwareRevocationEffectiveDecidable (s : State) :
    Decidable (softwareRevocationEffective s) := by
  unfold softwareRevocationEffective
  infer_instance

def step (event : Event) (s : State) : State :=
  match event with
  | .beginPublication =>
      if s.publication == .open && s.sessionAuthorized then
        { s with publication := .owned }
      else s
  | .commitChannel =>
      if ownerActive s.publication && s.sessionAuthorized then
        { s with channelValid := true }
      else s
  | .enqueueSerial =>
      if ownerActive s.publication && s.sessionAuthorized then
        { s with serialPending := true }
      else s
  | .handoffToPeripheral =>
      if ownerActive s.publication && s.serialPending then
        { s with serialPending := false, hardwarePending := true,
                 softwareHandoffs := s.softwareHandoffs + 1 }
      else s
  | .requestRevocation =>
      { s with publication := publicationRequest s.publication,
               output := outputRequest s.output,
               sessionAuthorized := false }
  | .releasePublication =>
      { s with publication := publicationRelease s.publication }
  | .retireSoftwareOutputs =>
      if s.publication == .quiesced && s.output == .requested then
        { s with output := .retired, channelValid := false,
                 serialPending := false, pwmFailsafeInvoked := true }
      else s
  | .cleanupSession =>
      if softwareRevocationEffective s then
        { s with sessionCleaned := true }
      else s
  | .peripheralConsumes =>
      if s.hardwarePending then
        { s with hardwarePending := false,
                 physicalEffects := s.physicalEffects + 1 }
      else s

def run : List Event → State → State
  | [], s => s
  | event :: rest, s => run rest (step event s)

def initial : State := {
  publication := .open
  output := .live
  sessionAuthorized := true
  channelValid := false
  serialPending := false
  pwmFailsafeInvoked := false
  sessionCleaned := false
  softwareHandoffs := 0
  hardwarePending := false
  physicalEffects := 0
}

theorem request_closes_new_publication (s : State) :
    (step .requestRevocation s).publication ≠ .open := by
  cases h : s.publication <;> simp [step, publicationRequest, h]

theorem request_denies_session (s : State) :
    (step .requestRevocation s).sessionAuthorized = false := by
  rfl

theorem owned_request_waits_for_release (s : State)
    (h : s.publication = .owned) :
    (step .requestRevocation s).publication = .draining ∧
    (step .releasePublication (step .requestRevocation s)).publication =
      .quiesced := by
  simp [step, publicationRequest, publicationRelease, h]

theorem retirement_establishes_software_effective (s : State)
    (hGate : s.publication = .quiesced)
    (hOutput : s.output = .requested)
    (hDenied : s.sessionAuthorized = false) :
    softwareRevocationEffective (step .retireSoftwareOutputs s) := by
  simp [step, softwareRevocationEffective, hGate, hOutput, hDenied]

theorem software_effective_is_sticky (s : State) (event : Event)
    (h : softwareRevocationEffective s) :
    softwareRevocationEffective (step event s) := by
  rcases h with ⟨hGate, hOutput, hAuthorized, hChannel, hSerial, hPwm⟩
  cases event <;>
    simp_all [step, softwareRevocationEffective, ownerActive,
              publicationRequest, publicationRelease, outputRequest] <;>
    split <;> simp_all [softwareRevocationEffective]

theorem no_software_handoff_after_effective (s : State) (event : Event)
    (h : softwareRevocationEffective s) :
    (step event s).softwareHandoffs = s.softwareHandoffs := by
  rcases h with ⟨hGate, hOutput, hAuthorized, hChannel, hSerial, hPwm⟩
  cases event <;>
    simp_all [step, ownerActive, publicationRequest, publicationRelease,
              outputRequest, softwareRevocationEffective] <;>
    split <;> simp_all [softwareRevocationEffective]

theorem no_software_handoff_after_effective_trace (s : State)
    (events : List Event) (h : softwareRevocationEffective s) :
    (run events s).softwareHandoffs = s.softwareHandoffs := by
  induction events generalizing s with
  | nil => rfl
  | cons event rest ih =>
      simp only [run]
      rw [ih (step event s) (software_effective_is_sticky s event h)]
      exact no_software_handoff_after_effective s event h

theorem cleanup_cannot_overtake_retirement (s : State)
    (hNotClean : s.sessionCleaned = false) :
    (step .cleanupSession s).sessionCleaned = true →
      softwareRevocationEffective s := by
  by_cases h : softwareRevocationEffective s
  · exact fun _ => h
  · simp [step, h, hNotClean]

-- Progress is conditional on two explicit scheduling obligations: an admitted
-- owner returns (releasePublication), and the receiver task then executes the
-- finite retirement action.
theorem scheduled_release_and_retirement_complete (s : State)
    (hLive : s.output = .live) :
    softwareRevocationEffective
      (step .retireSoftwareOutputs
        (step .releasePublication (step .requestRevocation s))) := by
  cases hGate : s.publication <;>
    simp [step, publicationRequest, publicationRelease, outputRequest,
          softwareRevocationEffective, hGate, hLive]

theorem honest_publication_witness :
    (step .beginPublication initial).publication = .owned := by
  decide

theorem draining_witness :
    (step .requestRevocation (step .beginPublication initial)).publication =
      .draining := by
  decide

theorem retirement_witness :
    softwareRevocationEffective
      (step .retireSoftwareOutputs
        (step .releasePublication
          (step .requestRevocation (step .beginPublication initial)))) := by
  decide

-- Honest boundary witness: software revocation may be complete while a byte or
-- waveform accepted by a peripheral is still pending.  R6 does not turn this
-- fact into a software proof of physical cancellation.
def hardwarePendingWitness : State := { initial with
  publication := .quiesced
  output := .retired
  sessionAuthorized := false
  channelValid := false
  serialPending := false
  pwmFailsafeInvoked := true
  hardwarePending := true
}

theorem hardware_pending_witness_is_software_effective :
    softwareRevocationEffective hardwarePendingWitness ∧
    hardwarePendingWitness.hardwarePending = true := by
  decide

end R6
