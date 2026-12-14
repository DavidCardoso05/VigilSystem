#include "vigil/threads/LocalInputThread.hpp"

#include <optional>

#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

LocalInputThread::LocalInputThread(KeypadScanner& keypad, PinEntry& entry,
                                   DebouncedInput& button, BlockingQueue<Event>& events)
    : PeriodicThread(WorkerConfig{kName, SchedPolicy::FIFO, kPriority, kHeartbeatTimeout},
                     kPeriod),
      keypad_(keypad),
      entry_(entry),
      button_(button),
      events_(events) {}

void LocalInputThread::tick(Time now) {
    sampleButton(now);
    scanKeypad(now);
    // Wipes a half-typed PIN after the timeout even when no other key is pressed.
    entry_.expire(now);
}

void LocalInputThread::sampleButton(Time now) {
    if (button_.sample(now) == InputEdge::ACTIVATED) {
        // A refused push is lost: the user hears no beep and presses again.
        events_.tryPush(Event{EventType::EVT_BUTTON_PRESS, EventSource::LOCAL, now});
    }
}

void LocalInputThread::scanKeypad(Time now) {
    const std::optional<char> key = keypad_.scan();
    if (!key) {
        return;
    }
    // Every confirmed key asks for a key beep; a refused push only loses that beep.
    events_.tryPush(Event{EventType::EVT_KEY_PRESSED, EventSource::LOCAL, now});
    // BUFFER_FULL: the extra digit is ignored; at '#' AlarmLogic counts the PIN as wrong.
    if (entry_.press(*key, now) != KeyEffect::SUBMITTED) {
        return;
    }
    Event ev{EventType::EVT_PIN_SUBMITTED, EventSource::LOCAL, now};
    ev.pin = entry_.takePin();
    // A refused push is lost: the user hears no answer and types the PIN again. The copy
    // in ev is wiped when ev is destroyed.
    events_.tryPush(ev);
}

}  // namespace vigil