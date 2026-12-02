// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#include "SecureLRSIntegration.h"
#include "SecureLRSOutputRetirement.h"
#include "SecureLRSStateGate.h"

#include <cstring>
#include <limits>
#include <atomic>

#if defined(SECURELRS_TEST_RNG)
extern "C" bool securelrsTestFillRandom(uint8_t *output,
                                         std::size_t length);
#endif

#if defined(PLATFORM_ESP32)
#include <esp_system.h>
#if !defined(SECURELRS_TESTING) && !defined(SECURELRS_TEST_RNG)
#include <bootloader_random.h>
#include <mbedtls/ctr_drbg.h>
#endif
#endif

namespace securelrs {
namespace {

Session session;
Role configuredRole = Role::Transmitter;
uint8_t configuredUid[UID_BYTES] = {};
uint8_t configuredProfile = 0U;
std::atomic<bool> configured{false};
std::atomic<bool> revoked{false};
PublicationGate publicationGate;
RcOutputRetirement outputRetirement;
RuntimeStateGate runtimeStateGate;

bool resetSessionLocked();
TransportLossResult handleTransportLossLocked();
std::atomic<bool> reservationPending{false};
std::atomic<bool> invalidationPending{false};
std::atomic<bool> serviceBusy{false};
EntropyStatus entropyStatus = EntropyStatus::NotPrepared;
#if defined(PLATFORM_ESP32) && !defined(SECURELRS_TESTING) && !defined(SECURELRS_TEST_RNG)
mbedtls_ctr_drbg_context nonceDrbg;
bool entropyPreparationAttempted = false;
uint32_t randomRequests = 0U;
constexpr uint32_t MAX_RANDOM_REQUESTS = 65536U;

int seedEntropy(void *, unsigned char *output, std::size_t length)
{
    esp_fill_random(output, length);
    uint8_t aggregate = 0U;
    for (std::size_t i = 0U; i < length; ++i)
        aggregate |= output[i];
    return aggregate == 0U ? MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED : 0;
}
#endif
RuntimeCounters counters = {};
PairCredentials activeCredentials = {};
CredentialLoadResult credentialStatus = CredentialLoadResult::Missing;
GenerationReserveResult generationStatus = GenerationReserveResult::InvalidState;
SessionGenerationStore *activeGenerationStore = nullptr;
SessionRevocationStore *activeRevocationStore = nullptr;
SessionGenerationAllocator generationAllocator;
uint32_t localGeneration = 0U;
uint8_t pendingControl[PACKET_BYTES] = {};
Direction pendingControlDirection = Direction::Uplink;
bool pendingControlValid = false;
uint8_t lastRandom[NONCE_BYTES] = {};
std::size_t lastRandomLength = 0U;
bool lastRandomValid = false;
std::atomic<unsigned> revocationPersistence{
    static_cast<unsigned>(RevocationPersistenceStatus::NotRequired)};
std::atomic<bool> revocationServiced{false};
std::atomic<unsigned> peerRevocationFramesPending{0U};
constexpr unsigned PEER_REVOCATION_FRAME_BUDGET = 16U;

#if defined(SECURELRS_TESTING)
// Host-only default used by legacy runtime fixtures.  Persistence-specific R7
// tests inject a fault-capable store and never rely on this implementation.
class TestOnlyRevocationStore final : public SessionRevocationStore {
public:
    RevocationLoadResult load(const PairCredentials &) override
    {
        return RevocationLoadResult::NotRevoked;
    }
    RevocationPersistResult revoke(const PairCredentials &) override
    {
        return RevocationPersistResult::Committed;
    }
};
TestOnlyRevocationStore testOnlyRevocationStore;
#endif

RevocationPersistenceStatus persistenceStatus()
{
    return static_cast<RevocationPersistenceStatus>(
        revocationPersistence.load(std::memory_order_seq_cst));
}

void setPersistenceStatus(const RevocationPersistenceStatus status)
{
    revocationPersistence.store(static_cast<unsigned>(status),
                                std::memory_order_seq_cst);
}

void incrementSaturating(uint32_t &value)
{
    if (value != std::numeric_limits<uint32_t>::max())
        ++value;
}

void clearPendingControl()
{
    Session::secureWipe(pendingControl, sizeof(pendingControl));
    pendingControlDirection = Direction::Uplink;
    pendingControlValid = false;
}

bool bytesEqual(const uint8_t *left, const uint8_t *right,
                const std::size_t length)
{
    uint8_t difference = 0U;
    for (std::size_t index = 0U; index < length; ++index)
        difference |= static_cast<uint8_t>(left[index] ^ right[index]);
    return difference == 0U;
}

void disableRuntime()
{
    configured = false;
    reservationPending = false;
    invalidationPending = false;
    session.clear();
    generationAllocator.reset(nullptr);
    activeGenerationStore = nullptr;
    activeRevocationStore = nullptr;
    localGeneration = 0U;
    configuredRole = Role::Transmitter;
    configuredProfile = 0U;
    Session::secureWipe(configuredUid, sizeof(configuredUid));
    Session::secureWipe(&activeCredentials, sizeof(activeCredentials));
    clearPendingControl();
    peerRevocationFramesPending.store(0U, std::memory_order_seq_cst);
}

bool fillRandom(uint8_t *output, const std::size_t length)
{
    if (output == nullptr || length == 0U || length > sizeof(lastRandom))
        return false;
#if defined(SECURELRS_TEST_RNG)
    entropyStatus = EntropyStatus::TestOnly;
    if (!securelrsTestFillRandom(output, length))
    {
        Session::secureWipe(output, length);
        incrementSaturating(counters.rngRejected);
        return false;
    }
#elif defined(PLATFORM_ESP32) && defined(SECURELRS_TESTING)
    entropyStatus = EntropyStatus::TestOnly;
    esp_fill_random(output, length);
#elif defined(PLATFORM_ESP32)
    if (entropyStatus != EntropyStatus::Ready ||
        randomRequests >= MAX_RANDOM_REQUESTS)
    {
        if (entropyStatus == EntropyStatus::Ready)
        {
            entropyStatus = EntropyStatus::Exhausted;
            mbedtls_ctr_drbg_free(&nonceDrbg);
        }
        Session::secureWipe(output, length);
        incrementSaturating(counters.rngRejected);
        return false;
    }
    ++randomRequests;
    if (mbedtls_ctr_drbg_random(&nonceDrbg, output, length) != 0)
    {
        entropyStatus = EntropyStatus::SeedFailed;
        mbedtls_ctr_drbg_free(&nonceDrbg);
        Session::secureWipe(output, length);
        incrementSaturating(counters.rngRejected);
        return false;
    }
#else
    entropyStatus = EntropyStatus::UnsupportedPlatform;
    Session::secureWipe(output, length);
    incrementSaturating(counters.rngRejected);
    return false;
#endif

    uint8_t aggregate = 0U;
    for (std::size_t index = 0U; index < length; ++index)
        aggregate |= output[index];
    const bool repeated = lastRandomValid && lastRandomLength == length &&
                          bytesEqual(output, lastRandom, length);
    if (aggregate == 0U || repeated)
    {
        Session::secureWipe(output, length);
        incrementSaturating(counters.rngRejected);
        return false;
    }
    std::memcpy(lastRandom, output, length);
    lastRandomLength = length;
    lastRandomValid = true;
    return true;
}

void countFailure(const VerifyResult result)
{
    if (counters.rejected != std::numeric_limits<uint32_t>::max())
        ++counters.rejected;
    if (result == VerifyResult::ReplayOrOutOfWindow)
    {
        if (counters.replayRejected != std::numeric_limits<uint32_t>::max())
            ++counters.replayRejected;
    }
}

} // namespace

bool runtimePrepareEntropy()
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return false;
#if defined(SECURELRS_TEST_RNG) || (defined(PLATFORM_ESP32) && defined(SECURELRS_TESTING))
    entropyStatus = EntropyStatus::TestOnly;
    return true;
#elif defined(PLATFORM_ESP32)
    // One attempt per boot. Never reseed implicitly after ADC/Wi-Fi starts.
    if (entropyPreparationAttempted)
        return entropyStatus == EntropyStatus::Ready;
    entropyPreparationAttempted = true;
    mbedtls_ctr_drbg_init(&nonceDrbg);
    static const unsigned char personalization[] = "C2LRS/v3/nonce/ESP32";
    bootloader_random_enable();
    const int result = mbedtls_ctr_drbg_seed(
        &nonceDrbg, seedEntropy, nullptr, personalization,
        sizeof(personalization) - 1U);
    bootloader_random_disable();
    if (result != 0)
    {
        mbedtls_ctr_drbg_free(&nonceDrbg);
        entropyStatus = EntropyStatus::SeedFailed;
        return false;
    }
    // The explicit budget fails before the SDK could call seedEntropy again.
    mbedtls_ctr_drbg_set_reseed_interval(&nonceDrbg,
                                        static_cast<int>(MAX_RANDOM_REQUESTS + 1U));
    entropyStatus = EntropyStatus::Ready;
    return true;
#else
    entropyStatus = EntropyStatus::UnsupportedPlatform;
    return false;
#endif
}

EntropyStatus runtimeEntropyStatus()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return EntropyStatus::NotPrepared;
    return entropyStatus;
}

SessionGenerationAllocator::SessionGenerationAllocator()
    : store_(nullptr), next_(0U), reservedHigh_(0U),
      lastAllocationReservedBlock_(false)
{
}

void SessionGenerationAllocator::reset(SessionGenerationStore *store)
{
    store_ = store;
    next_ = 0U;
    reservedHigh_ = 0U;
    lastAllocationReservedBlock_ = false;
}

GenerationReserveResult SessionGenerationAllocator::allocate(
    const PairCredentials &credentials, uint32_t &generation,
    const GenerationAllocationPolicy policy)
{
    generation = 0U;
    lastAllocationReservedBlock_ = false;
    if (store_ == nullptr || !pairCredentialsValid(credentials))
        return GenerationReserveResult::InvalidArgument;
    GenerationReserveResult result = GenerationReserveResult::Reserved;
    if (next_ == 0U || next_ > reservedHigh_)
    {
        if (policy == GenerationAllocationPolicy::ReservedRangeOnly)
            return GenerationReserveResult::PersistentReservationRequired;
        SessionGenerationReservation reservation = {};
        result = store_->reserve(credentials, GENERATION_RESERVATION_BLOCK,
                                 reservation);
        if (result != GenerationReserveResult::Reserved)
            return result;
        if (reservation.first == 0U || reservation.first > reservation.last)
            return GenerationReserveResult::InvalidState;
        next_ = reservation.first;
        reservedHigh_ = reservation.last;
        lastAllocationReservedBlock_ = true;
    }
    generation = next_;
    if (next_ == reservedHigh_)
        next_ = 0U;
    else
        // Safe because next_ < reservedHigh_ <= UINT32_MAX.
        next_ = next_ + 1U;
    return GenerationReserveResult::Reserved;
}

bool runtimeInitialize(const Role role, const uint8_t uid[UID_BYTES],
                       const uint8_t profileId,
                       SecureLRSCredentialStore *store,
                       SessionGenerationStore *generationStore,
                       SessionRevocationStore *revocationStore)
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return false;
    if (revoked || serviceBusy)
        return false;
    std::memset(&counters, 0, sizeof(counters));
    credentialStatus = CredentialLoadResult::Missing;
    generationStatus = GenerationReserveResult::InvalidState;
    disableRuntime();
    if (uid == nullptr ||
        (role != Role::Transmitter && role != Role::Receiver))
        return false;
    SecureLRSCredentialStore &selected =
        store == nullptr ? defaultCredentialStore() : *store;
    credentialStatus = selected.load(activeCredentials);
    if (credentialStatus != CredentialLoadResult::Loaded)
    {
        disableRuntime();
        return false;
    }
    activeRevocationStore = revocationStore;
    if (activeRevocationStore == nullptr)
    {
#if defined(SECURELRS_TESTING)
        activeRevocationStore = &testOnlyRevocationStore;
#else
        activeRevocationStore = &defaultSessionRevocationStore();
#endif
    }
    const RevocationLoadResult persisted =
        activeRevocationStore->load(activeCredentials);
    if (persisted != RevocationLoadResult::NotRevoked)
    {
        setPersistenceStatus(
            persisted == RevocationLoadResult::Revoked
                ? RevocationPersistenceStatus::Committed
                : RevocationPersistenceStatus::BlockedAtBoot);
        publicationGate.request();
        outputRetirement.request();
        revoked.store(true, std::memory_order_seq_cst);
        revocationServiced.store(false, std::memory_order_seq_cst);
        session.clear();
        generationAllocator.reset(nullptr);
        activeGenerationStore = nullptr;
        configured.store(false, std::memory_order_seq_cst);
        Session::secureWipe(&activeCredentials, sizeof(activeCredentials));
        activeRevocationStore = nullptr;
        return false;
    }
    setPersistenceStatus(RevocationPersistenceStatus::Clear);
    configuredRole = role;
    configuredProfile = profileId;
    std::memcpy(configuredUid, uid, sizeof(configuredUid));
    activeGenerationStore = generationStore == nullptr
        ? &defaultSessionGenerationStore() : generationStore;
    generationAllocator.reset(activeGenerationStore);
    configured = true;
    if (resetSessionLocked())
        return true;
    disableRuntime();
    return false;
}

namespace {

bool initializeReceiverAdmission()
{
    if (!configured || configuredRole != Role::Receiver)
        return false;
    session.clear();
    localGeneration = 0U;
    generationStatus = GenerationReserveResult::InvalidState;

    uint8_t challenge[NONCE_BYTES] = {};
    if (!fillRandom(challenge, sizeof(challenge)))
        return false;
    const bool result = session.configureReceiverAdmission(
        activeCredentials, configuredUid, configuredProfile, challenge);
    Session::secureWipe(challenge, sizeof(challenge));
    if (!result)
        session.clear();
    return result;
}

bool resetTransmitterSession(const GenerationAllocationPolicy policy)
{
    if (!configured || configuredRole != Role::Transmitter)
        return false;
    session.clear();
    localGeneration = 0U;
    generationStatus = generationAllocator.allocate(activeCredentials,
                                                    localGeneration, policy);
    if (generationStatus != GenerationReserveResult::Reserved)
        return false;
    incrementSaturating(counters.generationAllocations);
    if (generationAllocator.lastAllocationReservedBlock())
        incrementSaturating(counters.persistentReservations);

    uint8_t nonce[NONCE_BYTES] = {};
    if (!fillRandom(nonce, sizeof(nonce)))
        return false;
    const bool result = session.configureTransmitter(
        activeCredentials, configuredUid, configuredProfile,
        localGeneration, nonce);
    Session::secureWipe(nonce, sizeof(nonce));
    if (!result)
        session.clear();
    return result;
}

bool allocateReceiverGeneration()
{
    if (!configured || configuredRole != Role::Receiver ||
        !session.freshnessProven() || session.localGenerationPresent())
        return false;

    localGeneration = 0U;
    generationStatus = generationAllocator.allocate(
        activeCredentials, localGeneration,
        GenerationAllocationPolicy::AllowPersistentReservation);
    if (generationStatus != GenerationReserveResult::Reserved)
    {
        session.clear();
        return false;
    }
    incrementSaturating(counters.generationAllocations);
    if (generationAllocator.lastAllocationReservedBlock())
        incrementSaturating(counters.persistentReservations);

    if (!session.attachReceiverGeneration(localGeneration))
    {
        // The allocator has advanced. This value remains burned even though
        // the session cannot expose it.
        session.clear();
        return false;
    }
    return true;
}

} // namespace

namespace {
bool resetSessionLocked()
{
    if (revoked || !configured || serviceBusy)
        return false;
    reservationPending = false;
    clearPendingControl();
    const bool result = configuredRole == Role::Receiver
        ? initializeReceiverAdmission()
        : configuredRole == Role::Transmitter && resetTransmitterSession(
              GenerationAllocationPolicy::AllowPersistentReservation);
    if (!result)
        disableRuntime();
    return result;
}

} // namespace

bool runtimeResetSession()
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return false;
    return resetSessionLocked();
}

bool runtimeResetSessionFromUntrustedStimulus()
{
    return runtimeHandleTransportLoss() != TransportLossResult::Fatal;
}

TransportLossResult runtimeHandleTransportLoss()
{
    // Close authorization even when an interrupted publisher owns the gate.
    // The main-loop service performs the state change after ownership drains.
    invalidationPending = true;
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return revoked ? TransportLossResult::Fatal : TransportLossResult::Deferred;
    return handleTransportLossLocked();
}

namespace {
TransportLossResult handleTransportLossLocked()
{
    if (revoked || !configured)
        return TransportLossResult::Fatal;
    reservationPending = false;
    clearPendingControl();

    const bool burned = session.localGenerationPresent();
    if (burned)
        incrementSaturating(counters.sessionBurns);

    if (configuredRole == Role::Transmitter)
    {
        if (!resetTransmitterSession(
                GenerationAllocationPolicy::AllowPersistentReservation))
        {
            disableRuntime();
            return TransportLossResult::Fatal;
        }
        invalidationPending = false;
        return TransportLossResult::SessionBurned;
    }

    if (!initializeReceiverAdmission())
    {
        disableRuntime();
        return TransportLossResult::Fatal;
    }
    incrementSaturating(counters.admissionResets);
    invalidationPending = false;
    return burned ? TransportLossResult::SessionBurned
                  : TransportLossResult::AdmissionReset;
}

} // namespace

bool runtimeIsProvisioned()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return false;
    return credentialStatus == CredentialLoadResult::Loaded;
}

bool runtimeOperational()
{
    return !revoked && configured && !reservationPending && !serviceBusy && !invalidationPending;
}

bool runtimeRequestRevocation()
{
    // Close command-output admission before exposing the sticky authorization
    // denial.  A publisher already owning the gate may finish; no publisher
    // can enter in the interval between these stores.
    publicationGate.request();
    outputRetirement.request();
    const bool first = !revoked.exchange(true, std::memory_order_seq_cst);
    if (first)
    {
        setPersistenceStatus(configured.load(std::memory_order_seq_cst)
            ? RevocationPersistenceStatus::Pending
            : RevocationPersistenceStatus::NotRequired);
        revocationServiced.store(false, std::memory_order_seq_cst);
    }
    return first;
}

bool runtimeRequestPeerRevocation()
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access || !runtimeOperational() ||
        configuredRole != Role::Transmitter || !session.isEstablished())
        return false;
    peerRevocationFramesPending.store(PEER_REVOCATION_FRAME_BUDGET,
                                      std::memory_order_seq_cst);
    return true;
}

PublicationGate &runtimePublicationGate() { return publicationGate; }

bool runtimeRevocationOutputsPending()
{
    return revoked.load(std::memory_order_seq_cst) &&
           outputRetirement.pending(publicationGate);
}

bool runtimeRevocationOutputsRetired()
{
    return revoked.load(std::memory_order_seq_cst) &&
           outputRetirement.effective(publicationGate);
}

bool runtimeCompleteRevocationOutputs()
{
    return revoked.load(std::memory_order_seq_cst) &&
           outputRetirement.complete(publicationGate);
}

bool runtimeRevocationEffective()
{
    const RevocationPersistenceStatus persistence = persistenceStatus();
    return revoked.load(std::memory_order_seq_cst) &&
           outputRetirement.effective(publicationGate) &&
           (persistence == RevocationPersistenceStatus::Committed ||
            persistence == RevocationPersistenceStatus::NotRequired);
}

RevocationPersistenceStatus runtimeRevocationPersistenceStatus()
{
    return persistenceStatus();
}

bool runtimeRevoked()
{
    return revoked.load(std::memory_order_seq_cst);
}

bool runtimeServicePending()
{
    // A request made before configuration still has to retire receiver output
    // state so completion is observable and cannot be mistaken for quiescence.
    return (revoked && !revocationServiced.load(std::memory_order_seq_cst)) ||
           (configured && (reservationPending || invalidationPending));
}

bool runtimeService()
{
    // Secret/session cleanup cannot overtake retirement of the command-output
    // state.  The receiver main loop performs that finite operation after the
    // publication owner has returned.
    if (revoked.load(std::memory_order_seq_cst) &&
        !runtimeRevocationOutputsRetired())
        return false;
    RuntimeWriteGuard access(runtimeStateGate, publicationGate, true);
    if (!access) return false;
    // State and publication ownership above exclude callbacks and competing
    // services. No caller waits for a preempted owner.
    if ((!configured && !revoked) || serviceBusy)
        return false;
    serviceBusy = true;
    if (revoked)
    {
        if (persistenceStatus() == RevocationPersistenceStatus::Pending)
        {
            const RevocationPersistResult persisted =
                activeRevocationStore != nullptr &&
                pairCredentialsValid(activeCredentials)
                    ? activeRevocationStore->revoke(activeCredentials)
                    : RevocationPersistResult::InvalidState;
            if (persisted == RevocationPersistResult::Committed ||
                persisted == RevocationPersistResult::AlreadyCommitted)
                setPersistenceStatus(RevocationPersistenceStatus::Committed);
            else
            {
                setPersistenceStatus(RevocationPersistenceStatus::Failed);
                incrementSaturating(counters.revocationPersistenceFailures);
            }
        }
        disableRuntime();
        serviceBusy = false;
        revocationServiced.store(true, std::memory_order_seq_cst);
        return false;
    }
    bool success = true;
    if (invalidationPending)
        success = handleTransportLossLocked() != TransportLossResult::Fatal;
    if (success && reservationPending)
    {
        success = allocateReceiverGeneration();
        if (!success)
        {
            incrementSaturating(counters.serviceFailures);
            disableRuntime();
        }
        reservationPending = false;
    }
    if (revoked)
    {
        if (runtimeRevocationEffective())
            disableRuntime();
        success = false;
    }
    serviceBusy = false;
    return success;
}

CredentialLoadResult runtimeCredentialStatus()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return CredentialLoadResult::BackendUnavailable;
    return credentialStatus;
}

GenerationReserveResult runtimeGenerationStatus()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return GenerationReserveResult::BackendUnavailable;
    return generationStatus;
}

uint32_t runtimeLocalGeneration()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return 0U;
    return localGeneration;
}

bool runtimeEstablished()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return false;
    return runtimeOperational() && session.isEstablished();
}

bool runtimeCanAcceptCommand()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return false;
    return runtimeOperational() && session.canAcceptCommand();
}

bool runtimeHasControlToSend()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return false;
    return runtimeOperational() &&
        (session.hasControlToSend() ||
         (configuredRole == Role::Transmitter && session.isEstablished() &&
          peerRevocationFramesPending.load(std::memory_order_seq_cst) > 0U));
}

bool runtimeBuildControlPacket(uint8_t packet[PACKET_BYTES])
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return false;
    if (!runtimeOperational())
        return false;
    clearPendingControl();
    if (packet == nullptr || !configured)
        return false;
    unsigned revocationFrames =
        peerRevocationFramesPending.load(std::memory_order_seq_cst);
    const bool management = configuredRole == Role::Transmitter &&
        session.isEstablished() && revocationFrames > 0U;
    if (management)
    {
        if (!session.buildRevocationPacket(packet))
            return false;
        peerRevocationFramesPending.store(revocationFrames - 1U,
                                          std::memory_order_seq_cst);
    }
    else if (!session.buildControlPacket(packet))
        return false;
    std::memcpy(pendingControl, packet, sizeof(pendingControl));
    pendingControlDirection = configuredRole == Role::Transmitter
        ? Direction::Uplink : Direction::Downlink;
    pendingControlValid = true;
    return true;
}

bool runtimeProtectOutgoing(uint8_t packet[PACKET_BYTES],
                            const Direction direction, const bool isSync)
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return false;
    if (packet == nullptr || !runtimeOperational())
        return false;
    if ((packet[0] & PACKET_TYPE_MASK) == CONTROL_PACKET_TYPE)
    {
        const bool accepted = pendingControlValid &&
            direction == pendingControlDirection &&
            bytesEqual(packet, pendingControl, sizeof(pendingControl));
        clearPendingControl();
        if (!accepted)
            incrementSaturating(counters.controlProtectionRejected);
        return accepted;
    }
    clearPendingControl();
    if (session.isEstablished())
        return session.protectPacket(packet, direction);
    return isSync && session.protectBootstrapSync(packet, direction);
}

bool runtimeValidateIncoming(uint8_t packet[PACKET_BYTES],
                             const Direction direction, const bool isSync)
{
    RuntimeWriteGuard access(runtimeStateGate, publicationGate);
    if (!access) return false;
    if (packet == nullptr || !runtimeOperational())
        return false;
    // Any inbound event can advance or invalidate the session transcript.
    // A control packet prepared before that event must never be emitted.
    clearPendingControl();

    VerifyResult result;
    if ((packet[0] & PACKET_TYPE_MASK) == CONTROL_PACKET_TYPE)
    {
        const bool revocationPacket =
            (packet[0] >> 2U) ==
            static_cast<uint8_t>(ControlOpcode::RevokeSession);
        result = revocationPacket
            ? session.consumeRevocationPacket(packet, direction)
            : session.consumeControlPacket(packet, direction);
        if (revocationPacket)
        {
            if (result == VerifyResult::Accepted)
            {
                incrementSaturating(counters.revocationRequestsAccepted);
                runtimeRequestRevocation();
            }
            else
                incrementSaturating(counters.revocationRequestsRejected);
        }
        if (result == VerifyResult::FreshnessEstablished)
        {
            // No flash operation, entropy draw or allocation in the RX ISR.
            reservationPending = true;
            incrementSaturating(counters.deferredReservations);
            result = VerifyResult::Accepted;
        }
        if (result == VerifyResult::Accepted)
            incrementSaturating(counters.controlAccepted);
    }
    else if (session.isEstablished() || session.canAcceptCommand())
    {
        result = session.verifyPacket(packet, direction);
    }
    else if (isSync)
    {
        result = session.verifyBootstrapSync(packet, direction);
    }
    else
    {
        result = VerifyResult::NotEstablished;
    }

    if (result == VerifyResult::Accepted)
    {
        incrementSaturating(counters.accepted);
        return true;
    }
    countFailure(result);
    if (result == VerifyResult::NotConfigured)
        disableRuntime();
    return false;
}

Stage runtimeStage()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return Stage::Unconfigured;
    return session.stage();
}

RuntimeCounters runtimeCounters()
{
    RuntimeStateGuard access(runtimeStateGate);
    if (!access) return RuntimeCounters{};
    return counters;
}

} // namespace securelrs
