// SPDX-FileCopyrightText: 2026 Mélik Lemariey
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "PairCredentials.h"

#include <cstddef>
#include <cstdint>

namespace securelrs {

constexpr std::size_t PACKET_BYTES = 15U;
constexpr std::size_t AUTHENTICATED_HEADER_BYTES = 7U;
constexpr std::size_t TAG_BYTES = 8U;
constexpr std::size_t LINK_KEY_BYTES = PAIR_KEY_BYTES;
constexpr std::size_t SESSION_KEY_BYTES = 32U;
constexpr std::size_t NONCE_BYTES = 12U;
constexpr std::size_t UID_BYTES = 6U;
constexpr uint8_t PACKET_TYPE_MASK = 0x03U;
constexpr uint8_t CONTROL_PACKET_TYPE = 0x03U;
constexpr uint8_t COUNTER_RESIDUE_MASK = 0x3FU;
constexpr uint8_t COUNTER_WINDOW = 32U;

enum class Role : uint8_t {
    Transmitter = 0U,
    Receiver = 1U
};

enum class Direction : uint8_t {
    Uplink = 0x55U,
    Downlink = 0xAAU
};

enum class Stage : uint8_t {
    Unconfigured = 0U,
    TxAdvertisingGeneration,
    TxWaitingRxChallenge0,
    TxSendingResponse0,
    TxWaitingRxChallenge1,
    TxSendingResponse1,
    TxWaitingRxGeneration,
    TxSendingConfirm,
    RxWaitingTxGeneration,
    RxSendingChallenge0,
    RxWaitingTxResponse0,
    RxSendingChallenge1,
    RxWaitingTxResponse1,
    RxSendingGeneration,
    RxWaitingConfirm,
    RxSendingConfirm,
    Established
};

enum class ControlOpcode : uint8_t {
    TxNonce0 = 1U,
    TxNonce1 = 2U,
    RxNonce0 = 3U,
    RxNonce1 = 4U,
    TxConfirm = 5U,
    RxConfirm = 6U,
    TxGeneration = 7U,
    RxGeneration = 8U,
    // Session-authenticated management command.  It is deliberately outside
    // the admission-handshake opcode range and uses the established packet
    // counter, so a captured request cannot be replayed.
    RevokeSession = 9U
};

enum class VerifyResult : uint8_t {
    Accepted = 0U,
    NotConfigured,
    NotEstablished,
    InvalidType,
    InvalidDirection,
    InvalidOpcode,
    InvalidTag,
    ReplayOrOutOfWindow,
    FreshnessEstablished,
    InvalidArgument
};

class Session {
public:
    Session();

    bool configureTransmitter(const PairCredentials &credentials,
                              const uint8_t uid[UID_BYTES], uint8_t profileId,
                              uint32_t localGeneration,
                              const uint8_t localNonce[NONCE_BYTES]);
    bool configureReceiverAdmission(
        const PairCredentials &credentials, const uint8_t uid[UID_BYTES],
        uint8_t profileId, const uint8_t challenge[NONCE_BYTES]);
    bool attachReceiverGeneration(uint32_t localGeneration);

    // Direct deterministic configuration retained for host vector harnesses.
    // Production runtime uses configureTransmitter/configureReceiverAdmission.
    bool configure(Role role, const PairCredentials &credentials,
                   const uint8_t uid[UID_BYTES], uint8_t profileId,
                   uint32_t localGeneration,
                   const uint8_t localNonce[NONCE_BYTES]);
    void clear();

    Stage stage() const { return stage_; }
    Role role() const { return role_; }
    bool isEstablished() const { return stage_ == Stage::Established; }
    bool canAcceptCommand() const;
    uint32_t sessionId() const { return sessionId_; }
    uint32_t keyId() const { return keyId_; }
    uint32_t keyEpoch() const { return keyEpoch_; }
    uint32_t txGeneration() const { return txGeneration_; }
    uint32_t rxGeneration() const { return rxGeneration_; }
    bool localGenerationPresent() const;
    bool localGenerationExposed() const { return localGenerationExposed_; }
    bool freshnessProven() const { return freshnessProven_; }
    uint32_t nextTransmitCounter() const { return transmitCounter_; }
    uint32_t nextReceiveCounter() const { return receiveExpected_; }
#if defined(SECURELRS_TESTING)
    bool exportSessionKeyForTest(Direction direction,
                                 uint8_t output[SESSION_KEY_BYTES]) const;
#endif

    // Exposed for integration code that must erase temporary entropy buffers.
    static void secureWipe(void *data, std::size_t length);

    bool hasControlToSend() const;
    bool buildControlPacket(uint8_t packet[PACKET_BYTES]);
    VerifyResult consumeControlPacket(const uint8_t packet[PACKET_BYTES],
                                      Direction incomingDirection);

    bool buildRevocationPacket(uint8_t packet[PACKET_BYTES]);
    VerifyResult consumeRevocationPacket(
        const uint8_t packet[PACKET_BYTES], Direction incomingDirection);

    bool protectBootstrapSync(uint8_t packet[PACKET_BYTES],
                              Direction outgoingDirection) const;
    VerifyResult verifyBootstrapSync(const uint8_t packet[PACKET_BYTES],
                                     Direction incomingDirection) const;

    bool protectPacket(uint8_t packet[PACKET_BYTES],
                       Direction outgoingDirection);
    VerifyResult verifyPacket(const uint8_t packet[PACKET_BYTES],
                              Direction incomingDirection);

private:
    bool configureCommon(Role role, const PairCredentials &credentials,
                         const uint8_t uid[UID_BYTES], uint8_t profileId);
    bool deriveSessionKeys();
    bool hasCompleteSessionContext() const;
    bool calculateHandshakeTag(const uint8_t packet[PACKET_BYTES],
                               Direction direction, uint8_t output[TAG_BYTES],
                               bool confirmation) const;
    bool calculateAdmissionTag(const uint8_t packet[PACKET_BYTES],
                               Direction direction, ControlOpcode opcode,
                               uint8_t output[TAG_BYTES]) const;
    bool calculatePacketTag(const uint8_t packet[PACKET_BYTES],
                            Direction direction, uint32_t counter,
                            uint8_t output[TAG_BYTES]) const;
    bool calculateBootstrapTag(const uint8_t packet[PACKET_BYTES],
                               Direction direction,
                               uint8_t output[TAG_BYTES]) const;
    const uint8_t *keyForDirection(Direction direction) const;
    bool directionIsOutbound(Direction direction) const;
    bool directionIsInbound(Direction direction) const;
    static bool constantTimeEqual(const uint8_t *left, const uint8_t *right,
                                  std::size_t length);
    static bool directionIsValid(Direction direction);
    static uint32_t load32(const uint8_t *input);
    static void store32(uint8_t *output, uint32_t value);
    static void wipe(void *data, std::size_t length);

    Role role_;
    Stage stage_;
    uint8_t linkKey_[LINK_KEY_BYTES];
    uint8_t pairId_[PAIR_ID_BYTES];
    uint32_t keyId_;
    uint32_t keyEpoch_;
    uint8_t uplinkKey_[SESSION_KEY_BYTES];
    uint8_t downlinkKey_[SESSION_KEY_BYTES];
    uint8_t uid_[UID_BYTES];
    uint8_t profileId_;
    uint8_t txNonce_[NONCE_BYTES];
    uint8_t rxNonce_[NONCE_BYTES];
    uint32_t txGeneration_;
    uint32_t rxGeneration_;
    uint8_t txNonceMask_;
    uint8_t rxNonceMask_;
    bool txGenerationPresent_;
    bool rxGenerationPresent_;
    bool freshnessProven_;
    bool localGenerationExposed_;
    uint8_t rxConfirmRepeats_;
    uint32_t sessionId_;
    uint32_t transmitCounter_;
    uint32_t receiveExpected_;
};

} // namespace securelrs
