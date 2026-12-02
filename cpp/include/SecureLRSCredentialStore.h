// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "PairCredentials.h"

#include <cstddef>
#include <cstdint>

namespace securelrs {

constexpr const char CREDENTIAL_FILE_PATH[] = "/securelrs-v2.credentials";
constexpr const char GENERATION_SLOT_A_PATH[] = "/securelrs-v2.1-generation-a";
constexpr const char GENERATION_SLOT_B_PATH[] = "/securelrs-v2.1-generation-b";
constexpr const char REVOCATION_SLOT_A_PATH[] = "/securelrs-v3-revocation-a";
constexpr const char REVOCATION_SLOT_B_PATH[] = "/securelrs-v3-revocation-b";
constexpr std::size_t GENERATION_RECORD_BYTES = 52U;
// v2 requires both slots to hold a verified reservation before exposure.
// Legacy v1 state must not be silently migrated under an existing pair key.
constexpr uint16_t GENERATION_RECORD_VERSION = 2U;
constexpr uint32_t GENERATION_RESERVATION_BLOCK = 1024U;
constexpr std::size_t REVOCATION_RECORD_BYTES = 52U;
constexpr uint16_t REVOCATION_RECORD_VERSION = 1U;

enum class CredentialLoadResult : uint8_t {
    Loaded = 0U,
    Missing,
    BackendUnavailable,
    WrongLength,
    ReadFailed,
    InvalidRecord
};

class SecureLRSCredentialStore {
public:
    virtual ~SecureLRSCredentialStore() {}
    virtual CredentialLoadResult load(PairCredentials &output) = 0;
};

class LittleFSCredentialStore final : public SecureLRSCredentialStore {
public:
    CredentialLoadResult load(PairCredentials &output) override;
};

enum class GenerationDecodeResult : uint8_t {
    Accepted = 0U,
    NullInput,
    InvalidMagic,
    InvalidVersion,
    InvalidSize,
    InvalidPairId,
    InvalidKeyId,
    InvalidEpoch,
    InvalidHighWater,
    InvalidSequence,
    InvalidCommitMarker,
    InvalidChecksum
};

struct SessionGenerationRecord {
    uint8_t pairId[PAIR_ID_BYTES];
    uint32_t keyId;
    uint32_t keyEpoch;
    uint32_t reservedHigh;
    uint32_t recordSequence;
};

struct SessionGenerationReservation {
    uint32_t first;
    uint32_t last;
};

enum class GenerationSlotState : uint8_t {
    Missing = 0U,
    Valid,
    Invalid
};

struct SessionGenerationPlan {
    SessionGenerationRecord record;
    SessionGenerationReservation reservation;
    bool writeSlotA;
};

enum class GenerationReserveResult : uint8_t {
    Reserved = 0U,
    InvalidArgument,
    BackendUnavailable,
    InvalidState,
    ReadFailed,
    WriteFailed,
    Exhausted,
    PersistentReservationRequired
};

GenerationDecodeResult decodeSessionGenerationRecord(
    const uint8_t *record, std::size_t length,
    SessionGenerationRecord &output);
inline GenerationDecodeResult decodeSessionGenerationRecord(
    const uint8_t record[GENERATION_RECORD_BYTES],
    SessionGenerationRecord &output)
{
    return decodeSessionGenerationRecord(record, GENERATION_RECORD_BYTES,
                                         output);
}
bool encodeSessionGenerationRecord(
    const SessionGenerationRecord &generation,
    uint8_t record[GENERATION_RECORD_BYTES]);
bool generationRecordMatchesCredentials(
    const SessionGenerationRecord &generation,
    const PairCredentials &credentials);
GenerationReserveResult planSessionGenerationReservation(
    const PairCredentials &credentials, uint32_t requested,
    GenerationSlotState stateA, const SessionGenerationRecord &slotA,
    GenerationSlotState stateB, const SessionGenerationRecord &slotB,
    SessionGenerationPlan &plan);

class SessionGenerationStore {
public:
    virtual ~SessionGenerationStore() {}
    virtual GenerationReserveResult reserve(
        const PairCredentials &credentials, uint32_t requested,
        SessionGenerationReservation &output) = 0;
};

class LittleFSSessionGenerationStore final : public SessionGenerationStore {
public:
    GenerationReserveResult reserve(
        const PairCredentials &credentials, uint32_t requested,
        SessionGenerationReservation &output) override;
};

enum class RevocationDecodeResult : uint8_t {
    Accepted = 0U,
    NullInput,
    InvalidMagic,
    InvalidVersion,
    InvalidSize,
    InvalidPairId,
    InvalidKeyId,
    InvalidEpoch,
    InvalidProvisionSequence,
    InvalidSequence,
    InvalidCommitMarker,
    InvalidChecksum
};

struct SessionRevocationRecord {
    uint8_t pairId[PAIR_ID_BYTES];
    uint32_t keyId;
    uint32_t keyEpoch;
    uint32_t provisionSequence;
    uint32_t recordSequence;
};

enum class RevocationLoadResult : uint8_t {
    NotRevoked = 0U,
    Revoked,
    InvalidArgument,
    BackendUnavailable,
    InvalidState,
    ReadFailed
};

enum class RevocationPersistResult : uint8_t {
    Committed = 0U,
    AlreadyCommitted,
    InvalidArgument,
    BackendUnavailable,
    InvalidState,
    ReadFailed,
    WriteFailed
};

RevocationDecodeResult decodeSessionRevocationRecord(
    const uint8_t *record, std::size_t length,
    SessionRevocationRecord &output);
inline RevocationDecodeResult decodeSessionRevocationRecord(
    const uint8_t record[REVOCATION_RECORD_BYTES],
    SessionRevocationRecord &output)
{
    return decodeSessionRevocationRecord(record, REVOCATION_RECORD_BYTES,
                                         output);
}
bool encodeSessionRevocationRecord(
    const SessionRevocationRecord &revocation,
    uint8_t record[REVOCATION_RECORD_BYTES]);
bool revocationRecordMatchesCredentials(
    const SessionRevocationRecord &revocation,
    const PairCredentials &credentials);

class SessionRevocationStore {
public:
    virtual ~SessionRevocationStore() {}
    virtual RevocationLoadResult load(
        const PairCredentials &credentials) = 0;
    virtual RevocationPersistResult revoke(
        const PairCredentials &credentials) = 0;
};

class LittleFSSessionRevocationStore final : public SessionRevocationStore {
public:
    RevocationLoadResult load(
        const PairCredentials &credentials) override;
    RevocationPersistResult revoke(
        const PairCredentials &credentials) override;
};

SecureLRSCredentialStore &defaultCredentialStore();
SessionGenerationStore &defaultSessionGenerationStore();
SessionRevocationStore &defaultSessionRevocationStore();

} // namespace securelrs
