-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import RevocationEndToEndR7

/-!
Focused model for SW-14.  `OutputPath` enumerates the RC-derived software
handoffs supported by the ESP32 / ESP32-S3 SX127x receiver source.  It models
the additional generation check introduced at the last serial dispatch and at
the servo notification consumer.  Peripheral completion is intentionally not
represented: it remains outside the software publication boundary.
-/

namespace R7.RcOutputCoverage

inductive OutputPath where
  | serial0Crsf
  | serial0Sbus
  | serial0Sumd
  | serial0Mavlink
  | serial0Displayport
  | serial1Crsf
  | serial1Sbus
  | serial1Sumd
  | serial1Displayport
  | servoPwm
  | servoDuty
  | servoDigital
  | servoDshot
  | servoDshot3d
  deriving DecidableEq, Repr

def allPaths : List OutputPath := [
  .serial0Crsf, .serial0Sbus, .serial0Sumd, .serial0Mavlink,
  .serial0Displayport, .serial1Crsf, .serial1Sbus, .serial1Sumd,
  .serial1Displayport, .servoPwm, .servoDuty, .servoDigital,
  .servoDshot, .servoDshot3d
]

structure Command where
  session : Nat
  generation : Nat
  path : OutputPath
  deriving DecidableEq, Repr

structure State where
  session : Nat
  generation : Nat
  authorized : Bool
  revocationEffective : Bool
  softwareHandoffs : Nat
  deriving DecidableEq, Repr

def canPublish (command : Command) (state : State) : Bool :=
  state.authorized && !state.revocationEffective &&
  command.session == state.session &&
  command.generation != 0 && command.generation == state.generation

def publish (command : Command) (state : State) : State :=
  if canPublish command state then
    { state with softwareHandoffs := state.softwareHandoffs + 1 }
  else state

def makeRevocationEffective (state : State) : State :=
  { state with authorized := false, revocationEffective := true }

inductive Event where
  | publish (command : Command)
  | revokeEffective
  deriving DecidableEq, Repr

def step : Event → State → State
  | .publish command, state => publish command state
  | .revokeEffective, state => makeRevocationEffective state

def run : List Event → State → State
  | [], state => state
  | event :: rest, state => run rest (step event state)

theorem path_enumeration_complete (path : OutputPath) : path ∈ allPaths := by
  cases path <;> simp [allPaths]

theorem stale_generation_stutters (state : State) (command : Command)
    (h : command.generation ≠ state.generation) :
    publish command state = state := by
  simp [publish, canPublish, h]

theorem zero_generation_stutters (state : State) (command : Command)
    (h : command.generation = 0) :
    publish command state = state := by
  simp [publish, canPublish, h]

theorem wrong_session_stutters (state : State) (command : Command)
    (h : command.session ≠ state.session) :
    publish command state = state := by
  simp [publish, canPublish, h]

theorem effective_denies_every_path (state : State) (command : Command)
    (h : state.revocationEffective = true) :
    publish command state = state := by
  simp [publish, canPublish, h]

theorem effective_is_sticky (state : State) (event : Event)
    (h : state.revocationEffective = true) :
    (step event state).revocationEffective = true := by
  cases event <;> simp_all [step, publish, canPublish,
                            makeRevocationEffective] <;> split <;> simp_all

theorem no_handoff_after_effective_trace (state : State)
    (events : List Event) (h : state.revocationEffective = true) :
    (run events state).softwareHandoffs = state.softwareHandoffs := by
  induction events generalizing state with
  | nil => rfl
  | cons event rest ih =>
      simp only [run]
      rw [ih (step event state) (effective_is_sticky state event h)]
      cases event with
      | publish command => simp [step, effective_denies_every_path state command h]
      | revokeEffective => simp [step, makeRevocationEffective]

theorem current_authorized_command_handoffs_once
    (state : State) (command : Command)
    (hAuthorized : state.authorized = true)
    (hNotEffective : state.revocationEffective = false)
    (hSession : command.session = state.session)
    (hGeneration : command.generation = state.generation)
    (hNonzero : command.generation ≠ 0) :
    (publish command state).softwareHandoffs = state.softwareHandoffs + 1 := by
  have hStateNonzero : state.generation ≠ 0 := by
    intro hZero
    exact hNonzero (hGeneration.trans hZero)
  simp [publish, canPublish, hAuthorized, hNotEffective, hSession,
        hGeneration, hNonzero, hStateNonzero]

/-!
Focused refinement interface.  `CppGate` names the values read by the actual
serial wrapper and servo consumer.  The ESBMC contracts independently verify
that the extracted C++ dispatches exactly under these Boolean predicates.  The
session-binding hypothesis is explicit because C++ carries it through the
generation stamp rather than a second session identifier at the output API.
-/

structure CppGate where
  publicationOwned : Bool
  runtimeAuthorized : Bool
  linked : Bool
  modelMatch : Bool
  teamraceMatch : Bool
  currentSession : Nat
  currentGeneration : Nat
  command : Command
  deriving DecidableEq, Repr

def cppSerialDispatch (gate : CppGate) : Bool :=
  gate.publicationOwned && gate.runtimeAuthorized &&
  gate.command.generation != 0 &&
  gate.command.generation == gate.currentGeneration

def cppServoDispatch (gate : CppGate) : Bool :=
  cppSerialDispatch gate && gate.linked && gate.modelMatch && gate.teamraceMatch

def serialAbstraction (gate : CppGate) : State := {
  session := gate.currentSession
  generation := gate.currentGeneration
  authorized := gate.publicationOwned && gate.runtimeAuthorized
  revocationEffective := false
  softwareHandoffs := 0
}

def servoAbstraction (gate : CppGate) : State := {
  session := gate.currentSession
  generation := gate.currentGeneration
  authorized := gate.publicationOwned && gate.runtimeAuthorized &&
    gate.linked && gate.modelMatch && gate.teamraceMatch
  revocationEffective := false
  softwareHandoffs := 0
}

theorem serial_gate_refines_abstract_acceptance (gate : CppGate)
    (hSession : gate.command.session = gate.currentSession) :
    cppSerialDispatch gate = canPublish gate.command (serialAbstraction gate) := by
  simp [cppSerialDispatch, canPublish, serialAbstraction, hSession,
        Bool.and_assoc, Bool.and_left_comm, Bool.and_comm]

theorem servo_gate_refines_abstract_acceptance (gate : CppGate)
    (hSession : gate.command.session = gate.currentSession) :
    cppServoDispatch gate = canPublish gate.command (servoAbstraction gate) := by
  simp [cppServoDispatch, cppSerialDispatch, canPublish, servoAbstraction,
        hSession, Bool.and_assoc, Bool.and_left_comm, Bool.and_comm]

theorem denied_runtime_blocks_concrete_serial (gate : CppGate)
    (hDenied : gate.runtimeAuthorized = false) :
    cppSerialDispatch gate = false := by
  simp [cppSerialDispatch, hDenied]

theorem denied_runtime_blocks_concrete_servo (gate : CppGate)
    (hDenied : gate.runtimeAuthorized = false) :
    cppServoDispatch gate = false := by
  simp [cppServoDispatch, cppSerialDispatch, hDenied]

end R7.RcOutputCoverage
