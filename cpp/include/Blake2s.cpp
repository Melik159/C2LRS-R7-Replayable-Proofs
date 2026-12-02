// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#include "Blake2s.h"

#include <cstring>

namespace securelrs {
namespace {

constexpr uint32_t IV[8] = {
    0x6A09E667U, 0xBB67AE85U, 0x3C6EF372U, 0xA54FF53AU,
    0x510E527FU, 0x9B05688CU, 0x1F83D9ABU, 0x5BE0CD19U
};

constexpr uint8_t SIGMA[10][16] = {
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,15},
    {14,10, 4, 8, 9,15,13, 6, 1,12, 0, 2,11, 7, 5, 3},
    {11, 8,12, 0, 5, 2,15,13,10,14, 3, 6, 7, 1, 9, 4},
    { 7, 9, 3, 1,13,12,11,14, 2, 6, 5,10, 4, 0,15, 8},
    { 9, 0, 5, 7, 2, 4,10,15,14, 1,11,12, 6, 8, 3,13},
    { 2,12, 6,10, 0,11, 8, 3, 4,13, 7, 5,15,14, 1, 9},
    {12, 5, 1,15,14,13, 4,10, 0, 7, 6, 3, 9, 2, 8,11},
    {13,11, 7,14,12, 1, 3, 9, 5, 0,15, 4, 8, 6, 2,10},
    { 6,15,14, 9,11, 3, 0, 8,12, 2,13, 7, 1, 4,10, 5},
    {10, 2, 8, 4, 7, 6, 1, 5,15,11, 9,14, 3,12,13, 0}
};

inline uint32_t rotateRight(const uint32_t value, const unsigned bits)
{
    return (value >> bits) | (value << (32U - bits));
}

inline uint32_t load32(const uint8_t *input)
{
    return static_cast<uint32_t>(input[0]) |
           (static_cast<uint32_t>(input[1]) << 8U) |
           (static_cast<uint32_t>(input[2]) << 16U) |
           (static_cast<uint32_t>(input[3]) << 24U);
}

inline void store32(uint8_t *output, const uint32_t value)
{
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8U);
    output[2] = static_cast<uint8_t>(value >> 16U);
    output[3] = static_cast<uint8_t>(value >> 24U);
}

void secureZero(void *data, const std::size_t length)
{
    volatile uint8_t *cursor = static_cast<volatile uint8_t *>(data);
    for (std::size_t index = 0U; index < length; ++index)
        cursor[index] = 0U;
}

bool incrementCounter(Blake2sState &state, const uint32_t amount)
{
    if (amount > UINT32_MAX - state.t[0])
    {
        if (state.t[1] == UINT32_MAX)
            return false;
        ++state.t[1];
    }
    state.t[0] += amount;
    return true;
}

bool stateActive(const Blake2sState &state)
{
    return state.digestLength != 0U &&
           state.digestLength <= BLAKE2S_MAX_DIGEST_BYTES &&
           state.bufferLength <= BLAKE2S_BLOCK_BYTES &&
           state.f[0] == 0U && state.f[1] == 0U;
}

inline void mix(uint32_t v[16], const unsigned a, const unsigned b,
                const unsigned c, const unsigned d,
                const uint32_t x, const uint32_t y)
{
    v[a] = v[a] + v[b] + x;
    v[d] = rotateRight(v[d] ^ v[a], 16U);
    v[c] += v[d];
    v[b] = rotateRight(v[b] ^ v[c], 12U);
    v[a] = v[a] + v[b] + y;
    v[d] = rotateRight(v[d] ^ v[a], 8U);
    v[c] += v[d];
    v[b] = rotateRight(v[b] ^ v[c], 7U);
}

void compress(Blake2sState &state, const uint8_t block[BLAKE2S_BLOCK_BYTES])
{
    uint32_t message[16];
    uint32_t v[16];

    for (unsigned i = 0; i < 16U; ++i)
        message[i] = load32(block + (i * 4U));
    for (unsigned i = 0; i < 8U; ++i)
    {
        v[i] = state.h[i];
        v[i + 8U] = IV[i];
    }
    v[12] ^= state.t[0];
    v[13] ^= state.t[1];
    v[14] ^= state.f[0];
    v[15] ^= state.f[1];

    for (unsigned round = 0; round < 10U; ++round)
    {
        const uint8_t *s = SIGMA[round];
        mix(v, 0, 4,  8, 12, message[s[0]],  message[s[1]]);
        mix(v, 1, 5,  9, 13, message[s[2]],  message[s[3]]);
        mix(v, 2, 6, 10, 14, message[s[4]],  message[s[5]]);
        mix(v, 3, 7, 11, 15, message[s[6]],  message[s[7]]);
        mix(v, 0, 5, 10, 15, message[s[8]],  message[s[9]]);
        mix(v, 1, 6, 11, 12, message[s[10]], message[s[11]]);
        mix(v, 2, 7,  8, 13, message[s[12]], message[s[13]]);
        mix(v, 3, 4,  9, 14, message[s[14]], message[s[15]]);
    }

    for (unsigned i = 0; i < 8U; ++i)
        state.h[i] ^= v[i] ^ v[i + 8U];

    secureZero(message, sizeof(message));
    secureZero(v, sizeof(v));
}

} // namespace

bool blake2sInit(Blake2sState &state, const std::size_t digestLength,
                 const uint8_t *key, const std::size_t keyLength)
{
    secureZero(&state, sizeof(state));
    if (digestLength == 0U || digestLength > BLAKE2S_MAX_DIGEST_BYTES ||
        keyLength > BLAKE2S_MAX_KEY_BYTES || (keyLength != 0U && key == nullptr))
        return false;

    for (unsigned i = 0; i < 8U; ++i)
        state.h[i] = IV[i];
    state.h[0] ^= 0x01010000U ^
                  (static_cast<uint32_t>(keyLength) << 8U) ^
                  static_cast<uint32_t>(digestLength);
    state.digestLength = digestLength;

    if (keyLength != 0U)
    {
        uint8_t block[BLAKE2S_BLOCK_BYTES] = {0};
        std::memcpy(block, key, keyLength);
        const bool ok = blake2sUpdate(state, block, sizeof(block));
        secureZero(block, sizeof(block));
        if (!ok)
            secureZero(&state, sizeof(state));
        return ok;
    }
    return true;
}

bool blake2sUpdate(Blake2sState &state, const uint8_t *data,
                   std::size_t dataLength)
{
    if (!stateActive(state))
    {
        secureZero(&state, sizeof(state));
        return false;
    }
    if (dataLength != 0U && data == nullptr)
        return false;
    if (dataLength == 0U)
        return true;

    const std::size_t left = state.bufferLength;
    const std::size_t fill = BLAKE2S_BLOCK_BYTES - left;

    if (dataLength > fill)
    {
        std::memcpy(state.buffer + left, data, fill);
        state.bufferLength = 0U;
        if (!incrementCounter(state, BLAKE2S_BLOCK_BYTES))
        {
            secureZero(&state, sizeof(state));
            return false;
        }
        compress(state, state.buffer);
        data += fill;
        dataLength -= fill;

        while (dataLength > BLAKE2S_BLOCK_BYTES)
        {
            if (!incrementCounter(state, BLAKE2S_BLOCK_BYTES))
            {
                secureZero(&state, sizeof(state));
                return false;
            }
            compress(state, data);
            data += BLAKE2S_BLOCK_BYTES;
            dataLength -= BLAKE2S_BLOCK_BYTES;
        }
    }

    std::memcpy(state.buffer + state.bufferLength, data, dataLength);
    state.bufferLength += dataLength;
    return true;
}

bool blake2sFinal(Blake2sState &state, uint8_t *digest,
                  const std::size_t digestLength)
{
    if (!stateActive(state))
    {
        secureZero(&state, sizeof(state));
        return false;
    }
    if (digest == nullptr || digestLength < state.digestLength)
        return false;

    if (!incrementCounter(state, static_cast<uint32_t>(state.bufferLength)))
    {
        secureZero(&state, sizeof(state));
        return false;
    }
    state.f[0] = 0xFFFFFFFFU;
    std::memset(state.buffer + state.bufferLength, 0,
                BLAKE2S_BLOCK_BYTES - state.bufferLength);
    compress(state, state.buffer);

    uint8_t fullDigest[BLAKE2S_MAX_DIGEST_BYTES];
    for (unsigned i = 0; i < 8U; ++i)
        store32(fullDigest + (i * 4U), state.h[i]);
    std::memcpy(digest, fullDigest, state.digestLength);

    secureZero(fullDigest, sizeof(fullDigest));
    secureZero(&state, sizeof(state));
    return true;
}

bool blake2s(uint8_t *digest, const std::size_t digestLength,
             const uint8_t *key, const std::size_t keyLength,
             const uint8_t *data, const std::size_t dataLength)
{
    Blake2sState state;
    if (!blake2sInit(state, digestLength, key, keyLength) ||
        !blake2sUpdate(state, data, dataLength) ||
        !blake2sFinal(state, digest, digestLength))
    {
        secureZero(&state, sizeof(state));
        return false;
    }
    return true;
}

} // namespace securelrs
