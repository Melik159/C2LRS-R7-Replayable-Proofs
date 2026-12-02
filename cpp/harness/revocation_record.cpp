// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#include "SecureLRSCredentialStore.h"

uint32_t nondet_uint();

int main()
{
    using namespace securelrs;

    SessionRevocationRecord input = {};
    input.pairId[0] = 1U;
    input.keyId = nondet_uint();
    input.keyEpoch = nondet_uint();
    input.provisionSequence = nondet_uint();
    input.recordSequence = nondet_uint();
    __ESBMC_assume(input.keyId > 0U);
    __ESBMC_assume(input.keyEpoch > 0U);
    __ESBMC_assume(input.provisionSequence > 0U);
    __ESBMC_assume(input.recordSequence > 0U);

    uint8_t encoded[REVOCATION_RECORD_BYTES] = {};
    __ESBMC_assert(encodeSessionRevocationRecord(input, encoded),
                   "R7S01 every valid record encodes");
    SessionRevocationRecord decoded = {};
    __ESBMC_assert(decodeSessionRevocationRecord(encoded, decoded) ==
                       RevocationDecodeResult::Accepted,
                   "R7S02 encoded record decodes");
    __ESBMC_assert(decoded.keyId == input.keyId &&
                       decoded.keyEpoch == input.keyEpoch &&
                       decoded.provisionSequence == input.provisionSequence &&
                       decoded.recordSequence == input.recordSequence,
                   "R7S03 record identity and sequence round trip");

    encoded[12] ^= 1U;
    __ESBMC_assert(decodeSessionRevocationRecord(encoded, decoded) ==
                       RevocationDecodeResult::InvalidChecksum,
                   "R7S04 single-bit identity corruption is rejected");
}
