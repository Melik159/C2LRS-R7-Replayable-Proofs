// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

// Multi-step contract using the actual publication and output-retirement
// classes.  The output booleans are the abstraction boundary documented in
// LEAN_CPP_REFINEMENT_R7.md; production helper bodies are exercised separately
// by the extracted-source and sanitizer controls.

#include "SecureLRSOutputRetirement.h"

bool nondet_bool();

int main()
{
    using namespace securelrs;

    PublicationGate publication;
    RcOutputRetirement retirement;
    bool sessionAuthorized = true;
    bool channelValid = nondet_bool();
    bool serial0Pending = nondet_bool();
    bool serial1Pending = nondet_bool();
    bool pwmPending = nondet_bool();
    bool persisted = false;
    bool persistenceFailed = false;
    unsigned handoffs = 0U;

    const bool ownerInitially = nondet_bool();
    bool owner = ownerInitially && publication.begin();

    publication.request();
    retirement.request();
    sessionAuthorized = false;

    __ESBMC_assert(!publication.begin(),
                   "R7R01 request closes every new publication");
    __ESBMC_assert(!sessionAuthorized,
                   "R7R02 request denies the modeled session");
    __ESBMC_assert(!retirement.effective(publication),
                   "R7R03 request is not retirement");

    if (owner)
    {
        __ESBMC_assert(!retirement.complete(publication),
                       "R7R04 an earlier owner must release first");
        publication.end();
        owner = false;
    }

    const bool serial0Ok = nondet_bool();
    const bool serial1Ok = nondet_bool();
    const bool pwmOk = nondet_bool();
    channelValid = false;
    if (serial0Ok)
        serial0Pending = false;
    if (serial1Ok)
        serial1Pending = false;
    if (pwmOk)
        pwmPending = false;

    const bool allOutputsRetired =
        serial0Ok && serial1Ok && pwmOk && !channelValid && !serial0Pending &&
        !serial1Pending && !pwmPending;
    const bool completed = allOutputsRetired && retirement.complete(publication);

    __ESBMC_assert(!completed || retirement.effective(publication),
                   "R7R05 output acknowledgement refines retirement");
    __ESBMC_assert(!retirement.effective(publication) || allOutputsRetired,
                   "R7R06 effective output state has no software pending output");

    if (retirement.effective(publication))
    {
        const bool storeOk = nondet_bool();
        if (storeOk)
            persisted = true;
        else
            persistenceFailed = true;
    }

    const bool effective = retirement.effective(publication) && persisted;
    __ESBMC_assert(!persistenceFailed || !effective,
                   "R7R07 failed persistence is not effective");
    __ESBMC_assert(!effective ||
                       (!sessionAuthorized && !channelValid &&
                        !serial0Pending && !serial1Pending && !pwmPending),
                   "R7R08 effective state preserves authorization denial");

    if (effective)
    {
        const unsigned before = handoffs;
        if (publication.begin())
            ++handoffs;
        __ESBMC_assert(handoffs == before,
                       "R7R09 no software handoff after effective revocation");
    }
}
