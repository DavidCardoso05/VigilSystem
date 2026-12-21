#pragma once
// OutboxPublisher: sends the PENDING rows of EVENT_LOG to the broker, oldest id first, and
// marks each one SENT when its PUBACK arrives. Every event (alert or log event) goes this way,
// so events stored while offline leave in order after the reconnection.
//
// One event at a time: the next is published only after the previous one is SENT, so the
// app always receives them in id order, even when one is refused. At most one publish every
// 200 ms (the broker allows 10 per second per client; the rest is left for the status,
// the responses and "online").
//
// A refused PUBACK keeps the event PENDING and tries the same event again later: after 1 s
// for 0x97 (quota exceeded), after 60 s for any other refusal (e.g. 0x87, the ACL does not
// allow the topic), logged once per episode. A lost link forgets the event in flight: it is
// still PENDING and is sent again after the next connection (the app drops duplicates).
//
// Used only by CommThread, which calls service() on every wake-up (at most every 100 ms).

#include <cstdint>
#include <optional>

#include "vigil/core/Time.hpp"
#include "vigil/net/IMessageTransport.hpp"
#include "vigil/net/Protocol.hpp"
#include "vigil/storage/EventStore.hpp"

namespace vigil {

class OutboxPublisher {
public:
    static constexpr Duration kPacing{200};
    static constexpr Duration kQuotaRetry{1000};
    static constexpr Duration kRefusedRetry{60000};
    static constexpr int kQuotaExceeded = 0x97;

    // All three must outlive the publisher.
    OutboxPublisher(EventStore& store, const Protocol& protocol, IMessageTransport& transport);

    // CommThread stored a new row. Until then (and after an empty read) the database is not
    // queried, so an idle system does not read SQLite ten times per second.
    void notifyNewEvent() { maybePending_ = true; }

    // The session is ready (CONNACK + SUBACK) and "online" and the status were published:
    // start again from the oldest PENDING row.
    void onSessionReady();

    // The link was lost: forget the event in flight; it stays PENDING.
    void onLinkLost();

    // One step: read the PUBACK of the event in flight, or publish the next one when the
    // pacing and any retry time allow it.
    void service(Time now);

private:
    struct InFlight {
        std::int64_t eventId;
        OpId op;
    };

    void onRefused(int code, Time now);

    EventStore& store_;
    const Protocol& protocol_;
    IMessageTransport& transport_;

    bool session_ = false;
    bool maybePending_ = true;           // rows may be left from before a restart
    std::optional<InFlight> inFlight_;
    std::optional<Time> lastPublish_;    // pacing
    std::optional<Time> retryAt_;        // after a refusal
    bool refusalLogged_ = false;         // once per episode
};

}  // namespace vigil
