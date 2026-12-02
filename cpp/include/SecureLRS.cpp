// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#include "SecureLRS.h"

#include "Blake2s.h"

#include <cstring>

namespace securelrs {
namespace {

constexpr uint8_t VERSION = 3U;
constexpr uint8_t CONFIRM_MARKER_TX[2] = {'T', 'X'};
constexpr uint8_t CONFIRM_MARKER_RX[2] = {'R', 'X'};
constexpr uint8_t GENERATION_MARKER_TX[2] = {'T', 'G'};
constexpr uint8_t GENERATION_MARKER_RX[2] = {'R', 'G'};
constexpr uint8_t DOMAIN_KDF_UP[] = "SecureLRS-v2.1/KDF/UP";
constexpr uint8_t DOMAIN_KDF_DOWN[] = "SecureLRS-v2.1/KDF/DOWN";
constexpr uint8_t DOMAIN_COUNTER_UP[] = "SecureLRS-v2.1/CTR/UP";
constexpr uint8_t DOMAIN_COUNTER_DOWN[] = "SecureLRS-v2.1/CTR/DOWN";
constexpr uint8_t DOMAIN_SESSION_ID[] = "SecureLRS-v2.1/SESSION-ID";
constexpr uint8_t DOMAIN_HANDSHAKE[] = "SecureLRS-v2.1/HANDSHAKE";
constexpr uint8_t DOMAIN_CONFIRM[] = "SecureLRS-v2.1/CONFIRM";
constexpr uint8_t DOMAIN_BOOTSTRAP[] = "SecureLRS-v2.1/BOOTSTRAP";
constexpr uint8_t DOMAIN_PACKET[] = "SecureLRS-v2.1/PACKET";
constexpr uint8_t REVOCATION_MARKER[2] = {'R', 'V'};
constexpr uint8_t DOMAIN_ADMISSION_RX_CHALLENGE0[] =
    "SecureLRS-v2.1.2/ADMISSION/RX-CHALLENGE0";
constexpr uint8_t DOMAIN_ADMISSION_TX_RESPONSE0[] =
    "SecureLRS-v2.1.2/ADMISSION/TX-RESPONSE0";
constexpr uint8_t DOMAIN_ADMISSION_RX_CHALLENGE1[] =
    "SecureLRS-v2.1.2/ADMISSION/RX-CHALLENGE1";
constexpr uint8_t DOMAIN_ADMISSION_TX_RESPONSE1[] =
    "SecureLRS-v2.1.2/ADMISSION/TX-RESPONSE1";
constexpr uint8_t DOMAIN_ADMISSION_RX_GENERATION[] =
    "SecureLRS-v2.1.2/ADMISSION/RX-GENERATION";

template <std::size_t N>
bool updateLiteral(Blake2sState &state, const uint8_t (&literal)[N])
{
    return blake2sUpdate(state, literal, N - 1U);
}

bool updateByte(Blake2sState &state, const uint8_t value)
{
    return blake2sUpdate(state, &value, 1U);
}

bool update32(Blake2sState &state, const uint32_t value)
{
    const uint8_t encoded[4] = {
        static_cast<uint8_t>(value),
        static_cast<uint8_t>(value >> 8U),
        static_cast<uint8_t>(value >> 16U),
        static_cast<uint8_t>(value >> 24U)
    };
    return blake2sUpdate(state, encoded, sizeof(encoded));
}

bool allZero(const uint8_t *data, const std::size_t length)
{
    uint8_t aggregate = 0U;
    for (std::size_t index = 0U; index < length; ++index)
        aggregate |= data[index];
    return aggregate == 0U;
}

} // namespace

Session::Session()
{
    clear();
}

void Session::wipe(void *data, const std::size_t length)
{
    volatile uint8_t *cursor = static_cast<volatile uint8_t *>(data);
    for (std::size_t i = 0; i < length; ++i)
        cursor[i] = 0U;
}

void Session::secureWipe(void *data, const std::size_t length)
{
    wipe(data, length);
}

void Session::clear()
{
    wipe(this, sizeof(*this));
    stage_ = Stage::Unconfigured;
}

bool Session::configureCommon(const Role role,
                              const PairCredentials &credentials,
                              const uint8_t uid[UID_BYTES],
                              const uint8_t profileId)
{
    if ((role != Role::Transmitter && role != Role::Receiver) ||
        !pairCredentialsValid(credentials) || uid == nullptr)
        return false;

    clear();
    role_ = role;
    profileId_ = profileId;
    std::memcpy(linkKey_, credentials.key, sizeof(linkKey_));
    std::memcpy(pairId_, credentials.pairId, sizeof(pairId_));
    keyId_ = credentials.keyId;
    keyEpoch_ = credentials.keyEpoch;
    std::memcpy(uid_, uid, sizeof(uid_));
    return true;
}

bool Session::configureTransmitter(
    const PairCredentials &credentials, const uint8_t uid[UID_BYTES],
    const uint8_t profileId, const uint32_t localGeneration,
    const uint8_t localNonce[NONCE_BYTES])
{
    if (localNonce == nullptr || allZero(localNonce, NONCE_BYTES) ||
        localGeneration == 0U ||
        !configureCommon(Role::Transmitter, credentials, uid, profileId))
        return false;
    txGeneration_ = localGeneration;
    txGenerationPresent_ = true;
    std::memcpy(txNonce_, localNonce, sizeof(txNonce_));
    txNonceMask_ = 0x03U;
    stage_ = Stage::TxAdvertisingGeneration;
    return true;
}

bool Session::configureReceiverAdmission(
    const PairCredentials &credentials, const uint8_t uid[UID_BYTES],
    const uint8_t profileId, const uint8_t challenge[NONCE_BYTES])
{
    if (challenge == nullptr || allZero(challenge, NONCE_BYTES) ||
        !configureCommon(Role::Receiver, credentials, uid, profileId))
        return false;
    std::memcpy(rxNonce_, challenge, sizeof(rxNonce_));
    rxNonceMask_ = 0x03U;
    stage_ = Stage::RxWaitingTxGeneration;
    return true;
}

bool Session::attachReceiverGeneration(const uint32_t localGeneration)
{
    if (role_ != Role::Receiver || stage_ != Stage::RxWaitingTxResponse1 ||
        !freshnessProven_ || rxGenerationPresent_ || localGeneration == 0U)
        return false;
    rxGeneration_ = localGeneration;
    rxGenerationPresent_ = true;
    if (!deriveSessionKeys())
    {
        rxGeneration_ = 0U;
        rxGenerationPresent_ = false;
        return false;
    }
    stage_ = Stage::RxSendingGeneration;
    return true;
}

bool Session::configure(const Role role,
                        const PairCredentials &credentials,
                        const uint8_t uid[UID_BYTES], const uint8_t profileId,
                        const uint32_t localGeneration,
                        const uint8_t localNonce[NONCE_BYTES])
{
    if (role != Role::Transmitter && role != Role::Receiver)
        return false;
    if (role == Role::Transmitter)
        return configureTransmitter(credentials, uid, profileId,
                                    localGeneration, localNonce);
    if (!configureReceiverAdmission(credentials, uid, profileId, localNonce) ||
        localGeneration == 0U)
    {
        clear();
        return false;
    }
    // Deterministic host harnesses may supply a generation in advance. It is
    // not exposed or used until the challenge-response proof completes.
    rxGeneration_ = localGeneration;
    rxGenerationPresent_ = true;
    return true;
}

bool Session::localGenerationPresent() const
{
    return role_ == Role::Transmitter ? txGenerationPresent_
                                      : rxGenerationPresent_;
}

bool Session::canAcceptCommand() const
{
    return role_ == Role::Receiver &&
           (stage_ == Stage::RxSendingConfirm || stage_ == Stage::Established);
}

#if defined(SECURELRS_TESTING)
bool Session::exportSessionKeyForTest(
    const Direction direction, uint8_t output[SESSION_KEY_BYTES]) const
{
    if (output == nullptr || !directionIsValid(direction) ||
        stage_ == Stage::Unconfigured ||
        !hasCompleteSessionContext())
        return false;
    std::memcpy(output, keyForDirection(direction), SESSION_KEY_BYTES);
    return true;
}
#endif

bool Session::directionIsOutbound(const Direction direction) const
{
    return (role_ == Role::Transmitter && direction == Direction::Uplink) ||
           (role_ == Role::Receiver && direction == Direction::Downlink);
}

bool Session::directionIsValid(const Direction direction)
{
    return direction == Direction::Uplink ||
           direction == Direction::Downlink;
}

bool Session::directionIsInbound(const Direction direction) const
{
    return (role_ == Role::Transmitter && direction == Direction::Downlink) ||
           (role_ == Role::Receiver && direction == Direction::Uplink);
}

const uint8_t *Session::keyForDirection(const Direction direction) const
{
    return direction == Direction::Uplink ? uplinkKey_ : downlinkKey_;
}

bool Session::hasControlToSend() const
{
    return stage_ == Stage::TxAdvertisingGeneration ||
           stage_ == Stage::TxWaitingRxChallenge0 ||
           stage_ == Stage::TxSendingResponse0 ||
           stage_ == Stage::TxWaitingRxChallenge1 ||
           stage_ == Stage::TxSendingResponse1 ||
           stage_ == Stage::TxWaitingRxGeneration ||
           stage_ == Stage::TxSendingConfirm ||
           stage_ == Stage::RxSendingChallenge0 ||
           stage_ == Stage::RxWaitingTxResponse0 ||
           stage_ == Stage::RxSendingChallenge1 ||
           stage_ == Stage::RxWaitingTxResponse1 ||
           stage_ == Stage::RxSendingGeneration ||
           stage_ == Stage::RxWaitingConfirm ||
           stage_ == Stage::RxSendingConfirm;
}

bool Session::calculateHandshakeTag(const uint8_t packet[PACKET_BYTES],
                                    const Direction direction,
                                    uint8_t output[TAG_BYTES],
                                    const bool confirmation) const
{
    Blake2sState state;
    const uint8_t *key = confirmation ? keyForDirection(direction) : linkKey_;
    const std::size_t keyLength = confirmation ? SESSION_KEY_BYTES : LINK_KEY_BYTES;
    if (!blake2sInit(state, TAG_BYTES, key, keyLength) ||
        !(confirmation ? updateLiteral(state, DOMAIN_CONFIRM)
                       : updateLiteral(state, DOMAIN_HANDSHAKE)) ||
        !updateByte(state, VERSION) ||
        !blake2sUpdate(state, pairId_, sizeof(pairId_)) ||
        !update32(state, keyId_) ||
        !update32(state, keyEpoch_) ||
        !updateByte(state, static_cast<uint8_t>(direction)) ||
        !blake2sUpdate(state, uid_, sizeof(uid_)) ||
        !updateByte(state, profileId_))
        return false;
    if (confirmation &&
        (!update32(state, txGeneration_) ||
         !update32(state, rxGeneration_) ||
         !blake2sUpdate(state, txNonce_, sizeof(txNonce_)) ||
         !blake2sUpdate(state, rxNonce_, sizeof(rxNonce_))))
        return false;
    return blake2sUpdate(state, packet, AUTHENTICATED_HEADER_BYTES) &&
           blake2sFinal(state, output, TAG_BYTES);
}

bool Session::calculateAdmissionTag(const uint8_t packet[PACKET_BYTES],
                                    const Direction direction,
                                    const ControlOpcode opcode,
                                    uint8_t output[TAG_BYTES]) const
{
    const uint8_t *domain = nullptr;
    std::size_t domainLength = 0U;
    switch (opcode)
    {
    case ControlOpcode::RxNonce0:
        domain = DOMAIN_ADMISSION_RX_CHALLENGE0;
        domainLength = sizeof(DOMAIN_ADMISSION_RX_CHALLENGE0) - 1U;
        break;
    case ControlOpcode::TxNonce0:
        domain = DOMAIN_ADMISSION_TX_RESPONSE0;
        domainLength = sizeof(DOMAIN_ADMISSION_TX_RESPONSE0) - 1U;
        break;
    case ControlOpcode::RxNonce1:
        domain = DOMAIN_ADMISSION_RX_CHALLENGE1;
        domainLength = sizeof(DOMAIN_ADMISSION_RX_CHALLENGE1) - 1U;
        break;
    case ControlOpcode::TxNonce1:
        domain = DOMAIN_ADMISSION_TX_RESPONSE1;
        domainLength = sizeof(DOMAIN_ADMISSION_TX_RESPONSE1) - 1U;
        break;
    case ControlOpcode::RxGeneration:
        domain = DOMAIN_ADMISSION_RX_GENERATION;
        domainLength = sizeof(DOMAIN_ADMISSION_RX_GENERATION) - 1U;
        break;
    default:
        return false;
    }

    if (!txGenerationPresent_ || txGeneration_ == 0U)
        return false;

    Blake2sState state;
    if (!blake2sInit(state, TAG_BYTES, linkKey_, sizeof(linkKey_)) ||
        !blake2sUpdate(state, domain, domainLength) ||
        !updateByte(state, VERSION) ||
        !blake2sUpdate(state, pairId_, sizeof(pairId_)) ||
        !update32(state, keyId_) ||
        !update32(state, keyEpoch_) ||
        !updateByte(state, static_cast<uint8_t>(direction)) ||
        !blake2sUpdate(state, uid_, sizeof(uid_)) ||
        !updateByte(state, profileId_) ||
        !update32(state, txGeneration_))
        return false;

    switch (opcode)
    {
    case ControlOpcode::RxNonce0:
        break;
    case ControlOpcode::TxNonce0:
        if (!blake2sUpdate(state, rxNonce_, 6U))
            return false;
        break;
    case ControlOpcode::RxNonce1:
        if (!blake2sUpdate(state, rxNonce_, 6U) ||
            !blake2sUpdate(state, txNonce_, 6U))
            return false;
        break;
    case ControlOpcode::TxNonce1:
        if (!blake2sUpdate(state, rxNonce_, sizeof(rxNonce_)) ||
            !blake2sUpdate(state, txNonce_, 6U))
            return false;
        break;
    case ControlOpcode::RxGeneration:
        if (!blake2sUpdate(state, rxNonce_, sizeof(rxNonce_)) ||
            !blake2sUpdate(state, txNonce_, sizeof(txNonce_)))
            return false;
        break;
    default:
        return false;
    }

    return blake2sUpdate(state, packet, AUTHENTICATED_HEADER_BYTES) &&
           blake2sFinal(state, output, TAG_BYTES);
}

bool Session::calculateBootstrapTag(const uint8_t packet[PACKET_BYTES],
                                    const Direction direction,
                                    uint8_t output[TAG_BYTES]) const
{
    Blake2sState state;
    if (!blake2sInit(state, TAG_BYTES, linkKey_, sizeof(linkKey_)) ||
        !updateLiteral(state, DOMAIN_BOOTSTRAP) ||
        !updateByte(state, VERSION) ||
        !blake2sUpdate(state, pairId_, sizeof(pairId_)) ||
        !update32(state, keyId_) ||
        !update32(state, keyEpoch_) ||
        !updateByte(state, static_cast<uint8_t>(direction)) ||
        !blake2sUpdate(state, uid_, sizeof(uid_)) ||
        !updateByte(state, profileId_) ||
        !blake2sUpdate(state, packet, AUTHENTICATED_HEADER_BYTES))
        return false;
    return blake2sFinal(state, output, TAG_BYTES);
}

bool Session::calculatePacketTag(const uint8_t packet[PACKET_BYTES],
                                 const Direction direction,
                                 const uint32_t counter,
                                 uint8_t output[TAG_BYTES]) const
{
    uint8_t encodedCounter[4];
    store32(encodedCounter, counter);
    Blake2sState state;
    if (!blake2sInit(state, TAG_BYTES, keyForDirection(direction),
                     SESSION_KEY_BYTES) ||
        !updateLiteral(state, DOMAIN_PACKET) ||
        !updateByte(state, VERSION) ||
        !updateByte(state, static_cast<uint8_t>(direction)) ||
        !blake2sUpdate(state, encodedCounter, sizeof(encodedCounter)) ||
        !blake2sUpdate(state, packet, AUTHENTICATED_HEADER_BYTES))
        return false;
    return blake2sFinal(state, output, TAG_BYTES);
}

bool Session::deriveSessionKeys()
{
    if (!hasCompleteSessionContext())
        return false;

    auto derive = [&](const uint8_t *domain, const std::size_t domainLength,
                      uint8_t *output, const std::size_t outputLength) {
        Blake2sState state;
        return blake2sInit(state, outputLength, linkKey_, sizeof(linkKey_)) &&
               blake2sUpdate(state, domain, domainLength) &&
               updateByte(state, VERSION) &&
               blake2sUpdate(state, pairId_, sizeof(pairId_)) &&
               update32(state, keyId_) &&
               update32(state, keyEpoch_) &&
               update32(state, txGeneration_) &&
               update32(state, rxGeneration_) &&
               blake2sUpdate(state, txNonce_, sizeof(txNonce_)) &&
               blake2sUpdate(state, rxNonce_, sizeof(rxNonce_)) &&
               blake2sUpdate(state, uid_, sizeof(uid_)) &&
               updateByte(state, profileId_) &&
               blake2sFinal(state, output, outputLength);
    };

    uint8_t sessionIdBytes[4];
    uint8_t uplinkCounterBytes[4];
    uint8_t downlinkCounterBytes[4];

    const bool ok =
        derive(DOMAIN_KDF_UP, sizeof(DOMAIN_KDF_UP) - 1U,
               uplinkKey_, sizeof(uplinkKey_)) &&
        derive(DOMAIN_KDF_DOWN, sizeof(DOMAIN_KDF_DOWN) - 1U,
               downlinkKey_, sizeof(downlinkKey_)) &&
        derive(DOMAIN_COUNTER_UP, sizeof(DOMAIN_COUNTER_UP) - 1U,
               uplinkCounterBytes, sizeof(uplinkCounterBytes)) &&
        derive(DOMAIN_COUNTER_DOWN, sizeof(DOMAIN_COUNTER_DOWN) - 1U,
               downlinkCounterBytes, sizeof(downlinkCounterBytes)) &&
        derive(DOMAIN_SESSION_ID, sizeof(DOMAIN_SESSION_ID) - 1U,
               sessionIdBytes, sizeof(sessionIdBytes));

    if (!ok)
    {
        wipe(uplinkKey_, sizeof(uplinkKey_));
        wipe(downlinkKey_, sizeof(downlinkKey_));
        sessionId_ = 0U;
        transmitCounter_ = 0U;
        receiveExpected_ = 0U;
        wipe(sessionIdBytes, sizeof(sessionIdBytes));
        wipe(uplinkCounterBytes, sizeof(uplinkCounterBytes));
        wipe(downlinkCounterBytes, sizeof(downlinkCounterBytes));
        return false;
    }

    const uint32_t uplinkCounter = load32(uplinkCounterBytes);
    const uint32_t downlinkCounter = load32(downlinkCounterBytes);
    sessionId_ = load32(sessionIdBytes);
    if (role_ == Role::Transmitter)
    {
        transmitCounter_ = uplinkCounter;
        receiveExpected_ = downlinkCounter;
    }
    else
    {
        transmitCounter_ = downlinkCounter;
        receiveExpected_ = uplinkCounter;
    }

    wipe(sessionIdBytes, sizeof(sessionIdBytes));
    wipe(uplinkCounterBytes, sizeof(uplinkCounterBytes));
    wipe(downlinkCounterBytes, sizeof(downlinkCounterBytes));
    return true;
}

bool Session::hasCompleteSessionContext() const
{
    return txGenerationPresent_ && rxGenerationPresent_ &&
           txGeneration_ != 0U && rxGeneration_ != 0U &&
           txNonceMask_ == 0x03U && rxNonceMask_ == 0x03U;
}

bool Session::buildControlPacket(uint8_t packet[PACKET_BYTES])
{
    if (packet == nullptr || !hasControlToSend())
        return false;

    ControlOpcode opcode;
    const uint8_t *body = nullptr;
    uint32_t generation = 0U;
    const uint8_t *generationMarker = nullptr;
    bool confirmation = false;
    Direction direction;

    if (role_ == Role::Transmitter)
    {
        direction = Direction::Uplink;
        switch (stage_)
        {
        case Stage::TxAdvertisingGeneration:
        case Stage::TxWaitingRxChallenge0:
            opcode = ControlOpcode::TxGeneration;
            generation = txGeneration_;
            generationMarker = GENERATION_MARKER_TX;
            break;
        case Stage::TxSendingResponse0:
        case Stage::TxWaitingRxChallenge1:
            opcode = ControlOpcode::TxNonce0;
            body = txNonce_;
            break;
        case Stage::TxSendingResponse1:
        case Stage::TxWaitingRxGeneration:
            opcode = ControlOpcode::TxNonce1;
            body = txNonce_ + 6U;
            break;
        case Stage::TxSendingConfirm:
            opcode = ControlOpcode::TxConfirm;
            confirmation = true;
            break;
        default:
            return false;
        }
    }
    else
    {
        direction = Direction::Downlink;
        switch (stage_)
        {
        case Stage::RxSendingChallenge0:
        case Stage::RxWaitingTxResponse0:
            opcode = ControlOpcode::RxNonce0;
            body = rxNonce_;
            break;
        case Stage::RxSendingChallenge1:
        case Stage::RxWaitingTxResponse1:
            opcode = ControlOpcode::RxNonce1;
            body = rxNonce_ + 6U;
            break;
        case Stage::RxSendingGeneration:
        case Stage::RxWaitingConfirm:
            opcode = ControlOpcode::RxGeneration;
            generation = rxGeneration_;
            generationMarker = GENERATION_MARKER_RX;
            break;
        case Stage::RxSendingConfirm:
            opcode = ControlOpcode::RxConfirm;
            confirmation = true;
            break;
        default:
            return false;
        }
    }

    std::memset(packet, 0, PACKET_BYTES);
    packet[0] = static_cast<uint8_t>(
        (static_cast<uint8_t>(opcode) << 2U) | CONTROL_PACKET_TYPE);
    if (generationMarker != nullptr)
    {
        store32(packet + 1U, generation);
        packet[5] = generationMarker[0];
        packet[6] = generationMarker[1];
    }
    else if (body != nullptr)
    {
        std::memcpy(packet + 1U, body, 6U);
    }
    else
    {
        store32(packet + 1U, sessionId_);
        const uint8_t *marker = role_ == Role::Transmitter
                              ? CONFIRM_MARKER_TX : CONFIRM_MARKER_RX;
        packet[5] = marker[0];
        packet[6] = marker[1];
    }

    uint8_t tag[TAG_BYTES];
    const bool tagReady =
        opcode == ControlOpcode::TxGeneration || confirmation
            ? calculateHandshakeTag(packet, direction, tag, confirmation)
            : calculateAdmissionTag(packet, direction, opcode, tag);
    if (!tagReady)
        return false;
    std::memcpy(packet + AUTHENTICATED_HEADER_BYTES, tag, sizeof(tag));
    wipe(tag, sizeof(tag));

    switch (stage_)
    {
    case Stage::TxAdvertisingGeneration:
        stage_ = Stage::TxWaitingRxChallenge0;
        localGenerationExposed_ = true;
        break;
    case Stage::TxSendingResponse0:
        stage_ = Stage::TxWaitingRxChallenge1;
        break;
    case Stage::TxSendingResponse1:
        stage_ = Stage::TxWaitingRxGeneration;
        break;
    case Stage::RxSendingChallenge0:
        stage_ = Stage::RxWaitingTxResponse0;
        break;
    case Stage::RxSendingChallenge1:
        stage_ = Stage::RxWaitingTxResponse1;
        break;
    case Stage::RxSendingGeneration:
        stage_ = Stage::RxWaitingConfirm;
        localGenerationExposed_ = true;
        break;
    case Stage::RxSendingConfirm:
    {
        if (rxConfirmRepeats_ > 0U)
            --rxConfirmRepeats_;
        if (rxConfirmRepeats_ == 0U)
            stage_ = Stage::Established;
        break;
    }
    default:
        break;
    }
    return true;
}

bool Session::buildRevocationPacket(uint8_t packet[PACKET_BYTES])
{
    if (packet == nullptr || role_ != Role::Transmitter || !isEstablished() ||
        transmitCounter_ == UINT32_MAX)
        return false;

    std::memset(packet, 0, PACKET_BYTES);
    packet[0] = static_cast<uint8_t>(
        (static_cast<uint8_t>(ControlOpcode::RevokeSession) << 2U) |
        CONTROL_PACKET_TYPE);
    store32(packet + 1U, transmitCounter_);
    packet[5] = REVOCATION_MARKER[0];
    packet[6] = REVOCATION_MARKER[1];

    uint8_t tag[TAG_BYTES];
    if (!calculatePacketTag(packet, Direction::Uplink, transmitCounter_, tag))
        return false;
    std::memcpy(packet + AUTHENTICATED_HEADER_BYTES, tag, sizeof(tag));
    wipe(tag, sizeof(tag));
    ++transmitCounter_;
    return true;
}

VerifyResult Session::consumeRevocationPacket(
    const uint8_t packet[PACKET_BYTES], const Direction incomingDirection)
{
    if (packet == nullptr)
        return VerifyResult::InvalidArgument;
    if (role_ != Role::Receiver || !canAcceptCommand())
        return VerifyResult::NotEstablished;
    if (incomingDirection != Direction::Uplink ||
        !directionIsInbound(incomingDirection))
        return VerifyResult::InvalidDirection;
    if ((packet[0] & PACKET_TYPE_MASK) != CONTROL_PACKET_TYPE)
        return VerifyResult::InvalidType;
    if ((packet[0] >> 2U) !=
            static_cast<uint8_t>(ControlOpcode::RevokeSession) ||
        packet[5] != REVOCATION_MARKER[0] ||
        packet[6] != REVOCATION_MARKER[1])
        return VerifyResult::InvalidOpcode;

    const uint32_t counter = load32(packet + 1U);
    if (counter < receiveExpected_ || counter == UINT32_MAX ||
        (counter - receiveExpected_) >= COUNTER_WINDOW)
        return VerifyResult::ReplayOrOutOfWindow;

    uint8_t expectedTag[TAG_BYTES];
    if (!calculatePacketTag(packet, incomingDirection, counter, expectedTag))
        return VerifyResult::InvalidTag;
    const bool valid = constantTimeEqual(
        expectedTag, packet + AUTHENTICATED_HEADER_BYTES, TAG_BYTES);
    wipe(expectedTag, sizeof(expectedTag));
    if (!valid)
        return VerifyResult::InvalidTag;

    receiveExpected_ = counter + 1U;
    return VerifyResult::Accepted;
}

VerifyResult Session::consumeControlPacket(const uint8_t packet[PACKET_BYTES],
                                           const Direction incomingDirection)
{
    if (packet == nullptr)
        return VerifyResult::InvalidArgument;
    if (stage_ == Stage::Unconfigured)
        return VerifyResult::NotConfigured;
    if (!directionIsInbound(incomingDirection))
        return VerifyResult::InvalidDirection;
    if ((packet[0] & PACKET_TYPE_MASK) != CONTROL_PACKET_TYPE)
        return VerifyResult::InvalidType;

    const uint8_t opcodeValue = packet[0] >> 2U;
    if (opcodeValue < static_cast<uint8_t>(ControlOpcode::TxNonce0) ||
        opcodeValue > static_cast<uint8_t>(ControlOpcode::RxGeneration))
        return VerifyResult::InvalidOpcode;
    const ControlOpcode opcode = static_cast<ControlOpcode>(opcodeValue);

    const bool shouldBeUplink = opcode == ControlOpcode::TxNonce0 ||
                                opcode == ControlOpcode::TxNonce1 ||
                                opcode == ControlOpcode::TxConfirm ||
                                opcode == ControlOpcode::TxGeneration;
    if ((shouldBeUplink && incomingDirection != Direction::Uplink) ||
        (!shouldBeUplink && incomingDirection != Direction::Downlink))
        return VerifyResult::InvalidDirection;

    bool normalStage = false;
    bool duplicateStage = false;
    switch (opcode)
    {
    case ControlOpcode::TxGeneration:
        normalStage = role_ == Role::Receiver &&
                      stage_ == Stage::RxWaitingTxGeneration;
        duplicateStage = role_ == Role::Receiver &&
            (stage_ == Stage::RxSendingChallenge0 ||
             stage_ == Stage::RxWaitingTxResponse0);
        break;
    case ControlOpcode::RxNonce0:
        normalStage = role_ == Role::Transmitter &&
                      stage_ == Stage::TxWaitingRxChallenge0;
        duplicateStage = role_ == Role::Transmitter &&
            (stage_ == Stage::TxSendingResponse0 ||
             stage_ == Stage::TxWaitingRxChallenge1);
        break;
    case ControlOpcode::TxNonce0:
        normalStage = role_ == Role::Receiver &&
                      stage_ == Stage::RxWaitingTxResponse0;
        duplicateStage = role_ == Role::Receiver &&
            (stage_ == Stage::RxSendingChallenge1 ||
             stage_ == Stage::RxWaitingTxResponse1);
        break;
    case ControlOpcode::RxNonce1:
        normalStage = role_ == Role::Transmitter &&
                      stage_ == Stage::TxWaitingRxChallenge1;
        duplicateStage = role_ == Role::Transmitter &&
            (stage_ == Stage::TxSendingResponse1 ||
             stage_ == Stage::TxWaitingRxGeneration);
        break;
    case ControlOpcode::TxNonce1:
        normalStage = role_ == Role::Receiver &&
                      stage_ == Stage::RxWaitingTxResponse1;
        duplicateStage = role_ == Role::Receiver &&
            (stage_ == Stage::RxSendingGeneration ||
             stage_ == Stage::RxWaitingConfirm);
        break;
    case ControlOpcode::RxGeneration:
        normalStage = role_ == Role::Transmitter &&
                      stage_ == Stage::TxWaitingRxGeneration;
        duplicateStage = role_ == Role::Transmitter &&
                         stage_ == Stage::TxSendingConfirm;
        break;
    case ControlOpcode::TxConfirm:
        normalStage = role_ == Role::Receiver &&
                      stage_ == Stage::RxWaitingConfirm;
        duplicateStage = role_ == Role::Receiver &&
                         stage_ == Stage::RxSendingConfirm;
        break;
    case ControlOpcode::RxConfirm:
        normalStage = role_ == Role::Transmitter &&
                      stage_ == Stage::TxSendingConfirm;
        break;
    case ControlOpcode::RevokeSession:
        return VerifyResult::InvalidOpcode;
    }
    if (!normalStage && !duplicateStage)
        return VerifyResult::ReplayOrOutOfWindow;

    const bool confirmation = opcode == ControlOpcode::TxConfirm ||
                              opcode == ControlOpcode::RxConfirm;
    if (confirmation && !hasCompleteSessionContext())
        return VerifyResult::NotEstablished;

    uint8_t expectedTag[TAG_BYTES];
    const bool tagReady =
        opcode == ControlOpcode::TxGeneration || confirmation
            ? calculateHandshakeTag(packet, incomingDirection, expectedTag,
                                    confirmation)
            : calculateAdmissionTag(packet, incomingDirection, opcode,
                                    expectedTag);
    if (!tagReady)
        return VerifyResult::InvalidTag;
    const bool valid = constantTimeEqual(expectedTag,
                                         packet + AUTHENTICATED_HEADER_BYTES,
                                         TAG_BYTES);
    wipe(expectedTag, sizeof(expectedTag));
    if (!valid)
        return VerifyResult::InvalidTag;

    auto invalidatePeerCandidate = [&]() {
        freshnessProven_ = false;
        if (role_ == Role::Receiver)
        {
            wipe(txNonce_, sizeof(txNonce_));
            txNonceMask_ = 0U;
            txGeneration_ = 0U;
            txGenerationPresent_ = false;
            stage_ = Stage::RxWaitingTxGeneration;
        }
        else
        {
            wipe(rxNonce_, sizeof(rxNonce_));
            rxNonceMask_ = 0U;
            stage_ = Stage::TxWaitingRxChallenge0;
        }
    };

    switch (opcode)
    {
    case ControlOpcode::TxGeneration:
        if (role_ != Role::Receiver || load32(packet + 1U) == 0U ||
            packet[5] != GENERATION_MARKER_TX[0] ||
            packet[6] != GENERATION_MARKER_TX[1])
            return VerifyResult::InvalidTag;
        if (duplicateStage)
        {
            if (load32(packet + 1U) != txGeneration_)
            {
                invalidatePeerCandidate();
                return VerifyResult::ReplayOrOutOfWindow;
            }
            return VerifyResult::Accepted;
        }
        txGeneration_ = load32(packet + 1U);
        txGenerationPresent_ = true;
        stage_ = Stage::RxSendingChallenge0;
        break;

    case ControlOpcode::RxGeneration:
        if (role_ != Role::Transmitter || load32(packet + 1U) == 0U ||
            packet[5] != GENERATION_MARKER_RX[0] ||
            packet[6] != GENERATION_MARKER_RX[1])
            return VerifyResult::InvalidTag;
        if (duplicateStage)
        {
            if (load32(packet + 1U) != rxGeneration_)
            {
                invalidatePeerCandidate();
                return VerifyResult::ReplayOrOutOfWindow;
            }
            return VerifyResult::Accepted;
        }
        rxGeneration_ = load32(packet + 1U);
        rxGenerationPresent_ = true;
        if (!deriveSessionKeys())
            return VerifyResult::InvalidTag;
        stage_ = Stage::TxSendingConfirm;
        break;

    case ControlOpcode::TxNonce0:
        if (duplicateStage)
        {
            if (std::memcmp(txNonce_, packet + 1U, 6U) != 0)
            {
                invalidatePeerCandidate();
                return VerifyResult::ReplayOrOutOfWindow;
            }
            return VerifyResult::Accepted;
        }
        std::memcpy(txNonce_, packet + 1U, 6U);
        txNonceMask_ |= 0x01U;
        stage_ = Stage::RxSendingChallenge1;
        break;

    case ControlOpcode::RxNonce0:
        if (duplicateStage)
        {
            if (std::memcmp(rxNonce_, packet + 1U, 6U) != 0)
            {
                invalidatePeerCandidate();
                return VerifyResult::ReplayOrOutOfWindow;
            }
            return VerifyResult::Accepted;
        }
        std::memcpy(rxNonce_, packet + 1U, 6U);
        rxNonceMask_ |= 0x01U;
        stage_ = Stage::TxSendingResponse0;
        break;

    case ControlOpcode::RxNonce1:
        if (duplicateStage)
        {
            if (std::memcmp(rxNonce_ + 6U, packet + 1U, 6U) != 0)
            {
                invalidatePeerCandidate();
                return VerifyResult::ReplayOrOutOfWindow;
            }
            return VerifyResult::Accepted;
        }
        std::memcpy(rxNonce_ + 6U, packet + 1U, 6U);
        rxNonceMask_ |= 0x02U;
        freshnessProven_ = true;
        stage_ = Stage::TxSendingResponse1;
        break;

    case ControlOpcode::TxNonce1:
        if (duplicateStage)
        {
            if (std::memcmp(txNonce_ + 6U, packet + 1U, 6U) != 0)
            {
                invalidatePeerCandidate();
                return VerifyResult::ReplayOrOutOfWindow;
            }
            return VerifyResult::Accepted;
        }
        std::memcpy(txNonce_ + 6U, packet + 1U, 6U);
        txNonceMask_ |= 0x02U;
        freshnessProven_ = true;
        if (!rxGenerationPresent_)
            return VerifyResult::FreshnessEstablished;
        if (!deriveSessionKeys())
            return VerifyResult::InvalidTag;
        stage_ = Stage::RxSendingGeneration;
        break;

    case ControlOpcode::TxConfirm:
        if (role_ != Role::Receiver || load32(packet + 1U) != sessionId_ ||
            packet[5] != CONFIRM_MARKER_TX[0] ||
            packet[6] != CONFIRM_MARKER_TX[1])
            return VerifyResult::InvalidTag;
        // TX_CONFIRM is repeated until the first downlink confirmation is
        // heard.  Accept a duplicate while sending confirmations, but do not
        // restart the repeat budget: otherwise a recorded confirmation could
        // indefinitely delay transition to Established.
        if (normalStage)
        {
            stage_ = Stage::RxSendingConfirm;
            rxConfirmRepeats_ = 4U;
        }
        break;

    case ControlOpcode::RxConfirm:
        if (role_ != Role::Transmitter || load32(packet + 1U) != sessionId_ ||
            packet[5] != CONFIRM_MARKER_RX[0] ||
            packet[6] != CONFIRM_MARKER_RX[1])
            return VerifyResult::InvalidTag;
        stage_ = Stage::Established;
        break;
    case ControlOpcode::RevokeSession:
        return VerifyResult::InvalidOpcode;
    }

    return VerifyResult::Accepted;
}

bool Session::protectBootstrapSync(uint8_t packet[PACKET_BYTES],
                                   const Direction outgoingDirection) const
{
    if (packet == nullptr || stage_ == Stage::Unconfigured ||
        !directionIsOutbound(outgoingDirection) ||
        (packet[0] & PACKET_TYPE_MASK) == CONTROL_PACKET_TYPE)
        return false;
    packet[0] &= PACKET_TYPE_MASK;
    uint8_t tag[TAG_BYTES];
    if (!calculateBootstrapTag(packet, outgoingDirection, tag))
        return false;
    std::memcpy(packet + AUTHENTICATED_HEADER_BYTES, tag, sizeof(tag));
    wipe(tag, sizeof(tag));
    return true;
}

VerifyResult Session::verifyBootstrapSync(const uint8_t packet[PACKET_BYTES],
                                          const Direction incomingDirection) const
{
    if (packet == nullptr)
        return VerifyResult::InvalidArgument;
    if (stage_ == Stage::Unconfigured)
        return VerifyResult::NotConfigured;
    if (!directionIsInbound(incomingDirection))
        return VerifyResult::InvalidDirection;
    if ((packet[0] & PACKET_TYPE_MASK) == CONTROL_PACKET_TYPE)
        return VerifyResult::InvalidType;

    uint8_t expectedTag[TAG_BYTES];
    if (!calculateBootstrapTag(packet, incomingDirection, expectedTag))
        return VerifyResult::InvalidTag;
    const bool valid = constantTimeEqual(expectedTag,
                                         packet + AUTHENTICATED_HEADER_BYTES,
                                         TAG_BYTES);
    wipe(expectedTag, sizeof(expectedTag));
    return valid ? VerifyResult::Accepted : VerifyResult::InvalidTag;
}

bool Session::protectPacket(uint8_t packet[PACKET_BYTES],
                            const Direction outgoingDirection)
{
    if (packet == nullptr || !isEstablished() ||
        !directionIsOutbound(outgoingDirection) ||
        (packet[0] & PACKET_TYPE_MASK) == CONTROL_PACKET_TYPE ||
        transmitCounter_ == UINT32_MAX)
        return false;

    packet[0] = static_cast<uint8_t>((packet[0] & PACKET_TYPE_MASK) |
                                    ((transmitCounter_ & COUNTER_RESIDUE_MASK) << 2U));
    uint8_t tag[TAG_BYTES];
    if (!calculatePacketTag(packet, outgoingDirection, transmitCounter_, tag))
        return false;
    std::memcpy(packet + AUTHENTICATED_HEADER_BYTES, tag, sizeof(tag));
    wipe(tag, sizeof(tag));
    ++transmitCounter_;
    return true;
}

VerifyResult Session::verifyPacket(const uint8_t packet[PACKET_BYTES],
                                   const Direction incomingDirection)
{
    if (packet == nullptr)
        return VerifyResult::InvalidArgument;
    if (!directionIsInbound(incomingDirection))
        return VerifyResult::InvalidDirection;
    const bool receiverCanAccept = role_ == Role::Receiver && canAcceptCommand();
    if (!isEstablished() && !receiverCanAccept)
        return VerifyResult::NotEstablished;
    if ((packet[0] & PACKET_TYPE_MASK) == CONTROL_PACKET_TYPE)
        return VerifyResult::InvalidType;

    const uint8_t residue = packet[0] >> 2U;
    for (uint8_t delta = 0U; delta < COUNTER_WINDOW; ++delta)
    {
        const uint32_t candidate = receiveExpected_ + delta;
        if (candidate < receiveExpected_)
            break;
        if (candidate == UINT32_MAX)
            break;
        if ((candidate & COUNTER_RESIDUE_MASK) != residue)
            continue;

        uint8_t expectedTag[TAG_BYTES];
        if (!calculatePacketTag(packet, incomingDirection, candidate, expectedTag))
            return VerifyResult::InvalidTag;
        const bool valid = constantTimeEqual(expectedTag,
                                             packet + AUTHENTICATED_HEADER_BYTES,
                                             TAG_BYTES);
        wipe(expectedTag, sizeof(expectedTag));
        if (valid)
        {
            receiveExpected_ = candidate + 1U;
            return VerifyResult::Accepted;
        }
    }
    return VerifyResult::ReplayOrOutOfWindow;
}

bool Session::constantTimeEqual(const uint8_t *left, const uint8_t *right,
                                const std::size_t length)
{
    uint8_t difference = 0U;
    for (std::size_t i = 0; i < length; ++i)
        difference |= left[i] ^ right[i];
    return difference == 0U;
}

uint32_t Session::load32(const uint8_t *input)
{
    return static_cast<uint32_t>(input[0]) |
           (static_cast<uint32_t>(input[1]) << 8U) |
           (static_cast<uint32_t>(input[2]) << 16U) |
           (static_cast<uint32_t>(input[3]) << 24U);
}

void Session::store32(uint8_t *output, const uint32_t value)
{
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8U);
    output[2] = static_cast<uint8_t>(value >> 16U);
    output[3] = static_cast<uint8_t>(value >> 24U);
}

} // namespace securelrs
