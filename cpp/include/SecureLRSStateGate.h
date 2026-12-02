// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "SecureLRSPublication.h"
#include <atomic>

namespace securelrs {
// Non-waiting ownership for every access to the runtime's non-atomic state.
// Failure means retry/drop, never permission to access the protected object.
// Hardware lock-freedom and ISR/IRAM timing remain platform obligations.
class RuntimeStateGate {
    std::atomic<unsigned> held_{0U};
public:
    static_assert(ATOMIC_INT_LOCK_FREE == 2,
                  "Runtime state requires lock-free unsigned atomics");
    bool begin() { unsigned expected = 0U; return held_.compare_exchange_strong(expected, 1U); }
    void end() { held_.store(0U); } // exactly once, owner only
    bool active() const { return held_.load() != 0U; }
};
class RuntimeStateGuard {
    RuntimeStateGate &gate_;
    bool owned_;
public:
    explicit RuntimeStateGuard(RuntimeStateGate &gate) : gate_(gate), owned_(gate.begin()) {}
    ~RuntimeStateGuard() { if (owned_) gate_.end(); }
    explicit operator bool() const { return owned_; }
    RuntimeStateGuard(const RuntimeStateGuard &) = delete;
    RuntimeStateGuard &operator=(const RuntimeStateGuard &) = delete;
};

// Mutation owns state first, then publication. Because both acquisitions are
// non-waiting, inverse-order readers fail closed instead of deadlocking.
// Cleanup may bypass publication admission only after revocation is effective,
// when the sticky publication gate excludes every owner and future admission.
class RuntimeWriteGuard {
    RuntimeStateGuard state_;
    PublicationGate &publication_;
    bool publicationOwned_ = false;
    bool allowed_ = false;
public:
    RuntimeWriteGuard(RuntimeStateGate &state, PublicationGate &publication,
                      const bool cleanup = false)
        : state_(state), publication_(publication) {
        if (!state_) return;
        publicationOwned_ = publication_.begin();
        allowed_ = publicationOwned_ || (cleanup && publication_.effective());
    }
    ~RuntimeWriteGuard() { if (publicationOwned_) publication_.end(); }
    explicit operator bool() const { return allowed_; }
    RuntimeWriteGuard(const RuntimeWriteGuard &) = delete;
    RuntimeWriteGuard &operator=(const RuntimeWriteGuard &) = delete;
};
} // namespace securelrs
