#include "vigil/net/Protocol.hpp"

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <utility>

namespace vigil {

namespace {

// ordered_json keeps the keys in the order written here, the order of the documented
// examples; the plain json type would sort them.
using Json = nlohmann::ordered_json;

std::string dump(const Json& j) {
    // Compact; `replace` turns invalid UTF-8 into U+FFFD instead of throwing (our data is
    // valid UTF-8, and a request_id was already validated by the parser).
    return j.dump(-1, ' ', false, Json::error_handler_t::replace);
}

// No `default:` in these switches: the compiler warns when an enumerator is added.
const char* armedText(ArmedStatus s) {
    switch (s) {
        case ArmedStatus::DISARMED:        return "DISARMED";
        case ArmedStatus::ARMED:           return "ARMED";
        case ArmedStatus::INTRUSION_ALARM: return "INTRUSION_ALARM";
    }
    return "DISARMED";  // unreachable
}

const char* fireText(FireStatus s) {
    switch (s) {
        case FireStatus::NORMAL:     return "NORMAL";
        case FireStatus::FIRE_ALARM: return "FIRE_ALARM";
        case FireStatus::SILENCED:   return "SILENCED";
    }
    return "NORMAL";  // unreachable
}

const char* powerText(PowerStatus s) {
    switch (s) {
        case PowerStatus::GRID:    return "GRID";
        case PowerStatus::BATTERY: return "BATTERY";
    }
    return "GRID";  // unreachable
}

const char* resultText(ReplyResult r) {
    switch (r) {
        case ReplyResult::OK:                   return "OK";
        case ReplyResult::ALREADY_ARMED:        return "ALREADY_ARMED";
        case ReplyResult::ALREADY_DISARMED:     return "ALREADY_DISARMED";
        case ReplyResult::REJECTED_FIRE_ACTIVE: return "REJECTED_FIRE_ACTIVE";
        case ReplyResult::LOCKED_OUT:           return "LOCKED_OUT";
        case ReplyResult::INVALID_PIN:          return "INVALID_PIN";
        case ReplyResult::INVALID_NEW_PIN:      return "INVALID_NEW_PIN";
        case ReplyResult::SAVE_FAILED:          return "SAVE_FAILED";
        case ReplyResult::SAVE_BUSY:            return "SAVE_FAILED";  // detail "BUSY"
    }
    return "SAVE_FAILED";  // unreachable
}

// Log events only fill the app's list; every other event is an alert that notifies the
// phone. The type is the text stored in EVENT_LOG (only the storage converts enums).
bool isLogEvent(const std::string& type) {
    return type == "ARMED" || type == "DISARMED" || type == "WRONG_PIN" ||
           type == "PIN_CHANGED";
}

// Anything that is not 1 to 8 digits gives an empty PinDigits (assign stores nothing).
PinDigits digitsOf(const std::string& text) {
    PinDigits pin;
    pin.assign(text.data(), text.size());
    return pin;
}

}  // namespace

bool Protocol::validHomeId(std::string_view homeId) {
    if (homeId.empty() || homeId.size() > kMaxHomeIdChars) {
        return false;
    }
    for (const char c : homeId) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        if (!ok) {
            return false;
        }
    }
    return true;
}

Protocol::Protocol(std::string homeId) {
    if (!validHomeId(homeId)) {
        throw std::invalid_argument("Protocol: invalid home_id");
    }
    const std::string base = "vigil/" + homeId + "/";
    clientId_ = "vigil-device-" + homeId;
    statusTopic_ = base + "status";
    connectionTopic_ = base + "connection";
    alertTopic_ = base + "alert";
    eventTopic_ = base + "event";
    responseTopic_ = base + "response";
    cmdTopic_ = base + "cmd";
}

OutMessage Protocol::will() const {
    return OutMessage{connectionTopic_, R"({"state":"offline"})", true};
}

OutMessage Protocol::online(std::string_view isoTime) const {
    Json j;
    j["state"] = "online";
    j["timestamp"] = isoTime;
    return OutMessage{connectionTopic_, dump(j), true};
}

OutMessage Protocol::status(const PublishStatus& s, std::string_view isoTime) const {
    Json j;
    j["armed_state"] = armedText(s.armed);
    j["fire_state"] = fireText(s.fire);
    j["power_source"] = powerText(s.power);
    j["timestamp"] = isoTime;
    return OutMessage{statusTopic_, dump(j), true};
}

OutMessage Protocol::event(const StoredEvent& e) const {
    Json j;
    j["event_id"] = e.id;
    j["event_type"] = e.type;
    j["timestamp"] = e.timestamp;
    if (e.details) {
        j["details"] = *e.details;
    } else {
        j["details"] = nullptr;
    }
    return OutMessage{isLogEvent(e.type) ? eventTopic_ : alertTopic_, dump(j), false};
}

OutMessage Protocol::response(std::string_view requestId, const Reply& r) const {
    Json j;
    j["request_id"] = requestId;
    j["result"] = resultText(r.result);
    // `detail` only where the app uses or documents it; absent otherwise.
    switch (r.result) {
        case ReplyResult::LOCKED_OUT:
            j["detail"] = std::to_string(r.minutesLeft);
            break;
        case ReplyResult::INVALID_NEW_PIN:
            j["detail"] = "4-6 digits";
            break;
        case ReplyResult::SAVE_BUSY:
            j["detail"] = "BUSY";
            break;
        case ReplyResult::OK:
        case ReplyResult::ALREADY_ARMED:
        case ReplyResult::ALREADY_DISARMED:
        case ReplyResult::REJECTED_FIRE_ACTIVE:
        case ReplyResult::INVALID_PIN:
        case ReplyResult::SAVE_FAILED:
            break;
    }
    return OutMessage{responseTopic_, dump(j), false};
}

// One function-try-block: the whole body is inside the try, so nothing the JSON library
// throws (a value of an unexpected type, std::bad_alloc) can reach CommThread.
std::optional<ParsedCommand> Protocol::parseCommand(const InMessage& msg,
                                                    const char** reason) const noexcept
try {
    const auto reject = [reason](const char* why) -> std::optional<ParsedCommand> {
        if (reason != nullptr) {
            *reason = why;
        }
        return std::nullopt;
    };

    // Checks before parsing: a retained or non-expiring command could be an old one.
    if (msg.topic != cmdTopic_) {
        return reject("wrong topic");
    }
    if (msg.retained) {
        return reject("retained");
    }
    if (!msg.hasExpiry) {
        return reject("no message expiry");
    }
    if (msg.payload.size() > kMaxCommandBytes) {
        return reject("too large");
    }

    const Json j = Json::parse(msg.payload, nullptr, /*allow_exceptions=*/false);
    if (j.is_discarded() || !j.is_object()) {
        return reject("not a JSON object");
    }

    // Length in bytes: stricter than characters for non-ASCII text, never looser.
    const auto rid = j.find("request_id");
    if (rid == j.end() || !rid->is_string()) {
        return reject("bad request_id");
    }
    const std::string& requestId = rid->get_ref<const std::string&>();
    if (requestId.empty() || requestId.size() > kMaxRequestIdBytes) {
        return reject("bad request_id");
    }

    const auto type = j.find("type");
    if (type == j.end() || !type->is_string()) {
        return reject("unknown type");
    }
    const std::string& typeText = type->get_ref<const std::string&>();

    ParsedCommand cmd;
    if (typeText == "arm") {
        cmd.type = CommandType::ARM;
    } else if (typeText == "disarm") {
        cmd.type = CommandType::DISARM;
    } else if (typeText == "change_pin") {
        cmd.type = CommandType::CHANGE_PIN;
    } else {
        return reject("unknown type");  // includes the removed get_events
    }

    // Extra fields are ignored (e.g. a pin sent with arm), so a newer app still works.
    if (cmd.type != CommandType::ARM) {
        const auto pin = j.find("pin");
        if (pin == j.end() || !pin->is_string()) {
            return reject("missing pin");
        }
        cmd.pin = digitsOf(pin->get_ref<const std::string&>());
    }
    if (cmd.type == CommandType::CHANGE_PIN) {
        const auto newPin = j.find("new_pin");
        if (newPin == j.end() || !newPin->is_string()) {
            return reject("missing new_pin");
        }
        cmd.newPin = digitsOf(newPin->get_ref<const std::string&>());
    }
    cmd.requestId = requestId;
    return cmd;
} catch (...) {
    if (reason != nullptr) {
        *reason = "bad json";
    }
    return std::nullopt;
}

}  // namespace vigil
