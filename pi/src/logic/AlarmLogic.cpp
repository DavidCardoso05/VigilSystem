#include "vigil/logic/AlarmLogic.hpp"

#include "vigil/logic/PinHasher.hpp"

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

// The component of a FAULT. nullopt: not a component that can fail (DEC-004 list).
// No default: a new EventSource makes the compiler warn here.
std::optional<EventLogDetail> faultDetail(EventSource s) {
    switch (s) {
        case EventSource::IR1:           return EventLogDetail::IR1;
        case EventSource::IR2:           return EventLogDetail::IR2;
        case EventSource::MQ2:           return EventLogDetail::MQ2;
        case EventSource::KEYPAD:        return EventLogDetail::KEYPAD;
        case EventSource::SPEAKER:       return EventLogDetail::SPEAKER;
        case EventSource::POWER_MONITOR: return EventLogDetail::POWER_MONITOR;
        case EventSource::DATABASE:      return EventLogDetail::DATABASE;
        case EventSource::NONE:
        case EventSource::LOCAL:
        case EventSource::REMOTE:
            return std::nullopt;
    }
    return std::nullopt;  // unreachable
}

void append(AlarmActions& out, const FsmActions& fsm) {
    for (std::size_t i = 0; i < fsm.commCount; ++i) {
        out.add(fsm.comm[i]);
    }
}
}  // namespace

AlarmLogic::AlarmLogic(AlarmLogicConfig cfg, IntrusionState initial, PinHash pin)
    : fire_(cfg.fire), intrusion_(cfg.intrusion, initial), guard_(cfg.pinGuard), pinHash_(pin) {}

AlarmActions AlarmLogic::handle(const Event& ev, Time now) {
    // Expired deadlines first: an ended lockout resets the counter, and an ended fire
    // silence is applied, so the PIN checks below see the fire state as it is now.
    guard_.onTick(now);
    const FsmActions fireDeadline = fire_.onEvent(Event{EventType::EVT_TICK, EventSource::NONE, now}, now);

    // The network state only colours the RGB LED; the FSMs ignore these events.
    if (ev.type == EventType::EVT_NET_CONNECTED) {
        network_ = NetworkState::NET_CONNECTED;
    } else if (ev.type == EventType::EVT_NET_LOST) {
        network_ = NetworkState::NET_LOST;
    }

    // A remote arm is answered from the state before the FSM step (OK vs ALREADY_ARMED);
    // the FSM applies the same fire guard, so the answer and the transition agree.
    std::optional<Reply> reply;
    if (ev.type == EventType::EVT_REMOTE_ARM && ev.requestRef != 0) {
        reply = replyTo(ev.requestRef, remoteArmResult(), now);
    }

    FsmActions pin;
    std::optional<SavePin> save;
    const Event fsmEvent = checkPin(ev, now, pin, save, reply);

    // Fire first, and the intrusion side sees the fire state AFTER the fire step: if smoke
    // is detected at the instant the exit delay ends, the house is not armed.
    const FsmActions fire = fire_.onEvent(fsmEvent, now);
    const bool fireAlarmActive = fire_.state() == FireState::FIRE_ALARM;
    const FsmActions intrusion = intrusion_.onEvent(fsmEvent, now, fireAlarmActive);

    AlarmActions out;
    if (reply) {
        out.add(*reply);        // response first, then the log events, then the status (§I.5)
    }
    append(out, fireDeadline);  // causal order: what time did, the PIN check, fire, intrusion
    append(out, pin);
    append(out, fire);
    append(out, intrusion);
    if (const std::optional<RecordEvent> fault = firstFault(ev)) {
        out.add(*fault);
    }
    if (save) {
        out.add(*save);
    }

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
    // One feedback slot: the first one asked for, in dispatch order (PIN, fire, intrusion).
    Feedback feedback = pin.feedback;
    if (feedback == Feedback::NONE) {
        feedback = fire.feedback != Feedback::NONE ? fire.feedback : intrusion.feedback;
    }
    out.outputs = policy_.compute(outputInputs(feedback));
    return out;
}

std::optional<Time> AlarmLogic::nextDeadline() const {
    // Each deadline lives in the class that uses it; each one applies its own expired one.
    return earliest(earliest(fire_.nextDeadline(), intrusion_.nextDeadline()),
                    guard_.nextDeadline());
}

std::optional<RecordEvent> AlarmLogic::firstFault(const Event& ev) {
    if (ev.type != EventType::EVT_FAULT) {
        return std::nullopt;
    }
    const std::optional<EventLogDetail> detail = faultDetail(ev.source);
    const std::uint32_t bit = std::uint32_t{1} << static_cast<unsigned>(ev.source);
    if (!detail || (reportedFaults_ & bit) != 0) {
        return std::nullopt;
    }
    reportedFaults_ |= bit;  // until the next boot, also if the component works again
    return RecordEvent{EventLogType::FAULT, *detail};
}

bool AlarmLogic::verified(const PinDigits& pin) const {
    // A length that can never be a PIN is wrong without spending 20-50 ms on a hash.
    // The valid lengths are public (§E.4), so skipping the hash reveals nothing.
    if (pin.size() < kPinMinDigits || pin.size() > kPinMaxDigits) {
        return false;
    }
    return PinHasher::verify(pin, pinHash_);
}

ReplyResult AlarmLogic::remoteArmResult() const {
    if (fire_.state() == FireState::FIRE_ALARM) {
        return ReplyResult::REJECTED_FIRE_ACTIVE;
    }
    switch (intrusion_.state()) {
        case IntrusionState::ARMED:
        case IntrusionState::ENTRY_DELAY:
        case IntrusionState::INTRUSION_ALARM:
            return ReplyResult::ALREADY_ARMED;
        case IntrusionState::DISARMED:
        case IntrusionState::EXIT_DELAY:  // arms at once and cancels the exit delay
            return ReplyResult::OK;
    }
    return ReplyResult::OK;  // unreachable; keeps -Wreturn-type quiet
}

Reply AlarmLogic::replyTo(std::uint32_t ref, ReplyResult result, Time now) const {
    Reply r{ref, result, 0};
    const std::optional<Time> end = guard_.nextDeadline();
    if (result == ReplyResult::LOCKED_OUT && end && *end > now) {
        // "Try again in N min": rounded up, so the app never says 0 while still locked.
        const auto minutes = std::chrono::ceil<std::chrono::minutes>(*end - now).count();
        r.minutesLeft = static_cast<std::uint8_t>(minutes < 255 ? minutes : 255);
    }
    return r;
}

Event AlarmLogic::checkPin(const Event& ev, Time now, FsmActions& out,
                           std::optional<SavePin>& save, std::optional<Reply>& reply) {
    const Event tick{EventType::EVT_TICK, EventSource::NONE, ev.timestamp};
    // Only remote commands carry a request; keypad events and CommThread's answers do not.
    const auto answer = [&](ReplyResult result) {
        if (ev.requestRef != 0) {
            reply = replyTo(ev.requestRef, result, now);
        }
    };

    switch (ev.type) {
        case EventType::EVT_PIN_CORRECT:
            return tick;  // never trusted from outside: it would skip the check

        case EventType::EVT_PIN_SUBMITTED:  // keypad
            if (guard_.lockedOut(now)) {
                out.feedback = Feedback::ERROR_BEEP;  // not checked, not even during a fire
                return tick;
            }
            if (verified(ev.pin)) {
                guard_.onCorrect();
                out.feedback = Feedback::KEY_BEEP;  // a valid PIN with nothing active: beep only
                return Event{EventType::EVT_PIN_CORRECT, EventSource::LOCAL, ev.timestamp};
            }
            out = guard_.onWrong(EventSource::LOCAL, now);
            out.feedback = Feedback::WRONG_PIN_BLINK;
            return tick;

        case EventType::EVT_REMOTE_DISARM:
            // §E.4 order: fire, already disarmed, lockout, PIN. The first three end here
            // without a hash and without counting.
            if (fire_.state() == FireState::FIRE_ALARM) {
                answer(ReplyResult::REJECTED_FIRE_ACTIVE);
                return tick;
            }
            if (intrusion_.state() == IntrusionState::DISARMED) {
                answer(ReplyResult::ALREADY_DISARMED);
                return tick;
            }
            if (guard_.lockedOut(now)) {
                answer(ReplyResult::LOCKED_OUT);
                return tick;
            }
            if (verified(ev.pin)) {
                guard_.onCorrect();
                answer(ReplyResult::OK);
                return Event{EventType::EVT_PIN_CORRECT, EventSource::REMOTE, ev.timestamp};
            }
            out = guard_.onWrong(EventSource::REMOTE, now);
            answer(ReplyResult::INVALID_PIN);  // also the 5th: the lockout shows on the next try
            return tick;

        case EventType::EVT_CHANGE_PIN:
            // §E.4 order: lockout, current PIN, new PIN format, save already pending.
            if (guard_.lockedOut(now)) {
                answer(ReplyResult::LOCKED_OUT);
                return tick;
            }
            if (!verified(ev.pin)) {
                out = guard_.onWrong(EventSource::REMOTE, now);
                answer(ReplyResult::INVALID_PIN);
                return tick;
            }
            guard_.onCorrect();
            if (ev.newPin.size() < kPinMinDigits || ev.newPin.size() > kPinMaxDigits) {
                answer(ReplyResult::INVALID_NEW_PIN);
                return tick;
            }
            if (pendingHash_) {
                answer(ReplyResult::SAVE_BUSY);
                return tick;
            }
            pendingHash_ = PinHasher::hash(ev.newPin);  // second hash; the digits stay here
            pendingRef_ = ev.requestRef;                // answered when the save is confirmed
            save = SavePin{*pendingHash_};
            return tick;

        case EventType::EVT_PIN_SAVED:
            if (pendingHash_) {  // the PIN in RAM changes only now (§E.4)
                pinHash_ = *pendingHash_;
                pendingHash_.reset();
                if (pendingRef_ != 0) {
                    reply = replyTo(pendingRef_, ReplyResult::OK, now);
                }
                pendingRef_ = 0;
                out.add(RecordEvent{EventLogType::PIN_CHANGED});
            }
            return tick;

        case EventType::EVT_PIN_SAVE_FAILED:
            if (pendingHash_ && pendingRef_ != 0) {
                reply = replyTo(pendingRef_, ReplyResult::SAVE_FAILED, now);
            }
            pendingHash_.reset();  // the old PIN stays in use
            pendingRef_ = 0;
            return tick;

        default:
            return ev;  // not a PIN event: the FSMs see it unchanged

        case EventType::EVT_KEY_PRESSED:
            // Every confirmed key beeps (AT-23); the digits stay in PinEntry until '#'.
            out.feedback = Feedback::KEY_BEEP;
            return tick;
    }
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
