#pragma once
// AlarmLogic: the only decision maker. It holds every piece of system state and applies
// every alarm rule, so behaviour is deterministic and can be tested on the laptop.
// Owned by AlarmControllerThread; never shared between threads.
//
// Pure: no I/O, no clock reads (the caller injects `now`), no allocation in handle()
// (except the small buffers OpenSSL uses inside a PIN check).
// It decides but does not act: each call returns an AlarmActions "receipt" that the
// controller executes (outputs to the driver and RGB lines, commands to CommThread).
//
// Fire first: every event goes to FireFsm, then to IntrusionFsm, which receives the fire
// state as it is after the fire step (a fire that starts now already blocks arming). The
// same keypad PIN therefore silences a fire and disarms the intrusion side, with no code
// here. Records come out fire, then intrusion, then the status.
//
// PINs (DEC-023): producers send the digits unchecked (EVT_PIN_SUBMITTED, EVT_REMOTE_DISARM,
// EVT_CHANGE_PIN). AlarmLogic checks them in the order of §E.4 — fire (remote only), already
// disarmed (remote disarm only), lockout, then the hash — and only a verified PIN reaches the
// FSMs, as EVT_PIN_CORRECT. An EVT_PIN_CORRECT arriving from outside is ignored.
// A new PIN is used only after CommThread confirms it was stored (EVT_PIN_SAVED).
//
// Replies: a remote command carries requestRef != 0 and gets exactly one Reply, the first
// command of AlarmActions, so the app sees the response, then the log events, then the status.
// The success of a change_pin is answered later, when EVT_PIN_SAVED arrives (pendingRef_).
// Network: EVT_NET_CONNECTED / EVT_NET_LOST only set the RGB colour; no rule depends on them.
// Faults: EVT_FAULT becomes one FAULT record per component and boot. Whoever detects a fault
// only reports it, as often as it likes; "once" is decided here and nowhere else.
//
// Current scope: intrusion, fire, PIN, replies, network state and faults. Power is always mains
// until the power rules join.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>

#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/PinHash.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/logic/DesiredOutputs.hpp"
#include "vigil/logic/FireFsm.hpp"
#include "vigil/logic/IntrusionFsm.hpp"
#include "vigil/logic/OutputPolicy.hpp"
#include "vigil/logic/PinGuard.hpp"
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

// Configuration from vigil.conf (§E.8): constant while the system runs.
struct AlarmLogicConfig {
    IntrusionConfig intrusion;
    FireConfig fire;
    PinGuardConfig pinGuard;
};

class AlarmLogic {
public:
    // initial and pin are what main restored from the database (§E.7 steps 5-6).
    // initial must be ARMED or DISARMED (otherwise IntrusionFsm throws std::invalid_argument).
    // pin is required: without a hash every PIN would fail and nobody could disarm.
    // The fire side always starts NORMAL (it is not restored).
    AlarmLogic(AlarmLogicConfig cfg, IntrusionState initial, PinHash pin);

    // The only entry point. Applies any deadline that has expired by `now`, then ev.
    // On a queue timeout the controller passes Event{} (EVT_TICK).
    // RecordEvents come first and the status, if it changed, last, so CommThread stores
    // an event before the status that reflects it. The first call after construction
    // always carries the status, which replaces a stale retained status after a reboot.
    AlarmActions handle(const Event& ev, Time now);

    // Earliest pending deadline (fire, intrusion, PIN lockout), or nullopt if none. The controller wakes at this time
    // or after 1 s, whichever comes first (the 1 s heartbeat limit is not applied here).
    std::optional<Time> nextDeadline() const;

    IntrusionState intrusionState() const { return intrusion_.state(); }
    FireState fireState() const { return fire_.state(); }

private:
    // Checks a PIN event and returns the event the FSMs must see: the verified
    // EVT_PIN_CORRECT, a tick when the PIN event ends here, or ev itself if it is not a PIN
    // event. Records and feedback go to `out`; a new hash to store goes to `save`; the answer
    // to a remote command goes to `reply`.
    Event checkPin(const Event& ev, Time now, FsmActions& out, std::optional<SavePin>& save,
                   std::optional<Reply>& reply);
    bool verified(const PinDigits& pin) const;     // valid length and matching hash
    std::optional<RecordEvent> firstFault(const Event& ev);  // empty: not a fault, or reported
    ReplyResult remoteArmResult() const;           // §E.4 order, read before the FSM step
    Reply replyTo(std::uint32_t ref, ReplyResult result, Time now) const;

    PublishStatus snapshot() const;                // state as the app sees it
    OutputInputs outputInputs(Feedback fb) const;  // what OutputPolicy needs

    FireFsm fire_;            // declared before intrusion_: it is always asked first
    IntrusionFsm intrusion_;
    PinGuard guard_;
    PinHash pinHash_;                                // the PIN in use
    std::optional<PinHash> pendingHash_;             // new PIN waiting for EVT_PIN_SAVED
    std::uint32_t pendingRef_ = 0;                   // request of that change_pin (0: none)
    OutputPolicy policy_;
    NetworkState network_ = NetworkState::NET_LOST;  // lost until the broker accepts us
    std::optional<PublishStatus> lastStatus_;        // empty: nothing published yet
    std::uint32_t reportedFaults_ = 0;               // one bit per EventSource
};

}  // namespace vigil
