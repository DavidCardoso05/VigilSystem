// L1 tests for Protocol: the topic, retained flag and JSON of every outgoing message, and the
// validation of incoming commands. The payloads are compared as exact text: the app drops
// exact duplicates, so the same message must always be written the same way.
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "vigil/net/Protocol.hpp"

using namespace vigil;

namespace {

const std::string kTime = "2026-12-21T10:00:00Z";

std::string text(const PinDigits& p) {
    return std::string(p.data(), p.size());
}

InMessage cmd(const std::string& payload) {
    return InMessage{"vigil/home1/cmd", payload, false, true};
}

class ProtocolTest : public ::testing::Test {
protected:
    // nullopt expected; returns the reason given.
    std::string rejected(const InMessage& msg) {
        const char* reason = nullptr;
        const std::optional<ParsedCommand> c = p.parseCommand(msg, &reason);
        EXPECT_FALSE(c.has_value());
        return reason != nullptr ? reason : "";
    }

    Protocol p{"home1"};
};

}  // namespace

// ---- home_id and names --------------------------------------------------------------------

TEST(ProtocolHomeId, AcceptsLowercaseDigitsAndDash) {
    EXPECT_TRUE(Protocol::validHomeId("home1"));
    EXPECT_TRUE(Protocol::validHomeId("casa-da-ana-2"));
    EXPECT_TRUE(Protocol::validHomeId(std::string(32, 'a')));
}

TEST(ProtocolHomeId, RejectsEmptyTooLongAndTopicCharacters) {
    EXPECT_FALSE(Protocol::validHomeId(""));
    EXPECT_FALSE(Protocol::validHomeId(std::string(33, 'a')));
    EXPECT_FALSE(Protocol::validHomeId("home/1"));
    EXPECT_FALSE(Protocol::validHomeId("home+"));
    EXPECT_FALSE(Protocol::validHomeId("home#"));
    EXPECT_FALSE(Protocol::validHomeId("Home1"));
    EXPECT_THROW(Protocol{"home/1"}, std::invalid_argument);
}

TEST_F(ProtocolTest, ClientIdAndCommandTopicComeFromTheHomeId) {
    EXPECT_EQ(p.clientId(), "vigil-device-home1");
    EXPECT_EQ(p.cmdTopic(), "vigil/home1/cmd");
    EXPECT_EQ(Protocol{"home2"}.cmdTopic(), "vigil/home2/cmd");
}

// ---- outgoing messages --------------------------------------------------------------------

TEST_F(ProtocolTest, WillIsOfflineRetainedOnConnection) {
    const OutMessage m = p.will();
    EXPECT_EQ(m.topic, "vigil/home1/connection");
    EXPECT_EQ(m.payload, R"({"state":"offline"})");
    EXPECT_TRUE(m.retained);
}

TEST_F(ProtocolTest, OnlineIsRetainedWithItsTime) {
    const OutMessage m = p.online(kTime);
    EXPECT_EQ(m.topic, "vigil/home1/connection");
    EXPECT_EQ(m.payload, R"({"state":"online","timestamp":"2026-12-21T10:00:00Z"})");
    EXPECT_TRUE(m.retained);
}

TEST_F(ProtocolTest, StatusIsRetainedWithEveryField) {
    const OutMessage m =
        p.status(PublishStatus{ArmedStatus::INTRUSION_ALARM, FireStatus::SILENCED,
                               PowerStatus::BATTERY},
                 kTime);
    EXPECT_EQ(m.topic, "vigil/home1/status");
    EXPECT_EQ(m.payload,
              R"({"armed_state":"INTRUSION_ALARM","fire_state":"SILENCED",)"
              R"("power_source":"BATTERY","timestamp":"2026-12-21T10:00:00Z"})");
    EXPECT_TRUE(m.retained);
}

TEST_F(ProtocolTest, AlertsGoToTheAlertTopic) {
    const OutMessage m = p.event(StoredEvent{57, "FIRE_ALARM", kTime, std::string("DETECTED")});
    EXPECT_EQ(m.topic, "vigil/home1/alert");
    EXPECT_EQ(m.payload, R"({"event_id":57,"event_type":"FIRE_ALARM",)"
                         R"("timestamp":"2026-12-21T10:00:00Z","details":"DETECTED"})");
    EXPECT_FALSE(m.retained);
    EXPECT_EQ(p.event(StoredEvent{1, "PIN_LOCKOUT", kTime, std::string("REMOTE")}).topic,
              "vigil/home1/alert");
}

TEST_F(ProtocolTest, LogEventsGoToTheEventTopic) {
    for (const char* type : {"ARMED", "DISARMED", "WRONG_PIN", "PIN_CHANGED"}) {
        EXPECT_EQ(p.event(StoredEvent{1, type, kTime, std::nullopt}).topic,
                  "vigil/home1/event")
            << type;
    }
}

TEST_F(ProtocolTest, MissingDetailsIsJsonNull) {
    const OutMessage m = p.event(StoredEvent{3, "HAZARD_CLEARED", kTime, std::nullopt});
    EXPECT_EQ(m.payload, R"({"event_id":3,"event_type":"HAZARD_CLEARED",)"
                         R"("timestamp":"2026-12-21T10:00:00Z","details":null})");
}

TEST_F(ProtocolTest, ResponseWithoutDetail) {
    const OutMessage m = p.response("vigil-app-1a2b3c4d-18", Reply{7, ReplyResult::OK, 0});
    EXPECT_EQ(m.topic, "vigil/home1/response");
    EXPECT_EQ(m.payload, R"({"request_id":"vigil-app-1a2b3c4d-18","result":"OK"})");
    EXPECT_FALSE(m.retained);
    EXPECT_EQ(p.response("r", Reply{7, ReplyResult::ALREADY_ARMED, 0}).payload,
              R"({"request_id":"r","result":"ALREADY_ARMED"})");
}

TEST_F(ProtocolTest, LockedOutCarriesTheMinutesLeft) {
    EXPECT_EQ(p.response("r", Reply{1, ReplyResult::LOCKED_OUT, 4}).payload,
              R"({"request_id":"r","result":"LOCKED_OUT","detail":"4"})");
}

TEST_F(ProtocolTest, InvalidNewPinCarriesTheRule) {
    EXPECT_EQ(p.response("r", Reply{1, ReplyResult::INVALID_NEW_PIN, 0}).payload,
              R"({"request_id":"r","result":"INVALID_NEW_PIN","detail":"4-6 digits"})");
}

TEST_F(ProtocolTest, SaveBusyIsSentAsSaveFailedWithBusy) {
    EXPECT_EQ(p.response("r", Reply{1, ReplyResult::SAVE_BUSY, 0}).payload,
              R"({"request_id":"r","result":"SAVE_FAILED","detail":"BUSY"})");
    EXPECT_EQ(p.response("r", Reply{1, ReplyResult::SAVE_FAILED, 0}).payload,
              R"({"request_id":"r","result":"SAVE_FAILED"})");
}

TEST_F(ProtocolTest, ResponseEscapesTheRequestId) {
    EXPECT_EQ(p.response(R"(a"b)", Reply{1, ReplyResult::OK, 0}).payload,
              R"({"request_id":"a\"b","result":"OK"})");
}

// ---- incoming commands: accepted ----------------------------------------------------------

TEST_F(ProtocolTest, ParsesArm) {
    const auto c = p.parseCommand(cmd(R"({"request_id":"vigil-app-1a2b3c4d-17","type":"arm"})"));
    ASSERT_TRUE(c.has_value());
    EXPECT_EQ(c->type, CommandType::ARM);
    EXPECT_EQ(c->requestId, "vigil-app-1a2b3c4d-17");
    EXPECT_TRUE(c->pin.empty());
}

TEST_F(ProtocolTest, ParsesDisarmWithItsPin) {
    const auto c = p.parseCommand(cmd(R"({"request_id":"x","type":"disarm","pin":"1234"})"));
    ASSERT_TRUE(c.has_value());
    EXPECT_EQ(c->type, CommandType::DISARM);
    EXPECT_EQ(text(c->pin), "1234");
}

TEST_F(ProtocolTest, ParsesChangePinWithBothPins) {
    const auto c = p.parseCommand(
        cmd(R"({"request_id":"x","type":"change_pin","pin":"1234","new_pin":"567890"})"));
    ASSERT_TRUE(c.has_value());
    EXPECT_EQ(c->type, CommandType::CHANGE_PIN);
    EXPECT_EQ(text(c->pin), "1234");
    EXPECT_EQ(text(c->newPin), "567890");
}

TEST_F(ProtocolTest, PinThatIsNotOneToEightDigitsArrivesEmpty) {
    // Still a command: AlarmLogic answers INVALID_PIN / INVALID_NEW_PIN.
    const auto letters = p.parseCommand(cmd(R"({"request_id":"x","type":"disarm","pin":"12a4"})"));
    ASSERT_TRUE(letters.has_value());
    EXPECT_TRUE(letters->pin.empty());
    const auto nine = p.parseCommand(
        cmd(R"({"request_id":"x","type":"change_pin","pin":"1234","new_pin":"123456789"})"));
    ASSERT_TRUE(nine.has_value());
    EXPECT_EQ(text(nine->pin), "1234");
    EXPECT_TRUE(nine->newPin.empty());
}

TEST_F(ProtocolTest, ExtraFieldsAreIgnored) {
    const auto c = p.parseCommand(
        cmd(R"({"request_id":"x","type":"arm","pin":"1234","app_version":3})"));
    ASSERT_TRUE(c.has_value());
    EXPECT_EQ(c->type, CommandType::ARM);
}

// ---- incoming commands: ignored, with a reason --------------------------------------------

TEST_F(ProtocolTest, RetainedOrNonExpiringOrWrongTopicIsIgnored) {
    const std::string ok = R"({"request_id":"x","type":"arm"})";
    EXPECT_EQ(rejected(InMessage{"vigil/home1/cmd", ok, true, true}), "retained");
    EXPECT_EQ(rejected(InMessage{"vigil/home1/cmd", ok, false, false}), "no message expiry");
    EXPECT_EQ(rejected(InMessage{"vigil/home2/cmd", ok, false, true}), "wrong topic");
}

TEST_F(ProtocolTest, TooLargePayloadIsIgnoredBeforeParsing) {
    const std::string big =
        R"({"request_id":"x","type":"arm","pad":")" + std::string(600, 'a') + R"("})";
    EXPECT_EQ(rejected(cmd(big)), "too large");
}

TEST_F(ProtocolTest, BrokenJsonOrNotAnObjectIsIgnored) {
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x","type":)")), "not a JSON object");
    EXPECT_EQ(rejected(cmd(R"(["arm"])")), "not a JSON object");
    EXPECT_EQ(rejected(cmd("")), "not a JSON object");
}

TEST_F(ProtocolTest, MissingEmptyOrLongRequestIdIsIgnored) {
    EXPECT_EQ(rejected(cmd(R"({"type":"arm"})")), "bad request_id");
    EXPECT_EQ(rejected(cmd(R"({"request_id":"","type":"arm"})")), "bad request_id");
    EXPECT_EQ(rejected(cmd(R"({"request_id":18,"type":"arm"})")), "bad request_id");
    const std::string longId = std::string(65, 'r');
    EXPECT_EQ(rejected(cmd(R"({"request_id":")" + longId + R"(","type":"arm"})")),
              "bad request_id");
    const std::string maxId = std::string(64, 'r');
    EXPECT_TRUE(
        p.parseCommand(cmd(R"({"request_id":")" + maxId + R"(","type":"arm"})")).has_value());
}

TEST_F(ProtocolTest, UnknownTypeIsIgnored) {
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x","type":"get_events","since":42})")),
              "unknown type");
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x","type":"reboot"})")), "unknown type");
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x"})")), "unknown type");
}

TEST_F(ProtocolTest, PinMustBeAJsonString) {
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x","type":"disarm"})")), "missing pin");
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x","type":"disarm","pin":1234})")), "missing pin");
    EXPECT_EQ(rejected(cmd(R"({"request_id":"x","type":"change_pin","pin":"1234"})")),
              "missing new_pin");
}
