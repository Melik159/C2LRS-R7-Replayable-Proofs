// SPDX-License-Identifier: Apache-2.0
// The replay tool inserts aliases, constants and enums from the pinned input.
// @PRELUDE@
// @SOURCE_CONSTANTS@

struct Blake2sState { unsigned stage; };
unsigned failure;
unsigned calls;
uint32_t referenceCounter;
uint8_t referenceHeader[7];
const uint8_t* referenceKey;
uint8_t referenceDirection;
uint8_t* referenceOut;

bool blake2sInit(Blake2sState &s, std::size_t outlen, const uint8_t* key,
                 std::size_t keylen) {
    s.stage = 0;
    ++calls;
    __ESBMC_assert(outlen == 8 && keylen == 32 && key == referenceKey,
                   "B01 key selection and sizes");
    return failure != 1;
}

// A tracer checks the data presented to the primitive, not its internal rounds.
bool blake2sUpdate(Blake2sState &s, const uint8_t *v, std::size_t n) {
    ++calls;
    ++s.stage;
    switch(s.stage) {
    case 1:
        __ESBMC_assert(v == DOMAIN_PACKET && n == sizeof(DOMAIN_PACKET)-1,
                       "B02 packet domain");
        break;
    case 2:
        __ESBMC_assert(n == 1 && *v == VERSION, "B03 version");
        break;
    case 3:
        __ESBMC_assert(n == 1 && *v == referenceDirection, "B04 direction");
        break;
    case 4: {
        const uint32_t c = v[0] + 256U*v[1] + 65536U*v[2] + 16777216U*v[3];
        __ESBMC_assert(n == 4 && c == referenceCounter, "B05 complete counter");
        break;
    }
    case 5: {
        bool same = n == 7;
        for (unsigned j = 0; j < 7; ++j)
            if(v[j] != referenceHeader[j]) same = false;
        __ESBMC_assert(same, "B06 all header bytes");
        break;
    }
    default:
        __ESBMC_assert(false, "B07 no extra update");
    }
    return failure != calls;
}

bool blake2sFinal(Blake2sState &s, uint8_t* dst, std::size_t length) {
    ++calls;
    __ESBMC_assert(s.stage == 5 && dst == referenceOut && length == 8,
                   "B08 output and transcript order");
    return failure != calls;
}

// @AUX@
struct Session {
    uint8_t uplinkKey_[SESSION_KEY_BYTES];
    uint8_t downlinkKey_[SESSION_KEY_BYTES];
    const uint8_t *keyForDirection(Direction) const;
    static void store32(uint8_t *, uint32_t);
    bool calculatePacketTag(const uint8_t *, Direction, uint32_t, uint8_t *) const;
};
// @TAG_METHODS@

void check() {
    Session s;
    uint8_t p[15], out[8];
    referenceCounter = nondet_uint();
    for(unsigned j=0; j<15; ++j) p[j] = static_cast<uint8_t>(nondet_uint());
    for(unsigned j=0; j<7; ++j) referenceHeader[j] = p[j];
    const bool up = nondet_bool();
    const Direction direction = up ? Direction::Uplink : Direction::Downlink;
    referenceDirection = static_cast<uint8_t>(direction);
    referenceKey = up ? s.uplinkKey_ : s.downlinkKey_;
    referenceOut = out;
    failure = nondet_uint() % 8U;
    calls = 0;
    const bool ok = s.calculatePacketTag(p, direction, referenceCounter, out);
    __ESBMC_assert(ok == (failure == 0), "B09 errors propagated");
    __ESBMC_assert(calls == (failure == 0 ? 7 : failure), "B10 stop at first error");
    // @CONTROL@
}
} // namespace replay_check
int main() { replay_check::check(); return 0; }
