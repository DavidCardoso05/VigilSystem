#pragma once
// MqttLink: IMessageTransport over Eclipse Paho MQTT C++ (MQTT 5, TLS). The only class that
// includes Paho: its types stay in MqttLink.cpp (pimpl), so changing the library touches
// this class only.
//
// Connection: Clean Start 1 and no session kept by the broker (commands sent while the Pi is
// offline are discarded), keep-alive 30 s, Last Will {"state":"offline"} retained, TLS with
// the CA and the server name verified (never plain MQTT), no automatic reconnection: each
// attempt is started by CommThread, which owns the backoff. An attempt is OK only after the
// CONNACK and the SUBACK of the command topic.
//
// Received messages wait in Paho's own internal queue (consumer mode) until tryReceive();
// no callback of ours runs on Paho's threads.
//
// close() and the destructor send DISCONNECT with reason 0x04 ("disconnect with Will
// message"), so the broker publishes "offline" at once. A plain DISCONNECT (0x00) would make
// the broker discard the Will and leave "online" retained while the Pi is off; destroying a
// connected Paho client sends exactly that, which is why the destructor closes first.
//
// Every method except the constructor is noexcept: a library exception becomes a FAILED
// result or "not connected". One owner (CommThread).

#include <chrono>
#include <memory>
#include <optional>
#include <string>

#include "vigil/net/IMessageTransport.hpp"
#include "vigil/net/Messages.hpp"

namespace vigil {

// Built by main from broker.conf and Protocol (or by the L2 test from the environment).
struct MqttConfig {
    std::string serverUri;     // "ssl://host:8883"
    std::string caFile;        // CA certificate that signed the broker's certificate
    std::string clientId;      // Protocol::clientId(), also the username
    std::string password;      // never logged
    std::string cmdTopic;      // Protocol::cmdTopic()
    OutMessage will;           // Protocol::will()
    std::chrono::seconds keepAlive{30};
    std::chrono::seconds connectTimeout{10};
};

class MqttLink final : public IMessageTransport {
public:
    // Creates the client (no connection yet). Throws on an invalid URI or option: start-up.
    explicit MqttLink(MqttConfig config);
    ~MqttLink() override;  // close(), then the client is destroyed

    MqttLink(const MqttLink&) = delete;
    MqttLink& operator=(const MqttLink&) = delete;

    void startConnect() noexcept override;
    OpResult connectResult() const noexcept override;
    bool connected() const noexcept override;
    OpId publish(const OutMessage& msg, bool track) noexcept override;
    OpResult result(OpId id) noexcept override;
    std::optional<InMessage> tryReceive() noexcept override;
    void close() noexcept override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace vigil
