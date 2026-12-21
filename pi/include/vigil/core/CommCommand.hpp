#pragma once
// CommCommand: what AlarmControllerThread hands
// to CommThread through the CommQueue.

#include <cstdint>
#include <variant>

#include "vigil/core/PinHash.hpp"

namespace vigil {

//EVET_LOG.event_type
enum class EventLogType : std::uint8_t{
    ARMED, DISARMED, 
    WRONG_PIN, PIN_CHANGED, PIN_LOCKOUT, 
    INTRUSION_ALARM, ALARM_SILENCED, 
    FIRE_ALARM, HAZARD_CLEARED, 
    POWER_LOST, POWER_RESTORED, LOW_BATTERY, 
    SHUTDOWN, FAULT,
};

// One vocabulary for every log event; EventStore turns it into the `details` text stored
// in EVENT_LOG (and published from there).
// Which detail goes with which type is checked by the tests, not by the compiler.
enum class EventLogDetail : std::uint8_t {
    NONE, LOCAL, REMOTE, IR1, IR2,
    DETECTED, REACTIVATED,   // FIRE_ALARM
    FIRE,                    // ALARM_SILENCED
    MQ2, KEYPAD, SPEAKER, POWER_MONITOR, DATABASE   // FAULT (also IR1, IR2)
};

// Insert one EVENT_LOG row as PENDING. 
//Alerts and log events take the same path:
// Protocol chooses the topic (alert or event) from the type
struct RecordEvent{
    EventLogType type;
    EventLogDetail detail = EventLogDetail::NONE;
};

// Field by field. With one operator== per alternative, std::variant compares two
// CommCommands directly (same alternative, then this operator). Used by the tests.
inline bool operator==(const RecordEvent& a, const RecordEvent& b) {
    return a.type == b.type && a.detail == b.detail;
}

// Status snapshot values; 
//CommThread adds the timestamp.
enum class ArmedStatus : std::uint8_t {
    DISARMED, ARMED, INTRUSION_ALARM //the app doesnt see all the state machines states
};

enum class FireStatus : std::uint8_t {
    NORMAL, FIRE_ALARM, SILENCED
};

enum class PowerStatus : std::uint8_t{
    GRID, BATTERY
};

// Publish the retained status 
//(on every change, never periodically).
struct PublishStatus{
    ArmedStatus armed = ArmedStatus::DISARMED;
    FireStatus fire = FireStatus::NORMAL;
    PowerStatus power = PowerStatus::GRID;
};

// Field by field. AlarmLogic publishes a new status only when this returns false
// against the last one sent. C++17 does not derive != from ==.
inline bool operator==(const PublishStatus& a, const PublishStatus& b) {
    return a.armed == b.armed && a.fire == b.fire && a.power == b.power;
}

// Store this hash as the new PIN (PinStore, in CommThread). CommThread answers with
// EVT_PIN_SAVED or EVT_PIN_SAVE_FAILED; AlarmLogic changes the PIN in RAM only after
// EVT_PIN_SAVED (§E.4).
struct SavePin {
    PinHash hash;
};

// For the tests (std::variant needs == on every alternative). Not constant time:
// never use it to check a PIN — that is PinHasher::verify().
inline bool operator==(const SavePin& a, const SavePin& b) {
    return a.hash.iterations == b.hash.iterations && a.hash.salt == b.hash.salt &&
           a.hash.key == b.hash.key;
}

// Result of a remote command, as the app sees it. Protocol writes the text of the response.
enum class ReplyResult : std::uint8_t {
    OK, ALREADY_ARMED, ALREADY_DISARMED, REJECTED_FIRE_ACTIVE,
    LOCKED_OUT, INVALID_PIN, INVALID_NEW_PIN, SAVE_FAILED,
    SAVE_BUSY    // a save is already pending: sent as result "SAVE_FAILED", detail "BUSY"
};

// Answer to one remote command. requestRef is the number CommThread put in the Event; CommThread
// turns it back into the app's request_id. AlarmLogic sends a Reply only when requestRef != 0.
struct Reply {
    std::uint32_t requestRef = 0;
    ReplyResult result = ReplyResult::OK;
    std::uint8_t minutesLeft = 0;   // only LOCKED_OUT: remaining lockout minutes, rounded up
};

inline bool operator==(const Reply& a, const Reply& b) {
    return a.requestRef == b.requestRef && a.result == b.result &&
           a.minutesLeft == b.minutesLeft;
}

// A later slice adds EnterSafeState.
using CommCommand = std::variant<RecordEvent, PublishStatus, SavePin, Reply>;


}  // namespace vigil
