// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <atomic>
#include <cstdint>
namespace securelrs {
// Single owner; no waiting/retry in an interrupt. Never reopened during a boot.
// Request closes publication admission immediately. `effective()` means only
// that the existing owner has returned; complete RC-output retirement is
// reported separately by runtimeRevocationEffective(). Hardware queue draining
// is NOT represented here. All readers/writers must obey the ownership contract.
class PublicationGate {
    std::atomic<unsigned> state_{0U}; // bit0: owner; bit1: request
public:
    static_assert(ATOMIC_INT_LOCK_FREE == 2, "Publication gate requires lock-free unsigned atomics");
    bool begin() { unsigned expected=0U; return state_.compare_exchange_strong(expected,1U); }
    void request() { state_.fetch_or(2U); }
    void end() { state_.fetch_and(~1U); } // owner only, exactly once
    bool requested() const { return (state_.load() & 2U)!=0U; }
    bool active() const { return (state_.load() & 1U)!=0U; }
    bool effective() const { return state_.load()==2U; }
};
PublicationGate &runtimePublicationGate();
bool runtimeRevocationEffective();
class PublicationGuard {
    PublicationGate &gate_; bool owned_;
public:
    explicit PublicationGuard(PublicationGate &g):gate_(g),owned_(g.begin()){}
    ~PublicationGuard(){if(owned_)gate_.end();}
    PublicationGuard(const PublicationGuard&)=delete;
    PublicationGuard& operator=(const PublicationGuard&)=delete;
    explicit operator bool() const { return owned_; }
};
}
