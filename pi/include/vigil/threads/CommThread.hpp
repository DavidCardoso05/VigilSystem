#pragma once
// CommThread: the only thread that does disk and network I/O (SCHED_OTHER, heartbeat timeout
// 10 s). It stores what the controller sends (CommQueue), keeps the broker connection, sends
// the outbox and turns the app's commands into Events.
//
// One wake-up, at most every 100 ms (QueueThread<CommCommand> waits on the CommQueue):
//
//     1. link: notice a lost session; read the result of an attempt in progress; start the
//        next attempt when the backoff allows it. After a successful attempt:
//        "online" -> latest status -> outbox from the oldest PENDING event
//     2. the CommQueue item, if any: RecordEvent, PublishStatus, SavePin or Reply
//     3. received commands, at most 8 per wake-up (the rest wait in Paho's queue)
//     4. outbox: one step
//     5. pending pushes to the EventQueue: the network state and the answer to SavePin
//
// Asking the transport on every wake-up replaces callbacks from the library's threads: no
// notification can be lost, and everything MQTT happens in this thread.
//
// When something cannot be done now:
//  - status while offline: the latest one is kept, with the time it changed, and published
//    after the next connection (a reconnection does not make it look like a new change);
//  - reply while offline: dropped (the app times out: "command not executed");
//  - command refused by the EventQueue: dropped and logged, never retried (a disarm executed
//    after the app gave up would be reported as "not executed");
//  - network state and SavePin answer refused by the EventQueue: tried again at every
//    wake-up until accepted (once per wake-up, never in a loop).
//
// The app's request_id never crosses the EventQueue: the Event carries a number (requestRef)
// and a ring of 16 slots maps it back. A reply whose slot was taken by a newer command is
// dropped (16 commands in the time of one reply does not happen with commands from people).
//
// Ownership: every object passed to the constructor is owned by main and must outlive the
// thread; between start() and join() only this thread uses them. main closes the transport
// (DISCONNECT 0x04) after join() in the clean stop. There is no onStop().

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/logic/States.hpp"
#include "vigil/net/IMessageTransport.hpp"
#include "vigil/net/OutboxPublisher.hpp"
#include "vigil/net/Protocol.hpp"
#include "vigil/net/ReconnectBackoff.hpp"
#include "vigil/storage/EventStore.hpp"
#include "vigil/storage/PinStore.hpp"
#include "vigil/threads/QueueThread.hpp"

namespace vigil {

class CommThread final : public QueueThread<CommCommand> {
public:
    // Approved values, held by the thread itself (as the other threads).
    static constexpr const char* kName = "vigil-comm";
    static constexpr Duration kHeartbeatTimeout{10000};
    static constexpr Duration kMaxWait{100};             // also the polling period
    static constexpr std::size_t kMaxMessagesPerWake = 8;
    static constexpr std::size_t kRequestSlots = 16;

    CommThread(BlockingQueue<CommCommand>& comm, BlockingQueue<Event>& events,
               IMessageTransport& transport, const Protocol& protocol, EventStore& eventStore,
               PinStore& pinStore, OutboxPublisher& outbox, ReconnectBackoff& backoff);
    ~CommThread() override { stop(); }

private:
    struct PendingRequest {
        std::uint32_t ref = 0;   // 0 = free
        std::string requestId;
    };

    void onWake(std::optional<CommCommand> item, Time now) override;

    void serviceLink(Time now);
    void onSessionReady(Time now);
    void handle(const RecordEvent& cmd);
    void handle(const PublishStatus& cmd);
    void handle(const SavePin& cmd);
    void handle(const Reply& cmd);
    void receiveCommands(Time now);
    void pushPending(Time now);
    std::uint32_t takeRef();

    BlockingQueue<Event>& events_;
    IMessageTransport& transport_;
    const Protocol& protocol_;
    EventStore& eventStore_;
    PinStore& pinStore_;
    OutboxPublisher& outbox_;
    ReconnectBackoff& backoff_;

    // Link.
    bool attempting_ = false;
    bool session_ = false;
    bool failureLogged_ = false;      // once per episode (and again if the reason changes)
    int loggedFailureCode_ = 0;

    // What the controller has been told / must be told.
    NetworkState linkState_ = NetworkState::NET_LOST;
    NetworkState reportedState_ = NetworkState::NET_LOST;   // AlarmLogic starts NET_LOST
    std::optional<EventType> pinAnswer_;                    // EVT_PIN_SAVED or _SAVE_FAILED

    // Latest status from the controller and the time it was received.
    std::optional<PublishStatus> status_;
    std::string statusTime_;

    // requestRef -> request_id.
    std::array<PendingRequest, kRequestSlots> requests_{};
    std::uint32_t nextRef_ = 1;
};

}  // namespace vigil
