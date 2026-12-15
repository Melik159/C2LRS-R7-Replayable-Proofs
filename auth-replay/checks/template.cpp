// SPDX-License-Identifier: Apache-2.0
// Host-only verification harness. No radio, key material, wire I/O or drivers.
// Source fragments are inserted from the unmodified public repository at replay.
// Avoid any dependency on the host's (potentially 64-bit-only) system headers.
namespace std { typedef decltype(sizeof(0)) size_t; }
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;
#define UINT32_MAX 4294967295U
static_assert(sizeof(uint8_t)==1 && __CHAR_BIT__==8, "octets");
#ifdef CHECK_WORD
static_assert(sizeof(void*) * 8 == CHECK_WORD && sizeof(std::size_t) == sizeof(void*),
              "unexpected word size");
#endif

extern unsigned int nondet_uint();
extern bool nondet_bool();
extern "C" void __ESBMC_assert(bool, const char *);

namespace replay_check {

// @HEADER_CONSTANTS@
// @ENUM_DECLS@

unsigned lookups;
uint32_t queried;
uint8_t answer[8];
bool available;

struct Session {
    uint32_t receiveExpected_;
    Role role_;
    bool inbound, established, permitted;
    bool directionIsInbound(Direction) const { return inbound; }
    bool canAcceptCommand() const { return permitted; }
    bool isEstablished() const { return established; }
    // Any result is allowed for the sole lookup performed by a call.
    bool calculatePacketTag(const uint8_t *, Direction, uint32_t c, uint8_t *out) const {
        ++lookups;
        __ESBMC_assert(lookups == 1, "C01 at most one authentication query");
        queried = c;
        for (unsigned j = 0; j < 8; ++j) out[j] = answer[j];
        return available;
    }
    static void wipe(void *, std::size_t);
    static bool constantTimeEqual(const uint8_t *, const uint8_t *, std::size_t);
    VerifyResult verifyPacket(const uint8_t *, Direction);
};

// @METHODS@

void check() {
    static_assert(sizeof(uint32_t)==4 && sizeof(uint64_t)==8, "widths");
    Session s;
    const uint32_t n = nondet_uint();
    s.receiveExpected_ = n;
    const bool receiver = nondet_bool();
    s.role_ = receiver ? Role::Receiver : Role::Transmitter;
    s.inbound = nondet_bool();
    s.established = nondet_bool();
    s.permitted = nondet_bool();
    const bool present = nondet_bool();
    const Direction direction = nondet_bool() ? Direction::Uplink : Direction::Downlink;
    uint8_t data[15];
    for (unsigned j = 0; j < 15; ++j)
        data[j] = static_cast<uint8_t>(nondet_uint());
    available = nondet_bool();
    bool equal = true;
    for (unsigned j = 0; j < 8; ++j) {
        answer[j] = static_cast<uint8_t>(nondet_uint());
        if (data[j+7] != answer[j]) equal = false;
    }

    // Independent direct specification. Widen before computing the candidate.
    const uint64_t r = static_cast<uint64_t>(data[0]) / 4;
    const uint64_t d = (r + 64 - (n % 64)) % 64;
    const uint64_t c = static_cast<uint64_t>(n) + d;
    const bool ready = present && s.inbound && (s.established || (receiver && s.permitted));
    const bool query = ready && data[0] % 4 != 3 && d < 32 && c < 4294967295ULL;
    const bool shouldAccept = query && available && equal;

    lookups = 0;
    queried = 0;
    const VerifyResult result = s.verifyPacket(present ? data : nullptr, direction);
    const bool ok = result == VerifyResult::Accepted;
    __ESBMC_assert(lookups == (query ? 1u : 0u), "C02 exact domain of the query");
    __ESBMC_assert(!query || c == queried, "C03 query uses the full mathematical counter");
    __ESBMC_assert(ok == shouldAccept, "C04 acceptance iff specification");
    __ESBMC_assert(ok || s.receiveExpected_ == n, "C05 rejection preserves state");
    __ESBMC_assert(!ok || s.receiveExpected_ == c + 1, "C06 accepted next state");
    __ESBMC_assert(!ok || n < s.receiveExpected_, "C07 no accepted wrap or stall");
    __ESBMC_assert(!ok || (available && equal), "C08 successful comparison required");
    // @CONTROL@
}

} // namespace replay_check
int main() { replay_check::check(); return 0; }
