#include "vigil/net/MqttLink.hpp"

#include <mqtt/async_client.h>

#include <map>
#include <utility>

namespace vigil {

namespace {

constexpr int kQos = 1;
constexpr int kLibraryError = -1;   // a failure with no code of its own
constexpr int kFirstFailureReason = 0x80;

int asInt(mqtt::ReasonCode rc) {
    return static_cast<int>(rc);
}

// The broker's MQTT 5 reason code when it refused, otherwise the library's return code
// (negative). Only used for a token that did not succeed.
int failureCode(const mqtt::token& tok) {
    const int reason = asInt(tok.get_reason_code());
    if (reason >= kFirstFailureReason) {
        return reason;
    }
    const int rc = tok.get_return_code();
    return rc < 0 ? rc : kLibraryError;
}

bool succeeded(const mqtt::token& tok) {
    return tok.get_return_code() == 0 && asInt(tok.get_reason_code()) < kFirstFailureReason;
}

}  // namespace

struct MqttLink::Impl {
    explicit Impl(MqttConfig c)
        : cfg(std::move(c)),
          // No persistence: Clean Start 1, nothing is kept across connections.
          client(cfg.serverUri, cfg.clientId, mqtt::create_options(MQTTVERSION_5)),
          // Built as v5 from the start: options built from the v3 defaults keep the old C
          // struct, and Paho then never reports the broker's CONNACK reason code.
          options(MQTTVERSION_5) {
        options.set_clean_start(true);            // session expiry absent = 0
        options.set_keep_alive_interval(cfg.keepAlive);
        options.set_connect_timeout(cfg.connectTimeout);
        options.set_user_name(cfg.clientId);
        options.set_password(cfg.password);
        options.set_will_message(
            mqtt::message(cfg.will.topic, cfg.will.payload, kQos, cfg.will.retained));
        mqtt::ssl_options ssl;
        ssl.set_trust_store(cfg.caFile);
        ssl.set_enable_server_cert_auth(true);
        ssl.set_verify(true);  // also checks the server name in the certificate
        options.set_ssl(std::move(ssl));
        options.set_automatic_reconnect(false);   // CommThread owns the backoff
        client.start_consuming();                 // received messages wait in Paho's queue
    }

    // Moves the attempt on: CONNACK -> SUBACK -> result. Called by every query, so the
    // attempt advances at CommThread's pace without callbacks.
    void advance() {
        if (!attempting) {
            return;
        }
        if (!subscribeTok) {
            if (!connectTok || !connectTok->is_complete()) {
                return;
            }
            if (!succeeded(*connectTok)) {
                last = OpResult{OpState::FAILED, failureCode(*connectTok)};
                attempting = false;
                return;
            }
            subscribeTok = client.subscribe(cfg.cmdTopic, kQos);
            return;
        }
        if (!subscribeTok->is_complete()) {
            return;
        }
        attempting = false;
        int code = succeeded(*subscribeTok) ? 0 : failureCode(*subscribeTok);
        if (code == 0) {
            // MQTT 5: the SUBACK carries one reason code per topic; 0x80 or more is a refusal
            // (e.g. 0x87 when the ACL does not allow the device to read its command topic).
            // Kept by value: get_subscribe_response() returns a temporary.
            const mqtt::subscribe_response response = subscribeTok->get_subscribe_response();
            const auto& codes = response.get_reason_codes();
            if (!codes.empty() && asInt(codes.front()) >= kFirstFailureReason) {
                code = asInt(codes.front());
            }
        }
        if (code == 0) {
            session = true;
            last = OpResult{OpState::OK, 0};
        } else {
            // Connected but commands could never arrive: drop the connection (with the Will)
            // so the next attempt starts from scratch.
            last = OpResult{OpState::FAILED, code};
            disconnectWithWill();
        }
    }

    void forgetSession() {
        session = false;
        tracked.clear();
    }

    // DISCONNECT 0x04: the broker publishes the Will ("offline") at once. Bounded wait, only
    // used when closing or after a refused subscription.
    void disconnectWithWill() {
        forgetSession();
        if (!client.is_connected()) {
            return;
        }
        // v5() is required: with the default (v3) options Paho C ignores the reason code
        // without any error and sends 0x00, and the broker then discards the Will.
        mqtt::disconnect_options opts = mqtt::disconnect_options::v5();
        opts.set_reason_code(mqtt::ReasonCode::DISCONNECT_WITH_WILL_MESSAGE);
        opts.set_timeout(std::chrono::milliseconds(500));
        client.disconnect(opts)->wait_for(std::chrono::seconds(1));
    }

    MqttConfig cfg;
    mqtt::async_client client;
    mqtt::connect_options options;
    mqtt::token_ptr connectTok;
    mqtt::token_ptr subscribeTok;
    OpResult last;            // PENDING before the first attempt
    bool attempting = false;
    bool session = false;     // CONNACK + SUBACK succeeded and the link was not lost since
    std::map<OpId, mqtt::delivery_token_ptr> tracked;
    OpId nextOp = 1;          // 0 means "not tracked"
};

MqttLink::MqttLink(MqttConfig config) : impl_(std::make_unique<Impl>(std::move(config))) {}

MqttLink::~MqttLink() {
    close();  // before the client is destroyed: destroying it while connected sends 0x00
    try {
        impl_->client.stop_consuming();
    } catch (...) {
    }
}

void MqttLink::startConnect() noexcept {
    Impl& m = *impl_;
    if (m.attempting) {
        return;
    }
    try {
        m.forgetSession();
        m.subscribeTok.reset();
        m.last = OpResult{};
        m.attempting = true;
        m.connectTok = m.client.connect(m.options);
    } catch (const mqtt::exception& e) {
        m.attempting = false;
        const int rc = e.get_return_code();
        m.last = OpResult{OpState::FAILED, rc < 0 ? rc : kLibraryError};
    } catch (...) {
        m.attempting = false;
        m.last = OpResult{OpState::FAILED, kLibraryError};
    }
}

OpResult MqttLink::connectResult() const noexcept {
    try {
        impl_->advance();
    } catch (...) {
        impl_->attempting = false;
        impl_->last = OpResult{OpState::FAILED, kLibraryError};
    }
    return impl_->last;
}

bool MqttLink::connected() const noexcept {
    try {
        impl_->advance();
        if (impl_->session && !impl_->client.is_connected()) {
            impl_->forgetSession();  // lost: keep-alive timeout, broker gone, Wi-Fi down
        }
    } catch (...) {
        impl_->forgetSession();
    }
    return impl_->session;
}

OpId MqttLink::publish(const OutMessage& msg, bool track) noexcept {
    Impl& m = *impl_;
    try {
        if (!m.session || !m.client.is_connected()) {
            return 0;
        }
        mqtt::delivery_token_ptr tok =
            m.client.publish(mqtt::make_message(msg.topic, msg.payload, kQos, msg.retained));
        if (!track) {
            return 0;
        }
        const OpId id = m.nextOp++;
        if (m.nextOp == 0) {
            m.nextOp = 1;
        }
        m.tracked[id] = std::move(tok);
        return id;
    } catch (...) {
        return 0;
    }
}

OpResult MqttLink::result(OpId id) noexcept {
    Impl& m = *impl_;
    try {
        const auto it = m.tracked.find(id);
        if (it == m.tracked.end()) {
            return OpResult{OpState::FAILED, kUnknownOp};
        }
        const mqtt::delivery_token& tok = *it->second;
        if (!tok.is_complete()) {
            return OpResult{};
        }
        const OpResult r = succeeded(tok) ? OpResult{OpState::OK, 0}
                                          : OpResult{OpState::FAILED, failureCode(tok)};
        m.tracked.erase(it);  // read once
        return r;
    } catch (...) {
        return OpResult{OpState::FAILED, kLibraryError};
    }
}

std::optional<InMessage> MqttLink::tryReceive() noexcept {
    try {
        mqtt::const_message_ptr msg;
        while (impl_->client.try_consume_message(&msg)) {
            if (!msg) {
                continue;  // the empty marker Paho queues when the connection is lost
            }
            InMessage in;
            in.topic = msg->get_topic();
            in.payload = msg->get_payload_str();
            in.retained = msg->is_retained();
            in.hasExpiry =
                msg->get_properties().contains(mqtt::property::MESSAGE_EXPIRY_INTERVAL);
            return in;
        }
    } catch (...) {
    }
    return std::nullopt;
}

void MqttLink::close() noexcept {
    try {
        impl_->attempting = false;
        impl_->disconnectWithWill();
    } catch (...) {
    }
}

}  // namespace vigil
