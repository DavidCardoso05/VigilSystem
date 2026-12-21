#include "vigil/threads/AlarmControllerThread.hpp"

#include <cstddef>
#include <variant>

#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

AlarmControllerThread::AlarmControllerThread(AlarmLogic& logic, AlarmOutputs& outputs,
                                             BlockingQueue<Event>& events,
                                             BlockingQueue<CommCommand>& comm)
    : QueueThread<Event>(WorkerConfig{kName, SchedPolicy::FIFO, kPriority, kHeartbeatTimeout},
                         events, kMaxWait),
      logic_(logic),
      outputs_(outputs),
      comm_(comm) {}

void AlarmControllerThread::onStart() {
    process(Event{}, Clock::now());
}

Time AlarmControllerThread::wakeAt(Time now) {
    (void)now;
    Time wake = Time::max();  // no deadline: the base waits kMaxWait
    if (const std::optional<Time> d = logic_.nextDeadline(); d && *d < wake) {
        wake = *d;
    }
    if (const std::optional<Time> r = outputs_.nextRestore(); r && *r < wake) {
        wake = *r;
    }
    return wake;
}

void AlarmControllerThread::onWake(std::optional<Event> item, Time now) {
    process(item.value_or(Event{}), now);  // timeout -> EVT_TICK: expired deadlines apply
}

void AlarmControllerThread::process(const Event& ev, Time now) {
    const AlarmActions actions = logic_.handle(ev, now);
    outputs_.apply(actions.outputs, now);  // 1. local alarm first
    if (sendComm(actions)) {               // 2. then log events and status
        // SavePin did not fit the CommQueue: nothing was written, so AlarmLogic must drop
        // the pending PIN exactly as for a failed save (DEC-023). Recursion depth is 1:
        // EVT_PIN_SAVE_FAILED never produces another SavePin.
        process(Event{EventType::EVT_PIN_SAVE_FAILED, EventSource::NONE, now}, now);
    }
    if (!speakerFaultRaised_ && outputs_.pwmFailures() > 0) {
        // The one fault found by this thread itself. The flag is set first: the call below
        // applies the outputs again and may fail again.
        speakerFaultRaised_ = true;
        process(Event{EventType::EVT_FAULT, EventSource::SPEAKER, now}, now);
    }
}

bool AlarmControllerThread::sendComm(const AlarmActions& actions) {
    bool savePinRefused = false;
    bool hasNewStatus = false;
    for (std::size_t i = 0; i < actions.commCount; ++i) {
        if (std::holds_alternative<PublishStatus>(actions.comm[i])) {
            hasNewStatus = true;
        }
    }

    if (hasNewStatus) {
        pendingStatus_.reset();  // superseded: only the latest status matters (retained)
    } else if (pendingStatus_ && comm_.tryPush(*pendingStatus_)) {
        pendingStatus_.reset();  // delivered before this call's records, so order holds
    }

    // AlarmLogic puts the status last, so a log event is stored before the status that
    // reflects it.
    for (std::size_t i = 0; i < actions.commCount; ++i) {
        if (comm_.tryPush(actions.comm[i])) {
            continue;
        }
        if (const auto* status = std::get_if<PublishStatus>(&actions.comm[i])) {
            pendingStatus_ = *status;  // retried at the next wake-up
        } else if (std::holds_alternative<SavePin>(actions.comm[i])) {
            savePinRefused = true;     // reported to AlarmLogic by process()
        }
        // A refused RecordEvent is lost; the CommQueue has counted it (rejected()).
    }
    return savePinRefused;
}

}  // namespace vigil
