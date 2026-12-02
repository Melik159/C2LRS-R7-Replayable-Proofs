// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#include "PairCredentials.h"

#include <cstring>

namespace securelrs {
namespace {

constexpr uint8_t MAGIC[8] = {'S', 'L', 'R', 'S', 'V', '2', 'C', 0U};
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

CredentialDecodeResult validate(const PairCredentials &credentials)
{
    if (credentials.formatVersion != CREDENTIAL_FORMAT_VERSION)
        return CredentialDecodeResult::InvalidVersion;
    if (allZero(credentials.pairId, sizeof(credentials.pairId)))
        return CredentialDecodeResult::InvalidPairId;
    if (credentials.keyId == 0U)
        return CredentialDecodeResult::InvalidKeyId;
    if (credentials.keyEpoch == 0U)
        return CredentialDecodeResult::InvalidEpoch;
    if (credentials.provisionSequence < credentials.keyEpoch)
        return CredentialDecodeResult::InvalidSequence;
    if (allZero(credentials.key, sizeof(credentials.key)))
        return CredentialDecodeResult::InvalidKey;
    return CredentialDecodeResult::Accepted;
}

} // namespace

bool pairCredentialsValid(const PairCredentials &credentials)
{
    return validate(credentials) == CredentialDecodeResult::Accepted;
}

uint32_t credentialCrc32(const uint8_t *data, const std::size_t length)
{
    if (data == nullptr)
        return 0U;
    uint32_t crc = 0xFFFFFFFFU;
    for (std::size_t index = 0U; index < length; ++index)
    {
        crc ^= data[index];
        for (uint8_t bit = 0U; bit < 8U; ++bit)
        {
            const uint32_t mask = 0U - (crc & 1U);
            crc = (crc >> 1U) ^ (0xEDB88320U & mask);
        }
    }
    return crc ^ 0xFFFFFFFFU;
}

CredentialDecodeResult decodePairCredentials(
    const uint8_t record[CREDENTIAL_RECORD_BYTES], PairCredentials &output)
{
    secureZero(&output, sizeof(output));
    if (record == nullptr)
        return CredentialDecodeResult::NullInput;
    if (std::memcmp(record, MAGIC, sizeof(MAGIC)) != 0)
        return CredentialDecodeResult::InvalidMagic;
    if (load16(record + 8U) != CREDENTIAL_FORMAT_VERSION)
        return CredentialDecodeResult::InvalidVersion;
    if (load16(record + 10U) != CREDENTIAL_RECORD_BYTES)
        return CredentialDecodeResult::InvalidSize;
    if (std::memcmp(record + 56U, COMMIT_MARKER, sizeof(COMMIT_MARKER)) != 0)
        return CredentialDecodeResult::InvalidCommitMarker;
    if (credentialCrc32(record, 60U) != load32(record + 60U))
        return CredentialDecodeResult::InvalidChecksum;

    output.formatVersion = load16(record + 8U);
    std::memcpy(output.pairId, record + 12U, sizeof(output.pairId));
    output.keyId = load32(record + 28U);
    output.keyEpoch = load32(record + 32U);
    output.provisionSequence = load32(record + 36U);
    std::memcpy(output.key, record + 40U, sizeof(output.key));
    const CredentialDecodeResult result = validate(output);
    if (result != CredentialDecodeResult::Accepted)
        secureZero(&output, sizeof(output));
    return result;
}

bool encodePairCredentials(const PairCredentials &credentials,
                           uint8_t record[CREDENTIAL_RECORD_BYTES])
{
    if (record == nullptr ||
        validate(credentials) != CredentialDecodeResult::Accepted)
        return false;
    std::memset(record, 0, CREDENTIAL_RECORD_BYTES);
    std::memcpy(record, MAGIC, sizeof(MAGIC));
    store16(record + 8U, CREDENTIAL_FORMAT_VERSION);
    store16(record + 10U,
            static_cast<uint16_t>(CREDENTIAL_RECORD_BYTES));
    std::memcpy(record + 12U, credentials.pairId,
                sizeof(credentials.pairId));
    store32(record + 28U, credentials.keyId);
    store32(record + 32U, credentials.keyEpoch);
    store32(record + 36U, credentials.provisionSequence);
    std::memcpy(record + 40U, credentials.key, sizeof(credentials.key));
    std::memcpy(record + 56U, COMMIT_MARKER, sizeof(COMMIT_MARKER));
    store32(record + 60U, credentialCrc32(record, 60U));
    return true;
}

} // namespace securelrs
