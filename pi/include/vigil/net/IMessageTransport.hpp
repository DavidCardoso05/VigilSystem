#pragma once
// IMessageTransport: the broker connection as CommThread sees it. MqttLink implements it with
// Paho; the tests use a fake, so CommThread and OutboxPublisher are tested without a broker.
//
// One owner: only CommThread calls it, never two threads. Nothing here waits: CommThread asks
// on every wake-up (at most every 100 ms) instead of receiving callbacks, so no notification
// can be lost and the library never calls into our code from its own threads.

#include <cstdint>
#include <optional>

#include "vigil/net/Messages.hpp"

namespace vigil {

using OpId = std::uint32_t;   // a tracked publish; 0 = not tracked

enum class OpState : std::uint8_t { PENDING, OK, FAILED };

// code: the MQTT reason code sent by the broker (e.g. 0x86 bad username or password,
// 0x87 not authorized, 0x97 quota exceeded), or a negative library error. Success codes
// (below 0x80, e.g. 0x10 "no matching subscribers") are reported as OK.
struct OpResult {
    OpState state = OpState::PENDING;
    int code = 0;
};

// The code of result() for an id the transport does not know: never tracked, already read,
// or forgotten when the link was lost.
inline constexpr int kUnknownOp = -1000;

class IMessageTransport {
public:
    virtual ~IMessageTransport() = default;

    // Starts one connection attempt and returns at once; ignored while one is in progress.
    // The attempt succeeds only after the CONNACK *and* the SUBACK for the command topic the
    // transport was built with: a refused subscription (ACL) is a failed attempt, so a
    // successful one always means "commands can arrive".
    virtual void startConnect() = 0;

    // Result of the last attempt: PENDING while it is in progress, and before the first one.
    virtual OpResult connectResult() const = 0;

    // True while the session of the last successful attempt is up.
    virtual bool connected() const = 0;

    // Publishes with QoS 1 and returns at once. With track = true the PUBACK can be read
    // with result(); otherwise nothing is kept and 0 is returned. Also 0 when the message
    // could not be queued at all (not connected).
    virtual OpId publish(const OutMessage& msg, bool track) = 0;

    // PUBACK of a tracked publish. A completed result (OK or FAILED) is returned once and
    // then forgotten; later calls return FAILED / kUnknownOp. Every tracked publish is also
    // forgotten when the link is lost.
    virtual OpResult result(OpId id) = 0;

    // The next received message, or nullopt. Never waits.
    virtual std::optional<InMessage> tryReceive() = 0;

    // Ends the session so that the broker publishes the Last Will at once ("offline").
    virtual void close() = 0;
};

}  // namespace vigil
