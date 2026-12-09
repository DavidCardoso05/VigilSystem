#include "vigil/logic/AlarmLogic.hpp"

namespace vigil {

namespace {
// The app sees three armed states. The exit delay shows as DISARMED: motion is still
// ignored, so nothing is protected yet. The entry delay shows as ARMED: it is not
// reported, so a resident who is slow with the PIN causes no alert on the phones.
// No default: a new IntrusionState makes the compiler warn here.
ArmedStatus toArmedStatus(IntrusionState s) {
    switch (s) {
        case IntrusionState::DISARMED:
        case IntrusionState::EXIT_DELAY:
            return ArmedStatus::DISARMED;
        case IntrusionState::ARMED:
        case IntrusionState::ENTRY_DELAY:
            return ArmedStatus::ARMED;
        case IntrusionState::INTRUSION_ALARM:
            return ArmedStatus::INTRUSION_ALARM;
    }
    return ArmedStatus::DISARMED;  // unreachable; keeps -Wreturn-type quiet
}

// The rules' fire states and the app's fire status are kept apart (N-15): a new internal
// state must not reach the app by accident. No default: -Wswitch flags a new value.
FireStatus toFireStatus(FireState s) {
    switch (s) {
        case FireState::NORMAL:     return FireStatus::NORMAL;
        case FireState::FIRE_ALARM: return FireStatus::FIRE_ALARM;
        case FireState::SILENCED:   return FireStatus::SILENCED;
    }
    return FireStatus::NORMAL;  // unreachable
}

std::optional<Time> earliest(std::optional<Time> a, std::optional<Time> b) {
    if (!a) {
        return b;
    }
    if (!b) {
        return a;
    }
    return *a < *b ? a : b;
}

void append(AlarmActions& out, const FsmActions& fsm) {
    for (std::size_t i = 0; i < fsm.commCount; ++i) {
        out.add(fsm.comm[i]);
    }
}
}  // namespace

AlarmLogic::AlarmLogic(IntrusionConfig cfg, IntrusionState initial, FireConfig fireCfg)
    : fire_(fireCfg), intrusion_(cfg, initial) {}

AlarmActions AlarmLogic::handle(const Event& ev, Time now) {
    // Fire first, and the intrusion side sees the fire state AFTER the fire step: if smoke
    // is detected at the instant the exit delay ends, the house is not armed.
    const FsmActions fire = fire_.onEvent(ev, now);
    const bool fireAlarmActive = fire_.state() == FireState::FIRE_ALARM;
    const FsmActions intrusion = intrusion_.onEvent(ev, now, fireAlarmActive);

    AlarmActions out;
    append(out, fire);       // causal order: fire records, then intrusion records
    append(out, intrusion);

    // Compared with the last status sent, not derived from the transition: internal
    // changes the app cannot see (exit and entry delay) publish nothing, and new state
    // machines are covered without extra code. Empty lastStatus_ = first call.
    const PublishStatus status = snapshot();
    if (!lastStatus_ || !(status == *lastStatus_)) {
        out.add(status);
        lastStatus_ = status;
    }

    // Recomputed after every event, even when nothing changed: AlarmOutputs skips a
    // sequence that is already playing.
    // One feedback slot: the first one asked for, in dispatch order (the fire side asks for
    // none today, so this is the intrusion feedback).
    const Feedback feedback = fire.feedback != Feedback::NONE ? fire.feedback : intrusion.feedback;
    out.outputs = policy_.compute(outputInputs(feedback));
    return out;
}

std::optional<Time> AlarmLogic::nextDeadline() const {
    // Each deadline lives in the FSM that uses it; each FSM applies its own expired one.
    return earliest(fire_.nextDeadline(), intrusion_.nextDeadline());
}

PublishStatus AlarmLogic::snapshot() const {
    PublishStatus s;
    s.armed = toArmedStatus(intrusion_.state());
    s.fire = toFireStatus(fire_.state());
    s.power = PowerStatus::GRID;   // fixed until the power rules exist
    return s;
}

OutputInputs AlarmLogic::outputInputs(Feedback fb) const {
    OutputInputs in;
    in.intrusion = intrusion_.state();
    in.fire = fire_.state();
    in.power = PowerSource::GRID;
    in.network = network_;

    // The FSM asks for one-shot feedback; OutputPolicy decides whether it is played
    // (beeps and blinks are dropped while an alarm sounds or the LED flashes).
    switch (fb) {
        case Feedback::KEY_BEEP:        in.beep = Beep::KEY; break;
        case Feedback::ERROR_BEEP:      in.beep = Beep::ERROR; break;
        case Feedback::WRONG_PIN_BLINK: in.wrongPinBlink = true; break;
        case Feedback::NONE:            break;
    }
    return in;
}

}  // namespace vigil
