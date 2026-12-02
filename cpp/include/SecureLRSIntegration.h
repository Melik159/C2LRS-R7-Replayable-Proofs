// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "SecureLRS.h"
#include "SecureLRSCredentialStore.h"
#include "SecureLRSSecurityPolicy.h"
#include "SecureLRSPublication.h"

#include <cstdint>

namespace securelrs {

enum class GenerationAllocationPolicy : uint8_t {
    AllowPersistentReservation = 0U,
    ReservedRangeOnly
};

class SessionGenerationAllocator {
public:
    SessionGenerationAllocator();
    void reset(SessionGenerationStore *store);
    GenerationReserveResult allocate(const PairCredentials &credentials,
                                     uint32_t &generation,
                                     GenerationAllocationPolicy policy =
                                         GenerationAllocationPolicy::
                                             AllowPersistentReservation);
    bool lastAllocationReservedBlock() const
    {
        return lastAllocationReservedBlock_;
    }

private:
    SessionGenerationStore *store_;
    uint32_t next_;
    uint32_t reservedHigh_;
    bool lastAllocationReservedBlock_;
};

struct RuntimeCounters {
    uint32_t accepted;
    uint32_t rejected;
    uint32_t controlAccepted;
    uint32_t replayRejected;
    uint32_t generationAllocations;
    uint32_t persistentReservations;
    uint32_t admissionResets;
    uint32_t sessionBurns;
    uint32_t controlProtectionRejected;
    uint32_t rngRejected;
    uint32_t deferredReservations;
    uint32_t serviceFailures;
    uint32_t revocationRequestsAccepted;
    uint32_t revocationRequestsRejected;
    uint32_t revocationPersistenceFailures;
};

enum class RevocationPersistenceStatus : uint8_t {
    NotRequired = 0U,
    Clear,
    Pending,
    Committed,
    Failed,
    BlockedAtBoot
};

enum class EntropyStatus : uint8_t {
    NotPrepared = 0U,
    Ready,
    UnsupportedPlatform,
    SeedFailed,
    Exhausted,
    TestOnly
};

// Call once at the very start of setup, BEFORE Wi-Fi/BT/ADC/I2S or radio
// callbacks. ESP32 seeds the SDK CTR-DRBG with the internal entropy source.
// ESP8285 is deliberately unsupported until an entropy provider is qualified.
bool runtimePrepareEntropy();
EntropyStatus runtimeEntropyStatus();

// Main-loop service, never ISR: quiesce callbacks to preserve availability.
// All non-atomic runtime state accesses have non-waiting ownership. A competing
// call fails closed without touching that state; it must be retried or dropped.
// Session mutations also own the publication gate. No spin/wait in callbacks.
bool runtimeServicePending();
bool runtimeService();

// Authenticated peer-management event or trusted local management event.
// Never call this directly for an unauthenticated radio command.
// Atomic sticky denial for this boot. Publication already owned may finish.
// The receiver task must then invalidate its project-owned RC buffers and
// pending notifications, apply its software failsafe path and call
// runtimeCompleteRevocationOutputs(). Only then does
// runtimeRevocationEffective() report completion and runtimeService() erase the
// Session. No wait or concurrent erasure occurs here. Revocation delivery,
// persistence across reboot and effects already accepted by a hardware
// UART/RMT/PWM peripheral remain external obligations.
bool runtimeRequestRevocation();
// Trusted local TX control-plane request.  This queues a bounded number of
// independently fresh, session-authenticated management packets; it does not
// create an unauthenticated RF command.
bool runtimeRequestPeerRevocation();
bool runtimeRevoked();
bool runtimeRevocationOutputsPending();
bool runtimeRevocationOutputsRetired();
bool runtimeCompleteRevocationOutputs();
RevocationPersistenceStatus runtimeRevocationPersistenceStatus();

enum class TransportLossResult : uint8_t {
    AdmissionReset = 0U,
    SessionBurned,
    Fatal,
    Deferred // authorization closed; main-loop service must finish reset
};

// Configure the endpoint from the separately provisioned credential store and
// generate its first fresh local nonce. A null store selects LittleFS.
bool runtimeInitialize(Role role, const uint8_t uid[UID_BYTES],
                       uint8_t profileId,
                       SecureLRSCredentialStore *store = nullptr,
                       SessionGenerationStore *generationStore = nullptr,
                       SessionRevocationStore *revocationStore = nullptr);

// Task context only, with RF callbacks quiesced. Start a fresh session with
// the same provisioned key, UID, role, and profile.
// Returns false rather than reusing a nonce if the platform RNG is unavailable.
bool runtimeResetSession();
// Compatibility wrapper for older host harnesses. It now performs the same
// admission-aware operation as runtimeHandleTransportLoss and never allocates
// an RX generation before fresh peer evidence.
bool runtimeResetSessionFromUntrustedStimulus();
TransportLossResult runtimeHandleTransportLoss();
bool runtimeIsProvisioned();
// True only while credentials, persistence, RNG and session state remain
// usable. Call sites must stop RF processing immediately when this is false.
bool runtimeOperational();
CredentialLoadResult runtimeCredentialStatus();
GenerationReserveResult runtimeGenerationStatus();
uint32_t runtimeLocalGeneration();

bool runtimeEstablished();
bool runtimeCanAcceptCommand();
bool runtimeHasControlToSend();
bool runtimeBuildControlPacket(uint8_t packet[PACKET_BYTES]);

// The caller supplies whether an ordinary packet is a SYNC packet. Control
// packets carry their tag when built and therefore need no second protection.
bool runtimeProtectOutgoing(uint8_t packet[PACKET_BYTES], Direction direction,
                            bool isSync);
bool runtimeValidateIncoming(uint8_t packet[PACKET_BYTES], Direction direction,
                             bool isSync);

Stage runtimeStage();
// By-value snapshot; an empty snapshot reports contention, never a shared reference.
RuntimeCounters runtimeCounters();

} // namespace securelrs
