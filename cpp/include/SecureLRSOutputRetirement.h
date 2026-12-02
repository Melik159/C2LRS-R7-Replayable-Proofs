// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "SecureLRSPublication.h"

#include <atomic>

namespace securelrs {

// Boot-local retirement barrier for receiver command outputs.
//
// PublicationGate closes admission and waits for an already admitted software
// publisher to return.  This second barrier records that the receiver task has
// also invalidated the project-owned ChannelData/pending-notification state and
// has invoked the software failsafe output path.  Hardware UART/RMT/PWM effects
// after their driver API returns are deliberately outside this software state.
class RcOutputRetirement {
    static constexpr unsigned Requested = 1U;
    static constexpr unsigned Retired = 2U;
    std::atomic<unsigned> state_{0U};

public:
    static_assert(ATOMIC_INT_LOCK_FREE == 2,
                  "RC output retirement requires lock-free unsigned atomics");

    void request()
    {
        state_.fetch_or(Requested, std::memory_order_seq_cst);
    }

    bool requested() const
    {
        return (state_.load(std::memory_order_seq_cst) & Requested) != 0U;
    }

    bool retired() const
    {
        return state_.load(std::memory_order_seq_cst) ==
               (Requested | Retired);
    }

    bool pending(const PublicationGate &publication) const
    {
        return state_.load(std::memory_order_seq_cst) == Requested &&
               publication.effective();
    }

    bool complete(const PublicationGate &publication)
    {
        if (!publication.effective())
            return false;
        unsigned expected = Requested;
        if (state_.compare_exchange_strong(expected, Requested | Retired,
                                           std::memory_order_seq_cst,
                                           std::memory_order_seq_cst))
            return true;
        return expected == (Requested | Retired);
    }

    bool effective(const PublicationGate &publication) const
    {
        return retired() && publication.effective();
    }
};

} // namespace securelrs
