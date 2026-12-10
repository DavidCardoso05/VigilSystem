#include "vigil/logic/PinGuard.hpp"

namespace vigil {

namespace {
EventLogDetail detailOf(EventSource src) {
    return src == EventSource::REMOTE ? EventLogDetail::REMOTE : EventLogDetail::LOCAL;
}
}  // namespace

PinGuard::PinGuard(PinGuardConfig cfg) : cfg_(cfg) {
    if (cfg_.maxFailures == 0) {
        cfg_.maxFailures = 1;  // 0 would lock on the first attempt anyway; keep the rule simple
    }
}

bool PinGuard::lockedOut(Time now) const {
    return lockedUntil_ && now < *lockedUntil_;
}

FsmActions PinGuard::onWrong(EventSource src, Time now) {
    FsmActions out;
    out.add(RecordEvent{EventLogType::WRONG_PIN, detailOf(src)});
    ++failures_;
    if (failures_ >= cfg_.maxFailures) {
        lockedUntil_ = now + cfg_.lockout;
        out.add(RecordEvent{EventLogType::PIN_LOCKOUT, detailOf(src)});
    }
    return out;
}

void PinGuard::onCorrect() { failures_ = 0; }

void PinGuard::onTick(Time now) {
    if (lockedUntil_ && now >= *lockedUntil_) {
        lockedUntil_.reset();
        failures_ = 0;
    }
}

}  // namespace vigil
