#pragma once
// AlarmLogic: the only decision maker. It holds every piece of system state and applies
// every alarm rule, so behaviour is deterministic and can be tested on the laptop.
// Owned by AlarmControllerThread; never shared between threads.
//
// Pure: no I/O, no clock reads (the caller injects `now`), no allocation in handle().
// It decides but does not act: each call returns an AlarmActions "receipt" that the
// controller executes (outputs to the driver and RGB lines, commands to CommThread).
//
// Fire first: every event goes to FireFsm, then to IntrusionFsm, which receives the fire
// state as it is after the fire step (a fire that starts now already blocks arming). The
// same keypad PIN therefore silences a fire and disarms the intrusion side, with no code
// here. Records come out fire, then intrusion, then the status.
//
// Current scope: intrusion and fire. Power is always mains, the network state is never
// changed yet and the PIN is checked before the event; power and PIN rules join later.

#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>

#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/logic/DesiredOutputs.hpp"
#include "vigil/logic/FireFsm.hpp"
#include "vigil/logic/IntrusionFsm.hpp"
#include "vigil/logic/OutputPolicy.hpp"
#include "vigil/logic/States.hpp"

namespace vigil {

// What one handle() call asks the controller to do.
// Fixed capacity, so building it never allocates.
struct AlarmActions {
    DesiredOutputs outputs;              // always filled: the outputs as they must be now
    std::array<CommCommand, 8> comm{};   // valid entries: comm[0] .. comm[commCount - 1]
    std::size_t commCount = 0;

    // Overflow is a programming error: no rule produces more than a few commands.
    void add(const CommCommand& cmd) {
        if (commCount >= comm.size()) {
            throw std::logic_error("AlarmActions: comm capacity exceeded");
        }
        comm[commCount++] = cmd;
    }
};

class AlarmLogic {
public:
    // initial is the state restored at boot from the last ARMED/DISARMED event, so it must
    // be ARMED or DISARMED (otherwise IntrusionFsm throws std::invalid_argument).
    // The fire side always starts NORMAL (it is not restored).
    AlarmLogic(IntrusionConfig cfg, IntrusionState initial, FireConfig fireCfg = {});

    // The only entry point. Applies any deadline that has expired by `now`, then ev.
    // On a queue timeout the controller passes Event{} (EVT_TICK).
    // RecordEvents come first and the status, if it changed, last, so CommThread stores
    // an event before the status that reflects it. The first call after construction
    // always carries the status, which replaces a stale retained status after a reboot.
    AlarmActions handle(const Event& ev, Time now);

    // Earliest pending deadline of both FSMs, or nullopt if none. The controller wakes at this time
    // or after 1 s, whichever comes first (the 1 s heartbeat limit is not applied here).
    std::optional<Time> nextDeadline() const;

    IntrusionState intrusionState() const { return intrusion_.state(); }
    FireState fireState() const { return fire_.state(); }

private:
    PublishStatus snapshot() const;                // state as the app sees it
    OutputInputs outputInputs(Feedback fb) const;  // what OutputPolicy needs

    FireFsm fire_;            // declared before intrusion_: it is always asked first
    IntrusionFsm intrusion_;
    OutputPolicy policy_;
    NetworkState network_ = NetworkState::NET_LOST;  // lost until the broker accepts us
    std::optional<PublishStatus> lastStatus_;        // empty: nothing published yet
};

}  // namespace vigil
