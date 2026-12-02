// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

// The production integration translation unit is included directly.  This is
// not a rewritten runtime.  Platform storage and cryptographic function bodies
// remain outside this harness; the exercised functions are the actual R7
// request, barrier completion and persistence-service bodies.

#define SECURELRS_TESTING 1
#include "PairCredentials.cpp"
#include "SecureLRSIntegration.cpp"

bool nondet_bool();

namespace securelrs {

class HarnessRevocationStore final : public SessionRevocationStore {
public:
    bool fail = false;
    unsigned calls = 0U;

    RevocationLoadResult load(const PairCredentials &) override
    {
        return RevocationLoadResult::NotRevoked;
    }

    RevocationPersistResult revoke(const PairCredentials &) override
    {
        ++calls;
        return fail ? RevocationPersistResult::WriteFailed
                    : RevocationPersistResult::Committed;
    }
};

} // namespace securelrs

int main()
{
    using namespace securelrs;

    HarnessRevocationStore store;
    store.fail = nondet_bool();
    configured.store(true, std::memory_order_seq_cst);
    revoked.store(false, std::memory_order_seq_cst);
    serviceBusy.store(false, std::memory_order_seq_cst);
    reservationPending.store(false, std::memory_order_seq_cst);
    invalidationPending.store(false, std::memory_order_seq_cst);
    activeRevocationStore = &store;
    activeCredentials.formatVersion = CREDENTIAL_FORMAT_VERSION;
    activeCredentials.pairId[0] = 1U;
    activeCredentials.keyId = 1U;
    activeCredentials.keyEpoch = 1U;
    activeCredentials.provisionSequence = 1U;
    activeCredentials.key[0] = 1U;
    setPersistenceStatus(RevocationPersistenceStatus::Clear);

    const bool first = runtimeRequestRevocation();
    __ESBMC_assert(first, "R7C01 first request changes authorization state");
    __ESBMC_assert(runtimeRevoked(), "R7C02 revocation latch is sticky");
    __ESBMC_assert(!runtimeOperational(),
                   "R7C03 request closes runtime admission");
    __ESBMC_assert(!publicationGate.begin(),
                   "R7C04 request closes publication admission");
    __ESBMC_assert(runtimeRevocationPersistenceStatus() ==
                       RevocationPersistenceStatus::Pending,
                   "R7C05 configured request requires persistence");
    __ESBMC_assert(!runtimeRevocationEffective(),
                   "R7C06 request alone is not effective");

    __ESBMC_assert(runtimeCompleteRevocationOutputs(),
                   "R7C07 quiesced software outputs can retire");
    __ESBMC_assert(runtimeRevocationOutputsRetired(),
                   "R7C08 output retirement is observable");
    __ESBMC_assert(!runtimeRevocationEffective(),
                   "R7C09 persistence cannot be overtaken");

    const bool serviceResult = runtimeService();
    __ESBMC_assert(!serviceResult,
                   "R7C10 revocation service never reopens a session");
    __ESBMC_assert(store.calls == 1U,
                   "R7C11 persistence is attempted exactly once");
    __ESBMC_assert(!runtimeOperational(),
                   "R7C12 service remains fail closed");
    if (store.fail)
    {
        __ESBMC_assert(runtimeRevocationPersistenceStatus() ==
                           RevocationPersistenceStatus::Failed,
                       "R7C13 persistence failure is explicit");
        __ESBMC_assert(!runtimeRevocationEffective(),
                       "R7C14 persistence failure is not acknowledged effective");
    }
    else
    {
        __ESBMC_assert(runtimeRevocationPersistenceStatus() ==
                           RevocationPersistenceStatus::Committed,
                       "R7C15 successful persistence is committed");
        __ESBMC_assert(runtimeRevocationEffective(),
                       "R7C16 retired and committed revocation is effective");
    }

    __ESBMC_assert(!runtimeRequestRevocation(),
                   "R7C17 duplicate request is idempotent");
}
