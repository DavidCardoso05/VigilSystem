#pragma once
// FireFsm: the fire rules (Master Context §E.4). Same contract as IntrusionFsm: pure,
// time injected, no allocation, and each call applies an expired deadline before the event.
//
//   NORMAL     --smoke detected-->               FIRE_ALARM  (FIRE_ALARM, DETECTED)
//   FIRE_ALARM --valid keypad PIN-->             SILENCED    (ALARM_SILENCED, FIRE; 10 min)
//   SILENCED   --silence ends [smoke present]--> FIRE_ALARM  (FIRE_ALARM, REACTIVATED)
//   SILENCED   --silence ends [no smoke]-->      NORMAL      (HAZARD_CLEARED)
//
// There is no FIRE_ALARM -> NORMAL transition (fail-loud): only the keypad PIN stops the
// tone. A remote PIN never silences a fire (the reply is AlarmLogic's, slice 6).
//
// "Smoke present" is kept from the SMOKE_DETECTED / SMOKE_CLEARED events in every state,
// also while they cause no transition (in FIRE_ALARM and SILENCED): otherwise a clear
// during the silence would be lost and the alarm would come back without smoke.
//
// The fire state is not restored at boot: it always starts NORMAL. Smoke already present
// at start-up still raises the alarm, because the MQ-2 input reports it after its warm-up.

#include <optional>

#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/logic/FsmActions.hpp"
#include "vigil/logic/States.hpp"

namespace vigil {

class FireFsm {
public:
    explicit FireFsm(FireConfig cfg);

    // (1) applies an expired silence deadline (now >= deadline), then (2) processes ev.
    FsmActions onEvent(const Event& ev, Time now);

    FireState state() const { return state_; }
    std::optional<Time> nextDeadline() const { return deadline_; }  // only in SILENCED

private:
    void applyDeadline(FsmActions& out, Time now);
    void handle(const Event& ev, FsmActions& out, Time now);

    FireConfig cfg_;
    FireState state_ = FireState::NORMAL;
    std::optional<Time> deadline_;
    bool smokePresent_ = false;
};

}  // namespace vigil
