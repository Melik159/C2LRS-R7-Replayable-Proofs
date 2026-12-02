// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#include "SecureLRSCredentialStore.h"

#include <cstring>
#include <limits>

#if defined(PLATFORM_ESP32) || defined(PLATFORM_ESP8266)
#include <LittleFS.h>
#endif

namespace securelrs {
namespace {

constexpr uint8_t GENERATION_MAGIC[8] = {'S', 'L', 'R', 'S', 'G', 'E', 'N', 0U};
constexpr uint8_t REVOCATION_MAGIC[8] = {'S', 'L', 'R', 'S', 'R', 'E', 'V', 0U};
constexpr uint8_t COMMIT_MARKER[4] = {'C', 'M', 'I', 'T'};

void secureZero(void *data, const std::size_t length)
{
    volatile uint8_t *cursor = static_cast<volatile uint8_t *>(data);
    for (std::size_t index = 0U; index < length; ++index)
        cursor[index] = 0U;
}

uint16_t load16(const uint8_t *input)
{
    return static_cast<uint16_t>(input[0]) |
           static_cast<uint16_t>(static_cast<uint16_t>(input[1]) << 8U);
}

uint32_t load32(const uint8_t *input)
{
    return static_cast<uint32_t>(input[0]) |
           (static_cast<uint32_t>(input[1]) << 8U) |
           (static_cast<uint32_t>(input[2]) << 16U) |
           (static_cast<uint32_t>(input[3]) << 24U);
}

void store16(uint8_t *output, const uint16_t value)
{
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8U);
}

void store32(uint8_t *output, const uint32_t value)
{
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8U);
    output[2] = static_cast<uint8_t>(value >> 16U);
    output[3] = static_cast<uint8_t>(value >> 24U);
}

bool allZero(const uint8_t *data, const std::size_t length)
{
    uint8_t aggregate = 0U;
    for (std::size_t index = 0U; index < length; ++index)
        aggregate |= data[index];
    return aggregate == 0U;
}

bool generationRecordValid(const SessionGenerationRecord &record)
{
    return !allZero(record.pairId, sizeof(record.pairId)) &&
           record.keyId != 0U && record.keyEpoch != 0U &&
           record.reservedHigh != 0U && record.recordSequence != 0U;
}

bool generationRecordsEqual(const SessionGenerationRecord &left,
                            const SessionGenerationRecord &right)
{
    return std::memcmp(left.pairId, right.pairId, sizeof(left.pairId)) == 0 &&
           left.keyId == right.keyId &&
           left.keyEpoch == right.keyEpoch &&
           left.reservedHigh == right.reservedHigh &&
           left.recordSequence == right.recordSequence;
}

bool revocationRecordValid(const SessionRevocationRecord &record)
{
    return !allZero(record.pairId, sizeof(record.pairId)) &&
           record.keyId != 0U && record.keyEpoch != 0U &&
           record.provisionSequence != 0U && record.recordSequence != 0U;
}

#if defined(PLATFORM_ESP32) || defined(PLATFORM_ESP8266)
enum class SlotReadResult : uint8_t { Missing, Valid, Invalid, ReadFailed };

bool revocationRecordsEqual(const SessionRevocationRecord &left,
                            const SessionRevocationRecord &right)
{
    return std::memcmp(left.pairId, right.pairId, sizeof(left.pairId)) == 0 &&
           left.keyId == right.keyId && left.keyEpoch == right.keyEpoch &&
           left.provisionSequence == right.provisionSequence &&
           left.recordSequence == right.recordSequence;
}

SlotReadResult readGenerationSlot(const char *path,
                                  SessionGenerationRecord &output)
{
    secureZero(&output, sizeof(output));
    File file = LittleFS.open(path, "r");
    if (!file)
        return LittleFS.exists(path) ? SlotReadResult::ReadFailed
                                     : SlotReadResult::Missing;
    if (file.size() != GENERATION_RECORD_BYTES)
    {
        file.close();
        return SlotReadResult::Invalid;
    }
    uint8_t encoded[GENERATION_RECORD_BYTES];
    const std::size_t readLength = file.read(encoded, sizeof(encoded));
    file.close();
    if (readLength != sizeof(encoded))
    {
        secureZero(encoded, sizeof(encoded));
        return SlotReadResult::ReadFailed;
    }
    const GenerationDecodeResult decoded =
        decodeSessionGenerationRecord(encoded, output);
    secureZero(encoded, sizeof(encoded));
    return decoded == GenerationDecodeResult::Accepted
        ? SlotReadResult::Valid : SlotReadResult::Invalid;
}

bool writeGenerationSlot(const char *path,
                         const SessionGenerationRecord &record)
{
    uint8_t encoded[GENERATION_RECORD_BYTES];
    if (!encodeSessionGenerationRecord(record, encoded))
        return false;
    File file = LittleFS.open(path, "w");
    if (!file)
    {
        secureZero(encoded, sizeof(encoded));
        return false;
    }
    const std::size_t written = file.write(encoded, sizeof(encoded));
    file.flush();
    file.close();
    secureZero(encoded, sizeof(encoded));
    if (written != GENERATION_RECORD_BYTES)
        return false;

    SessionGenerationRecord verified = {};
    const bool valid = readGenerationSlot(path, verified) == SlotReadResult::Valid &&
        generationRecordsEqual(verified, record);
    secureZero(&verified, sizeof(verified));
    return valid;
}

SlotReadResult readRevocationSlot(const char *path,
                                  SessionRevocationRecord &output)
{
    secureZero(&output, sizeof(output));
    File file = LittleFS.open(path, "r");
    if (!file)
        return LittleFS.exists(path) ? SlotReadResult::ReadFailed
                                     : SlotReadResult::Missing;
    if (file.size() != REVOCATION_RECORD_BYTES)
    {
        file.close();
        return SlotReadResult::Invalid;
    }
    uint8_t encoded[REVOCATION_RECORD_BYTES];
    const std::size_t readLength = file.read(encoded, sizeof(encoded));
    file.close();
    if (readLength != sizeof(encoded))
    {
        secureZero(encoded, sizeof(encoded));
        return SlotReadResult::ReadFailed;
    }
    const RevocationDecodeResult decoded =
        decodeSessionRevocationRecord(encoded, output);
    secureZero(encoded, sizeof(encoded));
    return decoded == RevocationDecodeResult::Accepted
        ? SlotReadResult::Valid : SlotReadResult::Invalid;
}

bool writeRevocationSlot(const char *path,
                         const SessionRevocationRecord &record)
{
    uint8_t encoded[REVOCATION_RECORD_BYTES];
    if (!encodeSessionRevocationRecord(record, encoded))
        return false;
    File file = LittleFS.open(path, "w");
    if (!file)
    {
        secureZero(encoded, sizeof(encoded));
        return false;
    }
    const std::size_t written = file.write(encoded, sizeof(encoded));
    file.flush();
    file.close();
    secureZero(encoded, sizeof(encoded));
    if (written != REVOCATION_RECORD_BYTES)
        return false;
    SessionRevocationRecord verified = {};
    const bool valid = readRevocationSlot(path, verified) == SlotReadResult::Valid &&
        revocationRecordsEqual(verified, record);
    secureZero(&verified, sizeof(verified));
    return valid;
}
#endif

} // namespace

GenerationDecodeResult decodeSessionGenerationRecord(
    const uint8_t *record, const std::size_t length,
    SessionGenerationRecord &output)
{
    secureZero(&output, sizeof(output));
    if (record == nullptr)
        return GenerationDecodeResult::NullInput;
    if (length != GENERATION_RECORD_BYTES)
        return GenerationDecodeResult::InvalidSize;
    if (std::memcmp(record, GENERATION_MAGIC, sizeof(GENERATION_MAGIC)) != 0)
        return GenerationDecodeResult::InvalidMagic;
    if (load16(record + 8U) != GENERATION_RECORD_VERSION)
        return GenerationDecodeResult::InvalidVersion;
    if (load16(record + 10U) != GENERATION_RECORD_BYTES)
        return GenerationDecodeResult::InvalidSize;
    if (std::memcmp(record + 44U, COMMIT_MARKER, sizeof(COMMIT_MARKER)) != 0)
        return GenerationDecodeResult::InvalidCommitMarker;
    if (credentialCrc32(record, 48U) != load32(record + 48U))
        return GenerationDecodeResult::InvalidChecksum;

    std::memcpy(output.pairId, record + 12U, sizeof(output.pairId));
    output.keyId = load32(record + 28U);
    output.keyEpoch = load32(record + 32U);
    output.reservedHigh = load32(record + 36U);
    output.recordSequence = load32(record + 40U);
    if (allZero(output.pairId, sizeof(output.pairId)))
        return GenerationDecodeResult::InvalidPairId;
    if (output.keyId == 0U)
        return GenerationDecodeResult::InvalidKeyId;
    if (output.keyEpoch == 0U)
        return GenerationDecodeResult::InvalidEpoch;
    if (output.reservedHigh == 0U)
        return GenerationDecodeResult::InvalidHighWater;
    if (output.recordSequence == 0U)
        return GenerationDecodeResult::InvalidSequence;
    return GenerationDecodeResult::Accepted;
}

bool encodeSessionGenerationRecord(
    const SessionGenerationRecord &generation,
    uint8_t record[GENERATION_RECORD_BYTES])
{
    if (record == nullptr || !generationRecordValid(generation))
        return false;
    secureZero(record, GENERATION_RECORD_BYTES);
    std::memcpy(record, GENERATION_MAGIC, sizeof(GENERATION_MAGIC));
    store16(record + 8U, GENERATION_RECORD_VERSION);
    store16(record + 10U, static_cast<uint16_t>(GENERATION_RECORD_BYTES));
    std::memcpy(record + 12U, generation.pairId, sizeof(generation.pairId));
    store32(record + 28U, generation.keyId);
    store32(record + 32U, generation.keyEpoch);
    store32(record + 36U, generation.reservedHigh);
    store32(record + 40U, generation.recordSequence);
    std::memcpy(record + 44U, COMMIT_MARKER, sizeof(COMMIT_MARKER));
    store32(record + 48U, credentialCrc32(record, 48U));
    return true;
}

bool generationRecordMatchesCredentials(
    const SessionGenerationRecord &generation,
    const PairCredentials &credentials)
{
    return pairCredentialsValid(credentials) && generationRecordValid(generation) &&
           generation.keyId == credentials.keyId &&
           generation.keyEpoch == credentials.keyEpoch &&
           std::memcmp(generation.pairId, credentials.pairId,
                       sizeof(generation.pairId)) == 0;
}

RevocationDecodeResult decodeSessionRevocationRecord(
    const uint8_t *record, const std::size_t length,
    SessionRevocationRecord &output)
{
    secureZero(&output, sizeof(output));
    if (record == nullptr)
        return RevocationDecodeResult::NullInput;
    if (length != REVOCATION_RECORD_BYTES)
        return RevocationDecodeResult::InvalidSize;
    if (std::memcmp(record, REVOCATION_MAGIC, sizeof(REVOCATION_MAGIC)) != 0)
        return RevocationDecodeResult::InvalidMagic;
    if (load16(record + 8U) != REVOCATION_RECORD_VERSION)
        return RevocationDecodeResult::InvalidVersion;
    if (load16(record + 10U) != REVOCATION_RECORD_BYTES)
        return RevocationDecodeResult::InvalidSize;
    if (std::memcmp(record + 44U, COMMIT_MARKER, sizeof(COMMIT_MARKER)) != 0)
        return RevocationDecodeResult::InvalidCommitMarker;
    if (credentialCrc32(record, 48U) != load32(record + 48U))
        return RevocationDecodeResult::InvalidChecksum;
    std::memcpy(output.pairId, record + 12U, sizeof(output.pairId));
    output.keyId = load32(record + 28U);
    output.keyEpoch = load32(record + 32U);
    output.provisionSequence = load32(record + 36U);
    output.recordSequence = load32(record + 40U);
    if (allZero(output.pairId, sizeof(output.pairId)))
        return RevocationDecodeResult::InvalidPairId;
    if (output.keyId == 0U)
        return RevocationDecodeResult::InvalidKeyId;
    if (output.keyEpoch == 0U)
        return RevocationDecodeResult::InvalidEpoch;
    if (output.provisionSequence == 0U)
        return RevocationDecodeResult::InvalidProvisionSequence;
    if (output.recordSequence == 0U)
        return RevocationDecodeResult::InvalidSequence;
    return RevocationDecodeResult::Accepted;
}

bool encodeSessionRevocationRecord(
    const SessionRevocationRecord &revocation,
    uint8_t record[REVOCATION_RECORD_BYTES])
{
    if (record == nullptr || !revocationRecordValid(revocation))
        return false;
    secureZero(record, REVOCATION_RECORD_BYTES);
    std::memcpy(record, REVOCATION_MAGIC, sizeof(REVOCATION_MAGIC));
    store16(record + 8U, REVOCATION_RECORD_VERSION);
    store16(record + 10U, static_cast<uint16_t>(REVOCATION_RECORD_BYTES));
    std::memcpy(record + 12U, revocation.pairId,
                sizeof(revocation.pairId));
    store32(record + 28U, revocation.keyId);
    store32(record + 32U, revocation.keyEpoch);
    store32(record + 36U, revocation.provisionSequence);
    store32(record + 40U, revocation.recordSequence);
    std::memcpy(record + 44U, COMMIT_MARKER, sizeof(COMMIT_MARKER));
    store32(record + 48U, credentialCrc32(record, 48U));
    return true;
}

bool revocationRecordMatchesCredentials(
    const SessionRevocationRecord &revocation,
    const PairCredentials &credentials)
{
    return pairCredentialsValid(credentials) &&
           revocationRecordValid(revocation) &&
           revocation.keyId == credentials.keyId &&
           revocation.keyEpoch == credentials.keyEpoch &&
           revocation.provisionSequence == credentials.provisionSequence &&
           std::memcmp(revocation.pairId, credentials.pairId,
                       sizeof(revocation.pairId)) == 0;
}

GenerationReserveResult planSessionGenerationReservation(
    const PairCredentials &credentials, const uint32_t requested,
    const GenerationSlotState stateA, const SessionGenerationRecord &slotA,
    const GenerationSlotState stateB, const SessionGenerationRecord &slotB,
    SessionGenerationPlan &plan)
{
    plan = {};
    if (!pairCredentialsValid(credentials) || requested == 0U)
        return GenerationReserveResult::InvalidArgument;
    const bool matchA = stateA == GenerationSlotState::Valid &&
        generationRecordMatchesCredentials(slotA, credentials);
    const bool matchB = stateB == GenerationSlotState::Valid &&
        generationRecordMatchesCredentials(slotB, credentials);
    const bool invalidPresent = stateA == GenerationSlotState::Invalid ||
                                stateB == GenerationSlotState::Invalid;
    // A damaged slot could be the newest committed reservation. Falling back
    // to an older valid slot can reissue generations that were already used.
    // Without independent monotonic storage we must stop on this ambiguity.
    if (invalidPresent)
        return GenerationReserveResult::InvalidState;

    if (matchA && matchB)
    {
        if (slotA.recordSequence == slotB.recordSequence &&
            !generationRecordsEqual(slotA, slotB))
            return GenerationReserveResult::InvalidState;
        if ((slotA.recordSequence > slotB.recordSequence &&
             slotA.reservedHigh <= slotB.reservedHigh) ||
            (slotB.recordSequence > slotA.recordSequence &&
             slotB.reservedHigh <= slotA.reservedHigh))
            return GenerationReserveResult::InvalidState;
    }

    const SessionGenerationRecord *current = nullptr;
    bool currentIsA = false;
    if (matchA && (!matchB || slotA.recordSequence >= slotB.recordSequence))
    {
        current = &slotA;
        currentIsA = true;
    }
    else if (matchB)
    {
        current = &slotB;
    }

    const uint32_t currentHigh = current == nullptr ? 0U : current->reservedHigh;
    const uint32_t currentSequence = current == nullptr ? 0U : current->recordSequence;
    if (currentHigh == std::numeric_limits<uint32_t>::max() ||
        currentSequence == std::numeric_limits<uint32_t>::max())
        return GenerationReserveResult::Exhausted;
    const uint32_t remaining = std::numeric_limits<uint32_t>::max() - currentHigh;
    const uint32_t count = requested < remaining ? requested : remaining;
    if (count == 0U)
        return GenerationReserveResult::Exhausted;

    std::memcpy(plan.record.pairId, credentials.pairId,
                sizeof(plan.record.pairId));
    plan.record.keyId = credentials.keyId;
    plan.record.keyEpoch = credentials.keyEpoch;
    plan.record.reservedHigh = currentHigh + count;
    plan.record.recordSequence = currentSequence + 1U;
    plan.reservation.first = currentHigh + 1U;
    plan.reservation.last = plan.record.reservedHigh;
    plan.writeSlotA = current == nullptr || !currentIsA;
    return GenerationReserveResult::Reserved;
}

CredentialLoadResult LittleFSCredentialStore::load(PairCredentials &output)
{
    secureZero(&output, sizeof(output));
#if defined(PLATFORM_ESP32) || defined(PLATFORM_ESP8266)
    File file = LittleFS.open(CREDENTIAL_FILE_PATH, "r");
    if (!file)
        return LittleFS.exists(CREDENTIAL_FILE_PATH)
            ? CredentialLoadResult::ReadFailed
            : CredentialLoadResult::Missing;
    if (file.size() != CREDENTIAL_RECORD_BYTES)
    {
        file.close();
        return CredentialLoadResult::WrongLength;
    }
    uint8_t record[CREDENTIAL_RECORD_BYTES];
    const std::size_t readLength = file.read(record, sizeof(record));
    file.close();
    if (readLength != sizeof(record))
    {
        secureZero(record, sizeof(record));
        return CredentialLoadResult::ReadFailed;
    }
    const CredentialDecodeResult decoded = decodePairCredentials(record, output);
    secureZero(record, sizeof(record));
    return decoded == CredentialDecodeResult::Accepted
        ? CredentialLoadResult::Loaded
        : CredentialLoadResult::InvalidRecord;
#else
    return CredentialLoadResult::BackendUnavailable;
#endif
}

GenerationReserveResult LittleFSSessionGenerationStore::reserve(
    const PairCredentials &credentials, const uint32_t requested,
    SessionGenerationReservation &output)
{
    output = {};
    if (!pairCredentialsValid(credentials) || requested == 0U)
        return GenerationReserveResult::InvalidArgument;
#if defined(PLATFORM_ESP32) || defined(PLATFORM_ESP8266)
    SessionGenerationRecord slotA = {};
    SessionGenerationRecord slotB = {};
    const SlotReadResult resultA = readGenerationSlot(GENERATION_SLOT_A_PATH, slotA);
    const SlotReadResult resultB = readGenerationSlot(GENERATION_SLOT_B_PATH, slotB);
    if (resultA == SlotReadResult::ReadFailed ||
        resultB == SlotReadResult::ReadFailed)
        return GenerationReserveResult::ReadFailed;

    const auto slotState = [](const SlotReadResult result) {
        if (result == SlotReadResult::Valid)
            return GenerationSlotState::Valid;
        if (result == SlotReadResult::Invalid)
            return GenerationSlotState::Invalid;
        return GenerationSlotState::Missing;
    };
    SessionGenerationPlan plan = {};
    const GenerationReserveResult planned = planSessionGenerationReservation(
        credentials, requested, slotState(resultA), slotA,
        slotState(resultB), slotB, plan);
    if (planned != GenerationReserveResult::Reserved)
        return planned;
    const char *target = plan.writeSlotA ? GENERATION_SLOT_A_PATH
                                         : GENERATION_SLOT_B_PATH;
    if (!writeGenerationSlot(target, plan.record))
        return GenerationReserveResult::WriteFailed;
    // Mirror BEFORE exposing the range. If either file subsequently disappears,
    // the surviving committed copy still burns every exposed generation.
    // A crash between writes can burn extra values, but exposes none of them.
    const char *mirror = plan.writeSlotA ? GENERATION_SLOT_B_PATH
                                        : GENERATION_SLOT_A_PATH;
    if (!writeGenerationSlot(mirror, plan.record))
        return GenerationReserveResult::WriteFailed;
    output = plan.reservation;
    return GenerationReserveResult::Reserved;
#else
    static_cast<void>(credentials);
    static_cast<void>(requested);
    return GenerationReserveResult::BackendUnavailable;
#endif
}

RevocationLoadResult LittleFSSessionRevocationStore::load(
    const PairCredentials &credentials)
{
    if (!pairCredentialsValid(credentials))
        return RevocationLoadResult::InvalidArgument;
#if defined(PLATFORM_ESP32) || defined(PLATFORM_ESP8266)
    SessionRevocationRecord slotA = {};
    SessionRevocationRecord slotB = {};
    const SlotReadResult resultA = readRevocationSlot(REVOCATION_SLOT_A_PATH, slotA);
    const SlotReadResult resultB = readRevocationSlot(REVOCATION_SLOT_B_PATH, slotB);
    if (resultA == SlotReadResult::ReadFailed ||
        resultB == SlotReadResult::ReadFailed)
        return RevocationLoadResult::ReadFailed;
    if (resultA == SlotReadResult::Invalid ||
        resultB == SlotReadResult::Invalid)
        return RevocationLoadResult::InvalidState;
    if (resultA == SlotReadResult::Valid && resultB == SlotReadResult::Valid &&
        slotA.recordSequence == slotB.recordSequence &&
        !revocationRecordsEqual(slotA, slotB))
        return RevocationLoadResult::InvalidState;
    const bool revoked =
        (resultA == SlotReadResult::Valid &&
         revocationRecordMatchesCredentials(slotA, credentials)) ||
        (resultB == SlotReadResult::Valid &&
         revocationRecordMatchesCredentials(slotB, credentials));
    secureZero(&slotA, sizeof(slotA));
    secureZero(&slotB, sizeof(slotB));
    return revoked ? RevocationLoadResult::Revoked
                   : RevocationLoadResult::NotRevoked;
#else
    static_cast<void>(credentials);
    return RevocationLoadResult::BackendUnavailable;
#endif
}

RevocationPersistResult LittleFSSessionRevocationStore::revoke(
    const PairCredentials &credentials)
{
    if (!pairCredentialsValid(credentials))
        return RevocationPersistResult::InvalidArgument;
#if defined(PLATFORM_ESP32) || defined(PLATFORM_ESP8266)
    SessionRevocationRecord slotA = {};
    SessionRevocationRecord slotB = {};
    const SlotReadResult resultA = readRevocationSlot(REVOCATION_SLOT_A_PATH, slotA);
    const SlotReadResult resultB = readRevocationSlot(REVOCATION_SLOT_B_PATH, slotB);
    if (resultA == SlotReadResult::ReadFailed ||
        resultB == SlotReadResult::ReadFailed)
        return RevocationPersistResult::ReadFailed;
    if (resultA == SlotReadResult::Invalid ||
        resultB == SlotReadResult::Invalid)
        return RevocationPersistResult::InvalidState;
    if (resultA == SlotReadResult::Valid && resultB == SlotReadResult::Valid &&
        slotA.recordSequence == slotB.recordSequence &&
        !revocationRecordsEqual(slotA, slotB))
        return RevocationPersistResult::InvalidState;
    if (resultA == SlotReadResult::Valid && resultB == SlotReadResult::Valid &&
        revocationRecordsEqual(slotA, slotB) &&
        revocationRecordMatchesCredentials(slotA, credentials))
        return RevocationPersistResult::AlreadyCommitted;

    uint32_t sequence = 0U;
    if (resultA == SlotReadResult::Valid)
        sequence = slotA.recordSequence;
    if (resultB == SlotReadResult::Valid && slotB.recordSequence > sequence)
        sequence = slotB.recordSequence;
    if (sequence == std::numeric_limits<uint32_t>::max())
        return RevocationPersistResult::InvalidState;

    SessionRevocationRecord next = {};
    std::memcpy(next.pairId, credentials.pairId, sizeof(next.pairId));
    next.keyId = credentials.keyId;
    next.keyEpoch = credentials.keyEpoch;
    next.provisionSequence = credentials.provisionSequence;
    next.recordSequence = sequence + 1U;
    const bool writeAFirst = resultA != SlotReadResult::Valid ||
        (resultB == SlotReadResult::Valid &&
         slotA.recordSequence >= slotB.recordSequence);
    const char *first = writeAFirst ? REVOCATION_SLOT_A_PATH
                                    : REVOCATION_SLOT_B_PATH;
    const char *second = writeAFirst ? REVOCATION_SLOT_B_PATH
                                     : REVOCATION_SLOT_A_PATH;
    if (!writeRevocationSlot(first, next) ||
        !writeRevocationSlot(second, next))
        return RevocationPersistResult::WriteFailed;
    return RevocationPersistResult::Committed;
#else
    static_cast<void>(credentials);
    return RevocationPersistResult::BackendUnavailable;
#endif
}

SecureLRSCredentialStore &defaultCredentialStore()
{
    static LittleFSCredentialStore store;
    return store;
}

SessionGenerationStore &defaultSessionGenerationStore()
{
    static LittleFSSessionGenerationStore store;
    return store;
}

SessionRevocationStore &defaultSessionRevocationStore()
{
    static LittleFSSessionRevocationStore store;
    return store;
}

} // namespace securelrs
