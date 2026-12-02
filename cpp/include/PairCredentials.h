// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>

namespace securelrs {

constexpr std::size_t PAIR_ID_BYTES = 16U;
constexpr std::size_t PAIR_KEY_BYTES = 16U;
constexpr std::size_t CREDENTIAL_RECORD_BYTES = 64U;
constexpr uint16_t CREDENTIAL_FORMAT_VERSION = 2U;

enum class CredentialDecodeResult : uint8_t {
    Accepted = 0U,
    NullInput,
    InvalidMagic,
    InvalidVersion,
    InvalidSize,
    InvalidPairId,
    InvalidKeyId,
    InvalidEpoch,
    InvalidSequence,
    InvalidKey,
    InvalidCommitMarker,
    InvalidChecksum
};

struct PairCredentials {
    uint16_t formatVersion;
    uint8_t pairId[PAIR_ID_BYTES];
    uint32_t keyId;
    uint32_t keyEpoch;
    uint32_t provisionSequence;
    uint8_t key[PAIR_KEY_BYTES];
};

CredentialDecodeResult decodePairCredentials(
    const uint8_t record[CREDENTIAL_RECORD_BYTES], PairCredentials &output);
bool pairCredentialsValid(const PairCredentials &credentials);
bool encodePairCredentials(const PairCredentials &credentials,
                           uint8_t record[CREDENTIAL_RECORD_BYTES]);
uint32_t credentialCrc32(const uint8_t *data, std::size_t length);

} // namespace securelrs
