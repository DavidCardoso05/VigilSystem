// L2 tests: MqttLink and CommThread against a real broker (the local Mosquitto with the same
// users, ACL and TLS as EMQX). Label "l2"; every test is skipped unless these are set
// (cloud/mosquitto/setup.sh writes them to secrets/local.env):
//
//   VIGIL_L2_URI                ssl://localhost:8883
//   VIGIL_L2_CA                 path of the test CA certificate
//   VIGIL_L2_DEVICE_PASS_FILE   file with the password of vigil-device-home1
//   VIGIL_L2_APP_PASS_FILE      file with the password of vigil-app-home1
//   VIGIL_L2_HOME2_PASS_FILE    file with the password of vigil-device-home2 (ACL test only)
//
// File paths, not passwords: the passwords never go into the environment.
// The test itself plays the app (a second Paho client with the app's user).
// Run: set -a; source secrets/local.env; set +a; ctest --test-dir pi/build -L l2
#include <gtest/gtest.h>

#include <mqtt/async_client.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <string>
#include <thread>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/net/MqttLink.hpp"
#include "vigil/net/OutboxPublisher.hpp"
#include "vigil/net/Protocol.hpp"
#include "vigil/net/ReconnectBackoff.hpp"
#include "vigil/storage/Database.hpp"
#include "vigil/storage/EventStore.hpp"
#include "vigil/storage/PinStore.hpp"
#include "vigil/threads/CommThread.hpp"

using namespace vigil;
using namespace std::chrono_literals;

namespace {

std::string env(const char* name) {
    const char* v = std::getenv(name);
    return v != nullptr ? v : "";
}

// The password in the file named by the variable (trailing newline removed); "" if unset.
std::string password(const char* fileVariable) {
    const std::string path = env(fileVariable);
    if (path.empty()) {
        return "";
    }
    std::ifstream in(path);
    std::string text;
    std::getline(in, text);
    while (!text.empty() && (text.back() == '\r' || text.back() == ' ')) {
        text.pop_back();
    }
    return text;
}

bool configured() {
    return !env("VIGIL_L2_URI").empty() && !env("VIGIL_L2_CA").empty() &&
           !password("VIGIL_L2_DEVICE_PASS_FILE").empty() &&
           !password("VIGIL_L2_APP_PASS_FILE").empty();
}

template <typename Pred>
bool eventually(Pred pred, Duration timeout = 10000ms) {
    const Time end = Clock::now() + timeout;
    while (Clock::now() < end) {
        if (pred()) {
            return true;
        }
        std::this_thread::sleep_for(10ms);
    }
    return pred();
}

MqttConfig deviceConfig(const Protocol& p, const std::string& password) {
    MqttConfig c;
    c.serverUri = env("VIGIL_L2_URI");
    c.caFile = env("VIGIL_L2_CA");
    c.clientId = p.clientId();
    c.password = password;
    c.cmdTopic = p.cmdTopic();
    c.will = p.will();
    return c;
}

OpResult waitConnect(MqttLink& link) {
    link.startConnect();
    OpResult r;
    eventually([&] {
        r = link.connectResult();
        return r.state != OpState::PENDING;
    });
    return r;
}

// The app: user vigil-app-home1, subscribed to everything the Pi publishes.
class App {
public:
    App() : client_(env("VIGIL_L2_URI"), "vigil-app-l2test", mqtt::create_options(MQTTVERSION_5)) {
        mqtt::connect_options o(MQTTVERSION_5);
        o.set_clean_start(true);
        o.set_user_name("vigil-app-home1");
        o.set_password(password("VIGIL_L2_APP_PASS_FILE"));
        mqtt::ssl_options ssl;
        ssl.set_trust_store(env("VIGIL_L2_CA"));
        ssl.set_enable_server_cert_auth(true);
        o.set_ssl(std::move(ssl));
        client_.start_consuming();
        client_.connect(o)->wait_for(10s);
        // One by one, as the app must do: EMQX refuses "vigil/home1/#", because its rules allow
        // the exact topics only (Mosquitto accepts it and hides the difference).
        for (const char* topic : {"status", "alert", "event", "response", "connection"}) {
            client_.subscribe(std::string("vigil/home1/") + topic, 1)->wait_for(10s);
        }
    }
    ~App() {
        try {
            client_.disconnect()->wait_for(2s);
        } catch (...) {
        }
    }

    void sendCommand(const std::string& payload) {
        auto msg = mqtt::make_message("vigil/home1/cmd", payload, 1, false);
        mqtt::properties props;
        props.add(mqtt::property(mqtt::property::MESSAGE_EXPIRY_INTERVAL, 30));
        msg->set_properties(props);
        client_.publish(msg)->wait_for(10s);
    }

    // The next message on `topic` whose payload contains `part`, within the timeout.
    std::optional<std::string> waitFor(const std::string& topic, const std::string& part,
                                       Duration timeout = 10000ms) {
        const Time end = Clock::now() + timeout;
        while (Clock::now() < end) {
            mqtt::const_message_ptr m;
            if (client_.try_consume_message_for(&m, 50ms) && m && m->get_topic() == topic &&
                m->get_payload_str().find(part) != std::string::npos) {
                return m->get_payload_str();
            }
        }
        return std::nullopt;
    }

private:
    mqtt::async_client client_;
};

class L2 : public ::testing::Test {
protected:
    void SetUp() override {
        if (!configured()) {
            GTEST_SKIP() << "VIGIL_L2_* not set: no broker for the L2 tests";
        }
    }
    Protocol protocol{"home1"};
};

}  // namespace

TEST_F(L2, ConnectsWithTlsAndSubscribesTheCommandTopic) {
    MqttLink link{deviceConfig(protocol, password("VIGIL_L2_DEVICE_PASS_FILE"))};
    const OpResult r = waitConnect(link);
    EXPECT_EQ(r.state, OpState::OK) << "code " << r.code;
    EXPECT_TRUE(link.connected());
}

TEST_F(L2, WrongPasswordFailsWithTheBrokersReasonCode) {
    MqttLink link{deviceConfig(protocol, "wrong-password")};
    const OpResult r = waitConnect(link);
    EXPECT_EQ(r.state, OpState::FAILED);
    EXPECT_TRUE(r.code == 0x86 || r.code == 0x87) << "code " << r.code;  // bad user/pass, not authorized
    EXPECT_FALSE(link.connected());
}

TEST_F(L2, AnotherHomesCommandTopicIsRefusedByTheAcl) {
    if (password("VIGIL_L2_HOME2_PASS_FILE").empty()) {
        GTEST_SKIP() << "VIGIL_L2_HOME2_PASS_FILE not set";
    }
    const Protocol home2{"home2"};
    MqttConfig c = deviceConfig(home2, password("VIGIL_L2_HOME2_PASS_FILE"));
    c.cmdTopic = protocol.cmdTopic();  // home2's device tries to read home1's commands
    MqttLink link{c};
    const OpResult r = waitConnect(link);
    if (r.state == OpState::FAILED) {
        EXPECT_GE(r.code, 0x80) << "code " << r.code;  // the broker refused the SUBSCRIBE
        return;
    }
    // Mosquitto 2.0.18 grants a SUBSCRIBE its ACL forbids and then never delivers: the
    // isolation still holds, but the refusal is not visible as a failed attempt.
    ASSERT_EQ(r.state, OpState::OK) << "code " << r.code;
    App app;
    app.sendCommand(R"({"request_id":"l2-cross","type":"arm"})");
    std::this_thread::sleep_for(2s);
    EXPECT_FALSE(link.tryReceive().has_value()) << "home2's device received a home1 command";
}

TEST_F(L2, CommandFromTheAppArrivesWithItsExpiry) {
    MqttLink link{deviceConfig(protocol, password("VIGIL_L2_DEVICE_PASS_FILE"))};
    ASSERT_EQ(waitConnect(link).state, OpState::OK);
    App app;
    app.sendCommand(R"({"request_id":"l2-1","type":"arm"})");
    std::optional<InMessage> in;
    ASSERT_TRUE(eventually([&] { return (in = link.tryReceive()).has_value(); }));
    EXPECT_EQ(in->topic, "vigil/home1/cmd");
    EXPECT_TRUE(in->hasExpiry);
    EXPECT_FALSE(in->retained);
    EXPECT_TRUE(protocol.parseCommand(*in).has_value());
}

TEST_F(L2, TrackedPublishGetsItsPuback) {
    MqttLink link{deviceConfig(protocol, password("VIGIL_L2_DEVICE_PASS_FILE"))};
    ASSERT_EQ(waitConnect(link).state, OpState::OK);
    const OpId id =
        link.publish(protocol.event(StoredEvent{1, "ARMED", "2026-12-21T10:00:00Z", "LOCAL"}), true);
    ASSERT_NE(id, 0u);
    OpResult r;
    ASSERT_TRUE(eventually([&] { return (r = link.result(id)).state != OpState::PENDING; }));
    EXPECT_EQ(r.state, OpState::OK) << "code " << r.code;
    EXPECT_EQ(link.result(id).code, kUnknownOp);  // read once
}

TEST_F(L2, CloseMakesTheBrokerPublishOfflineAtOnce) {
    // AT-15: DISCONNECT 0x04. Without it the broker would discard the Will (0x00) or wait
    // for the keep-alive (about 45 s); the test allows 5 s.
    App app;
    MqttLink link{deviceConfig(protocol, password("VIGIL_L2_DEVICE_PASS_FILE"))};
    ASSERT_EQ(waitConnect(link).state, OpState::OK);
    link.publish(protocol.online("2026-12-21T10:00:00Z"), false);
    ASSERT_TRUE(app.waitFor("vigil/home1/connection", "online").has_value());
    link.close();
    EXPECT_TRUE(app.waitFor("vigil/home1/connection", "offline", 5000ms).has_value());
    EXPECT_FALSE(link.connected());
}

TEST_F(L2, CommandAndReplyEndToEndThroughCommThread) {
    BlockingQueue<CommCommand> comm{16};
    BlockingQueue<Event> events{16};
    Database db{":memory:"};
    EventStore store{db};
    PinStore pins{db};
    MqttLink link{deviceConfig(protocol, password("VIGIL_L2_DEVICE_PASS_FILE"))};
    OutboxPublisher outbox{store, protocol, link};
    ReconnectBackoff backoff{1};
    App app;
    CommThread thread{comm, events, link, protocol, store, pins, outbox, backoff};
    thread.start();

    // The test plays the controller. Pops events until one of `type` arrives.
    std::optional<Event> ev;
    const auto waitEvent = [&](EventType type) {
        return eventually([&] {
            while ((ev = events.tryPop())) {
                if (ev->type == type) {
                    return true;
                }
            }
            return false;
        });
    };
    // Not the app's view of "online": a retained one from an earlier test would match at
    // once, before the command topic is subscribed.
    ASSERT_TRUE(waitEvent(EventType::EVT_NET_CONNECTED));

    app.sendCommand(R"({"request_id":"vigil-app-l2-7","type":"disarm","pin":"1234"})");
    ASSERT_TRUE(waitEvent(EventType::EVT_REMOTE_DISARM));
    ASSERT_TRUE(comm.tryPush(Reply{ev->requestRef, ReplyResult::ALREADY_DISARMED, 0}));
    const std::optional<std::string> resp = app.waitFor("vigil/home1/response", "vigil-app-l2-7");
    ASSERT_TRUE(resp.has_value());
    EXPECT_EQ(*resp, R"({"request_id":"vigil-app-l2-7","result":"ALREADY_DISARMED"})");

    // An event goes through the outbox and is marked SENT on its PUBACK.
    ASSERT_TRUE(comm.tryPush(RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED}));
    EXPECT_TRUE(app.waitFor("vigil/home1/alert", "FIRE_ALARM").has_value());
    thread.stop();
    link.close();
}
