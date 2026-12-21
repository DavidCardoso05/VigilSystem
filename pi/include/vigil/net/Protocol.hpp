#pragma once
// Protocol: the only place that knows the Pi's MQTT contract: the topic layout
// vigil/<home_id>/..., which messages are retained, the JSON of every message and the
// validation of incoming commands.
//
// Pure: no I/O, no clock (times come in as ISO 8601 text), no logging. A refused command
// comes back with a static reason that CommThread writes to syslog; the reason never contains
// the payload, so a PIN can never reach the log.
//
// The JSON library is used only in Protocol.cpp.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "vigil/core/CommCommand.hpp"
#include "vigil/core/PinDigits.hpp"
#include "vigil/net/Messages.hpp"
#include "vigil/storage/EventStore.hpp"

namespace vigil {

enum class CommandType : std::uint8_t { ARM, DISARM, CHANGE_PIN };

// A valid command from the app. A pin that is not 1 to 8 digits arrives empty, which is never
// a valid PIN, so the command is still answered: disarm with INVALID_PIN, change_pin with
// INVALID_PIN (current) or INVALID_NEW_PIN (new).
struct ParsedCommand {
    CommandType type = CommandType::ARM;
    std::string requestId;
    PinDigits pin;      // DISARM, and the current PIN of CHANGE_PIN
    PinDigits newPin;   // CHANGE_PIN only
};

class Protocol {
public:
    static constexpr std::size_t kMaxHomeIdChars = 32;
    static constexpr std::size_t kMaxCommandBytes = 512;    // a real command is ~150 bytes
    static constexpr std::size_t kMaxRequestIdBytes = 64;

    // 1 to 32 characters from [a-z0-9-]. '/', '+' and '#' would break the topics and the ACL
    // matching. main checks the configured value with this before building a Protocol.
    static bool validHomeId(std::string_view homeId);

    // Builds the six topics once. Throws std::invalid_argument if !validHomeId(homeId).
    explicit Protocol(std::string homeId);

    // "vigil-device-<home_id>": the MQTT client id and also the username.
    const std::string& clientId() const { return clientId_; }
    const std::string& cmdTopic() const { return cmdTopic_; }

    // Outgoing messages (QoS 1). isoTime is formatIsoUtc() text, e.g. "2026-12-21T10:00:00Z".
    // They only format our own data: the only exception possible is std::bad_alloc.
    OutMessage will() const;                                           // retained
    OutMessage online(std::string_view isoTime) const;                 // retained
    OutMessage status(const PublishStatus& s, std::string_view isoTime) const;  // retained
    OutMessage event(const StoredEvent& e) const;    // topic "alert" or "event" by its type
    OutMessage response(std::string_view requestId, const Reply& r) const;

    // An incoming command. nullopt means "ignore it, no reply"; *reason (if given) then
    // points to a static text for syslog. Never throws: anything unexpected is "bad json".
    std::optional<ParsedCommand> parseCommand(const InMessage& msg,
                                              const char** reason = nullptr) const noexcept;

private:
    std::string clientId_;
    std::string statusTopic_;
    std::string connectionTopic_;
    std::string alertTopic_;
    std::string eventTopic_;
    std::string responseTopic_;
    std::string cmdTopic_;
};

}  // namespace vigil
