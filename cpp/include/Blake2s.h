// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>

namespace securelrs {

constexpr std::size_t BLAKE2S_BLOCK_BYTES = 64U;
constexpr std::size_t BLAKE2S_MAX_DIGEST_BYTES = 32U;
constexpr std::size_t BLAKE2S_MAX_KEY_BYTES = 32U;

struct Blake2sState {
    uint32_t h[8];
    uint32_t t[2];
    uint32_t f[2];
    uint8_t buffer[BLAKE2S_BLOCK_BYTES];
    std::size_t bufferLength;
    std::size_t digestLength;
};

bool blake2sInit(Blake2sState &state, std::size_t digestLength,
                 const uint8_t *key, std::size_t keyLength);
bool blake2sUpdate(Blake2sState &state, const uint8_t *data,
                   std::size_t dataLength);
bool blake2sFinal(Blake2sState &state, uint8_t *digest,
                  std::size_t digestLength);
bool blake2s(uint8_t *digest, std::size_t digestLength,
             const uint8_t *key, std::size_t keyLength,
             const uint8_t *data, std::size_t dataLength);

} // namespace securelrs

