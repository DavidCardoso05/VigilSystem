#include "vigil/net/OutboxPublisher.hpp"

#include <syslog.h>

#include <vector>

namespace vigil {

OutboxPublisher::OutboxPublisher(EventStore& store, const Protocol& protocol,
                                 IMessageTransport& transport)
    : store_(store), protocol_(protocol), transport_(transport) {}

void OutboxPublisher::onSessionReady() {
    session_ = true;
    maybePending_ = true;
    inFlight_.reset();
    lastPublish_.reset();
    retryAt_.reset();  // a new session: a refusal of the old one may be fixed now
}

void OutboxPublisher::onLinkLost() {
    session_ = false;
    inFlight_.reset();  // any late result for its OpId is ignored (the transport forgets it)
}

void OutboxPublisher::service(Time now) {
    if (!session_) {
        return;
    }

    if (inFlight_) {
        const OpResult r = transport_.result(inFlight_->op);
        if (r.state == OpState::PENDING) {
            return;
        }
        const std::int64_t id = inFlight_->eventId;
        inFlight_.reset();
        if (r.state == OpState::OK) {
            refusalLogged_ = false;  // the episode of refusals, if any, is over
            if (!store_.markSent(id)) {
                // EventStore has logged why. The row stays PENDING and would be sent again
                // at once, forever, if the disk is failing: wait like after a refusal.
                retryAt_ = now + kRefusedRetry;
                maybePending_ = true;
            }
        } else if (r.code < 0) {
            // A library error (usually the link going down): no answer from the broker.
            // Try the same row again at the next slot; a lost link calls onLinkLost().
            maybePending_ = true;
        } else {
            onRefused(r.code, now);
        }
        return;  // at most one broker interaction per step
    }

    if (retryAt_ && now < *retryAt_) {
        return;
    }
    retryAt_.reset();
    if (!maybePending_) {
        return;
    }
    if (lastPublish_ && now - *lastPublish_ < kPacing) {
        return;
    }

    const std::vector<StoredEvent> next = store_.pending(1);
    if (next.empty()) {
        maybePending_ = false;  // nothing left (or the read failed: the next event retries)
        return;
    }
    const OpId op = transport_.publish(protocol_.event(next.front()), /*track=*/true);
    lastPublish_ = now;
    if (op != 0) {
        inFlight_ = InFlight{next.front().id, op};
    }
    // op == 0: not even queued (the link is going down); the row is still PENDING.
}

void OutboxPublisher::onRefused(int code, Time now) {
    maybePending_ = true;  // the same row, still PENDING, is the next one again
    if (code == kQuotaExceeded) {
        retryAt_ = now + kQuotaRetry;
        return;  // expected under load: not logged
    }
    retryAt_ = now + kRefusedRetry;
    if (!refusalLogged_) {
        syslog(LOG_WARNING, "outbox: broker refused an event (reason 0x%02x); retrying every 60 s",
               static_cast<unsigned>(code));
        refusalLogged_ = true;
    }
}

}  // namespace vigil
