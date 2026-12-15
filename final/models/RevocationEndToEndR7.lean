-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import RevocationEndToEnd

/-!
R7 extends the R6 revocation transition system.  It deliberately retains the
R6 publication states and transition functions, then adds the facts that R6
left abstract: an authenticated identity-scoped management event, persistent
revocation, two serial software boundaries, a PWM/RMT software notification,
explicit retirement failures and reboot.

`hardwarePending` remains outside `softwareRevocationEffective`.  This model
therefore cannot be read as a proof that an octet or waveform already accepted
by a peripheral is physically cancelled.
-/

namespace R7

abbrev Publication := R6.Publication
abbrev OutputRetirement := R6.OutputRetirement

structure Identity where
  pairId : Nat
  keyId : Nat
  keyEpoch : Nat
  provisionSequence : Nat
  deriving DecidableEq, Repr

structure ManagementEvent where
  target : Identity
  counter : Nat
  authenticated : Bool
  authorized : Bool
  deriving DecidableEq, Repr

inductive Persistence where
  | clear
  | pending
  | committed
  | failed
  | blockedAtBoot
  deriving DecidableEq, Repr

inductive PersistResult where
  | commit
  | fail
  deriving DecidableEq, Repr

structure State where
  identity : Identity
  expectedManagementCounter : Nat
  publication : Publication
  output : OutputRetirement
  persistence : Persistence
  configured : Bool
  sessionAuthorized : Bool
  channelValid : Bool
  serial0Pending : Bool
  serial1Pending : Bool
  pwmPending : Bool
  pwmFailsafeInvoked : Bool
  sessionCleaned : Bool
  softwareHandoffs : Nat
  hardwarePending : Bool
  physicalEffects : Nat
  deriving DecidableEq, Repr

inductive Event where
  | beginPublication
  | commitChannel
  | enqueueSerial0
  | enqueueSerial1
  | enqueuePwm
  | handoffSerial0
  | consumeSerial0Notification
  | handoffSerial1
  | handoffPwm
  | transportLoss
  | sessionFailure
  | sessionAdmission (authenticated : Bool)
  | management (request : ManagementEvent)
  | releasePublication
  | retireOutputs (serial0Ok serial1Ok pwmOk : Bool)
  | persist (result : PersistResult)
  | cleanupSession
  | bootRefusal
  | reboot
  | peripheralConsumes
  deriving DecidableEq, Repr

def ownerActive (gate : Publication) : Bool := R6.ownerActive gate

def managementCounterAccepted (expected counter : Nat) : Bool :=
  expected ≤ counter && counter < expected + 32 && counter < 4294967295

def validManagement (request : ManagementEvent) (s : State) : Bool :=
  request.authenticated && request.authorized && s.configured &&
  s.sessionAuthorized && s.persistence == .clear &&
  decide (request.target = s.identity) &&
  managementCounterAccepted s.expectedManagementCounter request.counter

def softwareRevocationEffective (s : State) : Prop :=
  s.publication = .quiesced ∧
  s.output = .retired ∧
  s.persistence = .committed ∧
  s.sessionAuthorized = false ∧
  s.channelValid = false ∧
  s.serial0Pending = false ∧
  s.serial1Pending = false ∧
  s.pwmPending = false ∧
  s.pwmFailsafeInvoked = true

instance softwareRevocationEffectiveDecidable (s : State) :
    Decidable (softwareRevocationEffective s) := by
  unfold softwareRevocationEffective
  infer_instance

def failClosed (s : State) : Prop :=
  s.configured = false ∧ s.sessionAuthorized = false

instance failClosedDecidable (s : State) : Decidable (failClosed s) := by
  unfold failClosed
  infer_instance

/- A new command session may be exposed only in the ordinary, non-revoked
   operating state.  `authenticated` is evidence supplied by the production
   handshake; it is deliberately an event argument, not inferred here. -/
def ordinarySessionState : Publication → OutputRetirement → Persistence → Bool
  | .open, .live, .clear => true
  | _, _, _ => false

def sessionAdmissionAllowed (authenticated : Bool) (s : State) : Bool :=
  authenticated && s.configured &&
    ordinarySessionState s.publication s.output s.persistence

def step (event : Event) (s : State) : State :=
  match event with
  | .beginPublication =>
      if s.publication == .open && s.configured && s.sessionAuthorized then
        { s with publication := .owned }
      else s
  | .commitChannel =>
      if ownerActive s.publication && s.configured && s.sessionAuthorized then
        { s with channelValid := true }
      else s
  | .enqueueSerial0 =>
      if ownerActive s.publication && s.sessionAuthorized then
        { s with serial0Pending := true }
      else s
  | .enqueueSerial1 =>
      if ownerActive s.publication && s.sessionAuthorized then
        { s with serial1Pending := true }
      else s
  | .enqueuePwm =>
      if ownerActive s.publication && s.sessionAuthorized then
        { s with pwmPending := true }
      else s
  | .handoffSerial0 =>
      if ownerActive s.publication && s.sessionAuthorized &&
          s.serial0Pending then
        { s with serial0Pending := false, hardwarePending := true,
                 softwareHandoffs := s.softwareHandoffs + 1 }
      else s
  | .consumeSerial0Notification =>
      if ownerActive s.publication && s.sessionAuthorized &&
          s.serial0Pending then
        { s with serial0Pending := false }
      else s
  | .handoffSerial1 =>
      if ownerActive s.publication && s.serial1Pending then
        { s with serial1Pending := false, hardwarePending := true,
                 softwareHandoffs := s.softwareHandoffs + 1 }
      else s
  | .handoffPwm =>
      if ownerActive s.publication && s.pwmPending then
        { s with pwmPending := false, hardwarePending := true,
                 softwareHandoffs := s.softwareHandoffs + 1 }
      else s
  | .transportLoss =>
      -- Link loss invalidates admission but is not pairing revocation: the
      -- credential, persistence state, outputs and queued driver work remain.
      { s with sessionAuthorized := false }
  | .sessionFailure =>
      -- RNG, generation-reservation or session-reset failure invokes
      -- `disableRuntime`: configuration and admission both fail closed.
      { s with configured := false, sessionAuthorized := false }
  | .sessionAdmission authenticated =>
      -- This is the finite authenticated-handshake macro edge.  Failed or
      -- revoked admission remains closed and changes no other observation.
      { s with sessionAuthorized := sessionAdmissionAllowed authenticated s }
  | .management request =>
      if validManagement request s then
        { s with publication := R6.publicationRequest s.publication,
                 output := R6.outputRequest s.output,
                 persistence := .pending,
                 sessionAuthorized := false,
                 expectedManagementCounter :=
                   request.counter + 1 }
      else s
  | .releasePublication =>
      { s with publication := R6.publicationRelease s.publication }
  | .retireOutputs serial0Ok serial1Ok pwmOk =>
      if s.publication == .quiesced && s.output == .requested &&
          serial0Ok && serial1Ok && pwmOk then
        { s with output := .retired, channelValid := false,
                 serial0Pending := false, serial1Pending := false,
                 pwmPending := false, pwmFailsafeInvoked := true }
      else s
  | .persist result =>
      if s.persistence == .pending then
        match result with
        | .commit => { s with persistence := .committed }
        | .fail => { s with persistence := .failed,
                            configured := false,
                            sessionAuthorized := false }
      else s
  | .cleanupSession =>
      if softwareRevocationEffective s then
        { s with sessionCleaned := true, configured := false }
      else s
  | .bootRefusal =>
      if s.persistence == .committed || s.persistence == .blockedAtBoot then
        { s with publication := .quiesced,
                 output := R6.outputRequest s.output,
                 configured := false, sessionAuthorized := false,
                 channelValid := false, serial0Pending := false,
                 serial1Pending := false, pwmPending := false,
                 sessionCleaned := true }
      else s
  | .reboot =>
      if s.persistence == .committed then
        { s with publication := .quiesced, output := .retired,
                 configured := false, sessionAuthorized := false,
                 channelValid := false, serial0Pending := false,
                 serial1Pending := false, pwmPending := false,
                 pwmFailsafeInvoked := true, sessionCleaned := true }
      else if s.persistence == .blockedAtBoot then
        { s with publication := .quiesced, configured := false,
                 sessionAuthorized := false, channelValid := false,
                 serial0Pending := false, serial1Pending := false,
                 pwmPending := false }
      else if s.persistence == .failed then
        -- `failed` is a RAM observation. If no slot was committed, a later
        -- boot cannot reconstruct it without an external monotonic anchor.
        -- Model the conservative counterexample rather than assuming that a
        -- volatile write error became durable.
        { s with publication := .open, output := .live,
                 persistence := .clear, configured := true,
                 sessionAuthorized := true, channelValid := false,
                 serial0Pending := false, serial1Pending := false,
                 pwmPending := false, pwmFailsafeInvoked := false,
                 sessionCleaned := false }
      else s
  | .peripheralConsumes =>
      if s.hardwarePending then
        { s with hardwarePending := false,
                 physicalEffects := s.physicalEffects + 1 }
      else s

def run : List Event → State → State
  | [], s => s
  | event :: rest, s => run rest (step event s)

def identity0 : Identity := {
  pairId := 17
  keyId := 23
  keyEpoch := 29
  provisionSequence := 31
}

def initial : State := {
  identity := identity0
  expectedManagementCounter := 7
  publication := .open
  output := .live
  persistence := .clear
  configured := true
  sessionAuthorized := true
  channelValid := false
  serial0Pending := false
  serial1Pending := false
  pwmPending := false
  pwmFailsafeInvoked := false
  sessionCleaned := false
  softwareHandoffs := 0
  hardwarePending := false
  physicalEffects := 0
}

def honestRequest : ManagementEvent := {
  target := identity0
  counter := 7
  authenticated := true
  authorized := true
}

theorem invalid_management_stutters (s : State) (request : ManagementEvent)
    (h : validManagement request s = false) :
    step (.management request) s = s := by
  simp [step, h]

theorem transport_loss_only_closes_admission (s : State) :
    step .transportLoss s = { s with sessionAuthorized := false } := by
  rfl

theorem session_failure_disables_and_closes (s : State) :
    (step .sessionFailure s).configured = false ∧
    (step .sessionFailure s).sessionAuthorized = false := by
  simp [step]

theorem session_admission_preserves_non_session_observations
    (s : State) (authenticated : Bool) :
    (step (.sessionAdmission authenticated) s).identity = s.identity ∧
    (step (.sessionAdmission authenticated) s).publication = s.publication ∧
    (step (.sessionAdmission authenticated) s).output = s.output ∧
    (step (.sessionAdmission authenticated) s).persistence = s.persistence ∧
    (step (.sessionAdmission authenticated) s).serial0Pending = s.serial0Pending ∧
    (step (.sessionAdmission authenticated) s).serial1Pending = s.serial1Pending ∧
    (step (.sessionAdmission authenticated) s).pwmPending = s.pwmPending ∧
    (step (.sessionAdmission authenticated) s).softwareHandoffs =
      s.softwareHandoffs := by
  simp [step]

theorem unauthenticated_admission_stays_closed (s : State) :
    (step (.sessionAdmission false) s).sessionAuthorized = false := by
  rfl

theorem revoked_pairing_cannot_be_readmitted (s : State)
    (hPersistence : s.persistence ≠ .clear) :
    (step (.sessionAdmission true) s).sessionAuthorized = false := by
  cases hValue : s.persistence <;>
    simp_all [step, sessionAdmissionAllowed, ordinarySessionState]

theorem effective_pairing_cannot_be_readmitted (s : State)
    (hEffective : softwareRevocationEffective s) :
    (step (.sessionAdmission true) s).sessionAuthorized = false := by
  rcases hEffective with
    ⟨_, _, hPersistence, _, _, _, _, _, _⟩
  simp [step, sessionAdmissionAllowed, ordinarySessionState, hPersistence]

theorem valid_management_denies_and_requests
    (s : State) (request : ManagementEvent)
    (h : validManagement request s = true) :
    (step (.management request) s).sessionAuthorized = false ∧
    (step (.management request) s).output = R6.outputRequest s.output ∧
    (step (.management request) s).persistence = .pending := by
  simp [step, h]

theorem wrong_identity_cannot_request
    (s : State) (request : ManagementEvent)
    (h : request.target ≠ s.identity) :
    step (.management request) s = s := by
  apply invalid_management_stutters
  simp [validManagement, h]

theorem replayed_counter_cannot_request
    (s : State) (request : ManagementEvent)
    (h : request.counter < s.expectedManagementCounter) :
    step (.management request) s = s := by
  apply invalid_management_stutters
  simp [validManagement, managementCounterAccepted, Nat.not_le.mpr h]

theorem maximum_counter_cannot_request
    (s : State) (request : ManagementEvent)
    (h : request.counter = 4294967295) :
    step (.management request) s = s := by
  apply invalid_management_stutters
  simp [validManagement, managementCounterAccepted, h]

theorem out_of_window_counter_cannot_request
    (s : State) (request : ManagementEvent)
    (h : s.expectedManagementCounter + 32 ≤ request.counter) :
    step (.management request) s = s := by
  apply invalid_management_stutters
  simp [validManagement, managementCounterAccepted, Nat.not_lt.mpr h]

theorem owned_valid_request_drains (s : State) (request : ManagementEvent)
    (hValid : validManagement request s = true)
    (hOwned : s.publication = .owned) :
    (step (.management request) s).publication = .draining ∧
    (step .releasePublication (step (.management request) s)).publication =
      .quiesced := by
  simp [step, hValid, R6.publicationRequest, R6.publicationRelease, hOwned]

theorem failed_output_ack_cannot_retire (s : State)
    (hGate : s.publication = .quiesced)
    (hOutput : s.output = .requested)
    (hPersistence : s.persistence = .pending) :
    ¬ softwareRevocationEffective (step (.retireOutputs true false true) s) := by
  simp [step, softwareRevocationEffective, hGate, hOutput, hPersistence]

theorem persistence_failure_is_fail_closed_not_effective (s : State)
    (hPending : s.persistence = .pending) :
    failClosed (step (.persist .fail) s) ∧
    ¬ softwareRevocationEffective (step (.persist .fail) s) := by
  simp [step, failClosed, softwareRevocationEffective, hPending]

theorem committed_reboot_refuses_admission (s : State)
    (hCommitted : s.persistence = .committed) :
    failClosed (step .reboot s) ∧
    (step .beginPublication (step .reboot s)).publication = .quiesced := by
  simp [step, failClosed, hCommitted]

/- `bootRefusal` is the observable prefix implemented by
   `runtimeInitialize`: admission is refused and retirement is requested, but
   no driver acknowledgement is invented.  `reboot` remains the completed
   macro-transition used by the established residual theorems. -/
theorem committed_boot_prefix_refuses_and_requests (s : State)
    (hCommitted : s.persistence = .committed) :
    failClosed (step .bootRefusal s) ∧
    (step .bootRefusal s).publication = .quiesced ∧
    (step .bootRefusal s).output = R6.outputRequest s.output := by
  simp [step, failClosed, hCommitted]

theorem boot_prefix_does_not_invent_retirement (s : State)
    (hCommitted : s.persistence = .committed)
    (hLive : s.output = .live) :
    (step .bootRefusal s).output = .requested := by
  simp [step, hCommitted, hLive, R6.outputRequest]

theorem boot_prefix_preserves_already_effective (s : State)
    (hEffective : softwareRevocationEffective s) :
    softwareRevocationEffective (step .bootRefusal s) := by
  rcases hEffective with
    ⟨hGate, hOutput, hPersistence, hAuthorized, hChannel,
     hSerial0, hSerial1, hPwm, hFailsafe⟩
  simp [step, softwareRevocationEffective, hGate, hOutput, hPersistence,
        hAuthorized, hChannel, hSerial0, hSerial1, hPwm, hFailsafe,
        R6.outputRequest]

def failedPersistenceWitness : State := { initial with
  publication := .quiesced
  output := .retired
  persistence := .failed
  configured := false
  sessionAuthorized := false
  channelValid := false
  serial0Pending := false
  serial1Pending := false
  pwmPending := false
  pwmFailsafeInvoked := true
}

theorem failed_persistence_reboot_is_not_durable :
    (step .reboot failedPersistenceWitness).sessionAuthorized = true := by
  decide

theorem effective_is_sticky (s : State) (event : Event)
    (h : softwareRevocationEffective s) :
    softwareRevocationEffective (step event s) := by
  rcases h with
    ⟨hGate, hOutput, hPersistence, hAuthorized, hChannel,
     hSerial0, hSerial1, hPwm, hFailsafe⟩
  cases event <;>
    simp_all [step, softwareRevocationEffective, validManagement,
              sessionAdmissionAllowed, ordinarySessionState,
              ownerActive, R6.publicationRequest, R6.publicationRelease,
              R6.outputRequest] <;>
    (try split) <;> simp_all [softwareRevocationEffective]

theorem no_software_handoff_after_effective (s : State) (event : Event)
    (h : softwareRevocationEffective s) :
    (step event s).softwareHandoffs = s.softwareHandoffs := by
  rcases h with
    ⟨hGate, hOutput, hPersistence, hAuthorized, hChannel,
     hSerial0, hSerial1, hPwm, hFailsafe⟩
  cases event <;>
    simp_all [step, softwareRevocationEffective, validManagement,
              sessionAdmissionAllowed, ordinarySessionState,
              ownerActive, R6.publicationRequest, R6.publicationRelease,
              R6.outputRequest] <;>
    (try split) <;> simp_all [softwareRevocationEffective]

theorem no_software_handoff_after_effective_trace (s : State)
    (events : List Event) (h : softwareRevocationEffective s) :
    (run events s).softwareHandoffs = s.softwareHandoffs := by
  induction events generalizing s with
  | nil => rfl
  | cons event rest ih =>
      simp only [run]
      rw [ih (step event s) (effective_is_sticky s event h)]
      exact no_software_handoff_after_effective s event h

theorem cleanup_cannot_overtake_effective (s : State)
    (hNotClean : s.sessionCleaned = false) :
    (step .cleanupSession s).sessionCleaned = true →
      softwareRevocationEffective s := by
  by_cases h : softwareRevocationEffective s
  · exact fun _ => h
  · simp [step, h, hNotClean]

theorem scheduled_release_retirement_and_commit (s : State)
    (request : ManagementEvent)
    (hValid : validManagement request s = true)
    (hLive : s.output = .live) :
    softwareRevocationEffective
      (run [.management request, .releasePublication,
            .retireOutputs true true true, .persist .commit] s) := by
  cases hGate : s.publication <;>
    simp [run, step, hValid, hLive, hGate,
          softwareRevocationEffective, R6.publicationRequest,
          R6.publicationRelease, R6.outputRequest]

theorem honest_end_to_end_witness :
    softwareRevocationEffective
      (run [.beginPublication, .management honestRequest,
            .releasePublication, .retireOutputs true true true,
            .persist .commit] initial) := by
  decide

def hardwarePendingWitness : State := { initial with
  publication := .quiesced
  output := .retired
  persistence := .committed
  configured := false
  sessionAuthorized := false
  channelValid := false
  serial0Pending := false
  serial1Pending := false
  pwmPending := false
  pwmFailsafeInvoked := true
  hardwarePending := true
}

theorem hardware_pending_witness_is_software_effective :
    softwareRevocationEffective hardwarePendingWitness ∧
    hardwarePendingWitness.hardwarePending = true := by
  decide

end R7
