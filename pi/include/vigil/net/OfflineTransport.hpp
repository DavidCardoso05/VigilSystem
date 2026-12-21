#pragma once
// OfflineTransport: a broker connection that never succeeds. main uses it when MQTT cannot be
// configured (broker.conf missing or incomplete, invalid home_id). CommThread then behaves as
// with a broker that is down: events stay PENDING and the RGB LED shows the loss.

#include "vigil/net/IMessageTransport.hpp"

namespace vigil {

class OfflineTransport final : public IMessageTransport {
public:
    static constexpr int kNotConfigured = -2000;  // not an MQTT or library code

    void startConnect() override {}
    OpResult connectResult() const override { return {OpState::FAILED, kNotConfigured}; }
    bool connected() const override { return false; }
    OpId publish(const OutMessage&, bool) override { return 0; }
    OpResult result(OpId) override { return {OpState::FAILED, kUnknownOp}; }
    std::optional<InMessage> tryReceive() override { return std::nullopt; }
    void close() override {}
};

}  // namespace vigil
