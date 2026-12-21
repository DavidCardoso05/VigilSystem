#pragma once
// AlarmControllerThread: the thread of the single decision maker (Master Context §E.1,
// §E.2, DEC-021). SCHED_FIFO 80, heartbeat timeout 3 s. Scheduling only: every rule is in
// AlarmLogic, every tone and RGB detail in AlarmOutputs.
//
// One wake-up (QueueThread<Event> waits; this class decides what to do):
//
//     wait until min(logic.nextDeadline(), outputs.nextRestore()), at most 1 s
//     actions = logic.handle(event or EVT_TICK, now)
//     1. outputs.apply(actions.outputs, now)     local alarm first (decision 3)
//     2. actions.comm -> CommQueue.tryPush()      never blocks
//
// Outputs come first: the speaker never waits for the queue mutex shared with CommThread
// (SCHED_OTHER), and if a push throws, the local alarm is already sounding until the
// watchdog reset. This order is checked by reading the code, not by a test.
//
// A refused push (CommQueue full or closed):
//  - PublishStatus: kept in pendingStatus_ and tried again at the next wake-up (next event
//    or at most 1 s), before the new commands; a newer status replaces it. AlarmLogic
//    believes every status it returns was sent, so without this the app could keep a stale
//    retained status for hours (DEC-018 consequence);
//  - RecordEvent: lost. The CommQueue counts it (rejected()) and main logs it; this thread
//    never calls syslog(), which can block (DEC-021, decision 5);
//  - SavePin: nothing was stored, so the thread tells AlarmLogic at once with an
//    EVT_PIN_SAVE_FAILED, the same path as a failed save (DEC-023).
//
// Speaker fault: when the driver refuses a sequence (AlarmOutputs::pwmFailures()), the thread
// gives AlarmLogic one EVT_FAULT(SPEAKER), on the same path as every other fault.
//
// No disk or network I/O, no allocation, no logging (§C.7).
//
// Ownership: AlarmLogic and AlarmOutputs are owned by main and belong to this thread from
// start() to join(); nothing else may touch them in between. After join(), main may use
// outputs again (it turns them off in the clean stop, §E.7). There is no onStop().

#include <optional>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/logic/AlarmLogic.hpp"
#include "vigil/outputs/AlarmOutputs.hpp"
#include "vigil/threads/QueueThread.hpp"

namespace vigil {

class AlarmControllerThread final : public QueueThread<Event> {
public:
    // Approved values (§E.1, §E.8), held by the thread itself (DEC-020 choice 8).
    static constexpr const char* kName = "vigil-control";
    static constexpr int kPriority = 80;                // SCHED_FIFO
    static constexpr Duration kHeartbeatTimeout{3000};
    static constexpr Duration kMaxWait{1000};           // shorter than the heartbeat timeout

    // All four objects must outlive the thread.
    AlarmControllerThread(AlarmLogic& logic, AlarmOutputs& outputs,
                          BlockingQueue<Event>& events, BlockingQueue<CommCommand>& comm);
    ~AlarmControllerThread() override { stop(); }

private:
    // Shows the restored state and publishes the boot status at once, instead of after the
    // first 1 s wait (at start-up no producer is running yet).
    void onStart() override;

    // Earliest of the next AlarmLogic deadline (exit/entry delay) and the time AlarmOutputs
    // must restore a tone after a one-shot beep. The base caps the wait at kMaxWait.
    Time wakeAt(Time now) override;

    void onWake(std::optional<Event> item, Time now) override;

    // The only path from an event to its actions, shared by onStart() and onWake().
    void process(const Event& ev, Time now);
    bool sendComm(const AlarmActions& actions);  // true if a SavePin was refused

    AlarmLogic& logic_;
    AlarmOutputs& outputs_;
    BlockingQueue<CommCommand>& comm_;
    std::optional<PublishStatus> pendingStatus_;  // latest status that did not fit
    bool speakerFaultRaised_ = false;             // EVT_FAULT(SPEAKER) already given to logic_
};

}  // namespace vigil
