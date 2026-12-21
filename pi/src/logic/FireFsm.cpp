#include "vigil/logic/FireFsm.hpp"

namespace vigil {

FireFsm::FireFsm(FireConfig cfg) : cfg_(cfg) {}

FsmActions FireFsm::onEvent(const Event& ev, Time now) {
    FsmActions out;
    applyDeadline(out, now);
    handle(ev, out, now);
    return out;
}

void FireFsm::applyDeadline(FsmActions& out, Time now) {
    if (!deadline_ || now < *deadline_) {
        return;
    }
    deadline_.reset();  // only SILENCED holds a deadline

    if (smokePresent_) {
        state_ = FireState::FIRE_ALARM;
        out.add(RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::REACTIVATED});
    } else {
        state_ = FireState::NORMAL;
        out.add(RecordEvent{EventLogType::HAZARD_CLEARED, EventLogDetail::NONE});
    }
}

void FireFsm::handle(const Event& ev, FsmActions& out, Time now) {
    switch (ev.type) {
        case EventType::EVT_SMOKE_DETECTED:
            smokePresent_ = true;  // tracked in every state
            if (state_ == FireState::NORMAL) {
                state_ = FireState::FIRE_ALARM;
                out.add(RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED});
            }
            return;  // FIRE_ALARM: already sounding; SILENCED: decided when the silence ends

        case EventType::EVT_SMOKE_CLEARED:
            smokePresent_ = false;  // never a transition: no FIRE_ALARM -> NORMAL
            return;

        case EventType::EVT_PIN_CORRECT:
            // Only the keypad silences a fire: the person at home can see the smoke.
            if (state_ == FireState::FIRE_ALARM && ev.source == EventSource::LOCAL) {
                state_ = FireState::SILENCED;
                deadline_ = now + cfg_.silencePeriod;
                out.add(RecordEvent{EventLogType::ALARM_SILENCED, EventLogDetail::FIRE});
            }
            return;

        case EventType::EVT_TICK:
        case EventType::EVT_BUTTON_PRESS:
        case EventType::EVT_MOTION_DETECTED:
        case EventType::EVT_REMOTE_ARM:
        case EventType::EVT_PIN_SUBMITTED:
        case EventType::EVT_REMOTE_DISARM:
        case EventType::EVT_CHANGE_PIN:
        case EventType::EVT_PIN_SAVED:
        case EventType::EVT_PIN_SAVE_FAILED:
        case EventType::EVT_KEY_PRESSED:
        case EventType::EVT_MAINS_LOST:
        case EventType::EVT_MAINS_RESTORED:
        case EventType::EVT_LOW_BATTERY:
        case EventType::EVT_CRITICAL_BATTERY:
        case EventType::EVT_NET_CONNECTED:  // network state: a field of AlarmLogic (RGB only)
        case EventType::EVT_NET_LOST:
        case EventType::EVT_FAULT:          // reported by AlarmLogic; no rule depends on it
            return;
    }
}

}  // namespace vigil
