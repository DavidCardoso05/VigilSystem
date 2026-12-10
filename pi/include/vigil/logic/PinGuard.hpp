#pragma once
// PinGuard: the wrong-PIN counter and the lockout (Master Context §E.4, DEC-023 C3).
//
// One counter for keypad and app. The 5th consecutive wrong PIN starts a 5 min lockout and
// a PIN_LOCKOUT alert with the source of that 5th attempt. While locked out, AlarmLogic hashes
// and compares no PIN at all, not even during a fire alarm. The counter returns to 0 after a
// valid PIN and when the lockout ends (and at reboot: accepted limitation).
//
// Pure, time injected, no allocation. PinGuard only counts: AlarmLogic decides the order of
// the checks (fire, already disarmed, lockout, hash) and calls the hasher.

#include <optional>

#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/logic/FsmActions.hpp"
#include "vigil/logic/States.hpp"

namespace vigil {

class PinGuard {
public:
    explicit PinGuard(PinGuardConfig cfg);

    // True while the lockout deadline has not been reached.
    bool lockedOut(Time now) const;

    // One wrong PIN: WRONG_PIN(src); on the maxFailures-th, also PIN_LOCKOUT(src) and the
    // lockout deadline. Records come in causal order: the attempt, then its consequence.
    FsmActions onWrong(EventSource src, Time now);

    // A valid PIN: the counter returns to 0.
    void onCorrect();

    // Called on every AlarmLogic step: when the lockout has ended, the counter returns to 0.
    // Logs nothing (§I.4 has no "lockout ended" event).
    void onTick(Time now);

    std::optional<Time> nextDeadline() const { return lockedUntil_; }

private:
    PinGuardConfig cfg_;
    unsigned failures_ = 0;
    std::optional<Time> lockedUntil_;
};

}  // namespace vigil
