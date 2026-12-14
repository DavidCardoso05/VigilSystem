#pragma once

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/devices/DebouncedInput.hpp"
#include "vigil/devices/KeypadScanner.hpp"
#include "vigil/devices/PinEntry.hpp"
#include "vigil/threads/PeriodicThread.hpp"

namespace vigil {

class LocalInputThread final : public PeriodicThread {
public:
    // Approved values, held by the thread itself.
    static constexpr const char* kName = "vigil-input";
    static constexpr int kPriority = 50;                // SCHED_FIFO
    static constexpr Duration kPeriod{15};
    static constexpr Duration kHeartbeatTimeout{1000};

    // All four objects must outlive the thread.
    LocalInputThread(KeypadScanner& keypad, PinEntry& entry, DebouncedInput& button,
                     BlockingQueue<Event>& events);
    ~LocalInputThread() override { stop(); }

private:
    void tick(Time now) override;

    void sampleButton(Time now);
    void scanKeypad(Time now);

    KeypadScanner& keypad_;
    PinEntry& entry_;
    DebouncedInput& button_;
    BlockingQueue<Event>& events_;
};

}  // namespace vigil