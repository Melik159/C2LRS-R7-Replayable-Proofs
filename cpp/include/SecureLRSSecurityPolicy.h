// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "SecureLRSCredentialStore.h"
namespace securelrs {
// R4 product objective: close RX publication within 100 ms of silence.
// The remaining 25 ms is an UNVERIFIED scheduling/IRQ budget, not a measurement.
constexpr uint32_t AUTHORIZATION_SILENCE_MS = 75U;
constexpr uint32_t AUTHORIZATION_REACTION_OBJECTIVE_MS = 100U;
bool authorizationDeadlineReached(uint32_t now, uint32_t last, uint32_t timeout);
bool reservationAboveAnchor(uint32_t first, uint32_t last, uint32_t floor);

// Implementations must bind the floor to the full credential identity, retain
// it across power failure and rollback, and atomically advance before returning.
// This interface is NOT a flash CRC, secure boot, or a hardware implementation.
class GenerationAnchor {
public:
    virtual ~GenerationAnchor() {}
    virtual bool read(const PairCredentials &, uint32_t &floor) = 0;
    virtual bool advance(const PairCredentials &, uint32_t expected,
                         uint32_t next) = 0;
};
class AnchoredSessionGenerationStore final : public SessionGenerationStore {
public:
    AnchoredSessionGenerationStore(SessionGenerationStore &store, GenerationAnchor &anchor)
        : store_(store), anchor_(anchor) {}
    GenerationReserveResult reserve(const PairCredentials &, uint32_t,
                                    SessionGenerationReservation &) override;
private:
    SessionGenerationStore &store_;
    GenerationAnchor &anchor_;
};
} // namespace securelrs
