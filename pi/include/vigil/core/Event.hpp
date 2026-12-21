#pragma once
// Event: small value type carried by
// the EventQueue to AlarmControllerThread.

// TO ADD THE OTHER EVENTS WHEN THE TIME COMES!!

#include <cstdint>

#include "vigil/core/PinDigits.hpp"
#include "vigil/core/Time.hpp"

namespace vigil {
enum class EventType : std::uint8_t { 
    EVT_TICK, // wait time runs out without an event
    EVT_BUTTON_PRESS, 
    EVT_MOTION_DETECTED,
    EVT_REMOTE_ARM,
    EVT_PIN_CORRECT,     // INTERNAL: made only by AlarmLogic after the PIN was verified;
                         // one arriving from the queue is ignored (it would skip the check)
    EVT_PIN_SUBMITTED,   // keypad '#': pin = the typed digits (LocalInputThread)
    EVT_REMOTE_DISARM,   // app "disarm": pin (CommThread)
    EVT_CHANGE_PIN,      // app "change_pin": pin = current, newPin = new (CommThread)
    EVT_PIN_SAVED,       // CommThread stored the new hash (reply to SavePin)
    EVT_PIN_SAVE_FAILED, // the new hash was not stored (or SavePin did not fit the queue)
    EVT_SMOKE_DETECTED,  // MQ-2 confirmed active (5 reads)
    EVT_SMOKE_CLEARED,   // MQ-2 confirmed inactive again
    EVT_KEY_PRESSED,     // keypad: any key confirmed (LocalInputThread); answered with a key beep
    EVT_MAINS_LOST,      // power (PowerMonitorThread): running on battery; millivolts, initial
    EVT_MAINS_RESTORED,  // power: back on mains; millivolts, initial
    EVT_LOW_BATTERY,     // power: <= 6.7 V for 3 samples, once per outage; millivolts
    EVT_CRITICAL_BATTERY,
    EVT_NET_CONNECTED,   // CommThread: the broker accepted us and the command topic is subscribed
    EVT_NET_LOST,        // CommThread: connection lost or not yet established
    EVT_FAULT            // a component failed; source = which one. Any thread, or main at
                         // start-up. May be repeated: AlarmLogic reports each one once per boot
};

enum class EventSource : std::uint8_t {
    NONE, IR1, IR2, LOCAL, REMOTE, MQ2,
    KEYPAD, SPEAKER, POWER_MONITOR, DATABASE   // only EVT_FAULT (KEYPAD: keypad or arm button)
};

struct Event {
    // Event{} is EVT_TICK; Event{type, source, timestamp} as before. The constructor keeps
    // that short form now that the PIN fields exist (an aggregate would make -Wextra warn
    // about the PIN fields left out). PIN events fill pin / newPin after construction.
    Event() = default;
    Event(EventType t, EventSource s = EventSource::NONE, Time ts = Time{})
        : type(t), source(s), timestamp(ts) {}

    EventType type = EventType::EVT_TICK; //type omission value is the evt_tick
    EventSource source = EventSource::NONE;
    // Only remote commands (EVT_REMOTE_ARM, EVT_REMOTE_DISARM, EVT_CHANGE_PIN): CommThread's
    // number for the app's request_id, echoed back in the Reply. 0 = no request (local events).
    // Placed here it fills the padding before `timestamp`, so Event stays 40 bytes.
    std::uint32_t requestRef = 0;
    Time timestamp{};
    PinDigits pin;     // only PIN events; wiped when moved out of the queue and when destroyed
    PinDigits newPin;  // only EVT_CHANGE_PIN
    std::uint16_t millivolts = 0;  // only power events: battery voltage when the fact was confirmed
    bool initial = false;          // only EVT_MAINS_LOST / EVT_MAINS_RESTORED: the first decision
                                   // after start (which supply it started on): no alert
};
}  // namespace vigil
