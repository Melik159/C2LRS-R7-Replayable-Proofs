// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0
#include "SecureLRSSecurityPolicy.h"
namespace securelrs {
bool authorizationDeadlineReached(uint32_t now, uint32_t last, uint32_t timeout)
{
    // Clock subtraction is modular. Caller must observe at least once per wrap.
    return timeout == 0U || timeout >= 0x80000000U ||
           static_cast<uint32_t>(now - last) >= timeout;
}
bool reservationAboveAnchor(uint32_t first, uint32_t last, uint32_t floor)
{
    return first > floor && first <= last;
}
GenerationReserveResult AnchoredSessionGenerationStore::reserve(
    const PairCredentials &credentials, uint32_t count,
    SessionGenerationReservation &output)
{
    output = {};
    uint32_t floor = 0U;
    if (!pairCredentialsValid(credentials) || count == 0U)
        return GenerationReserveResult::InvalidArgument;
    if (!anchor_.read(credentials, floor))
        return GenerationReserveResult::InvalidState;
    SessionGenerationReservation candidate = {};
    const auto result = store_.reserve(credentials, count, candidate);
    if (result != GenerationReserveResult::Reserved)
        return result;
    if (!reservationAboveAnchor(candidate.first, candidate.last, floor))
        return GenerationReserveResult::InvalidState;
    // A crash after this commit burns the range. It never exposes a range
    // before the independent anchor has durably advanced.
    if (!anchor_.advance(credentials, floor, candidate.last))
        return GenerationReserveResult::WriteFailed;
    uint32_t confirmed = 0U;
    if (!anchor_.read(credentials, confirmed) || confirmed != candidate.last)
        return GenerationReserveResult::InvalidState;
    output = candidate;
    return GenerationReserveResult::Reserved;
}
} // namespace securelrs
