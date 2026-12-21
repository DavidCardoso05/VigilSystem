#include "vigil/threads/CommThread.hpp"

#include <syslog.h>

#include <chrono>
#include <utility>
#include <variant>

#include "vigil/core/IsoTime.hpp"
#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

namespace {

std::string wallClockNow() {
    return formatIsoUtc(std::chrono::system_clock::now());
}

EventType eventFor(CommandType type) {
    switch (type) {
        case CommandType::ARM:        return EventType::EVT_REMOTE_ARM;
        case CommandType::DISARM:     return EventType::EVT_REMOTE_DISARM;
        case CommandType::CHANGE_PIN: return EventType::EVT_CHANGE_PIN;
    }
    return EventType::EVT_REMOTE_ARM;  // unreachable
}

}  // namespace

CommThread::CommThread(BlockingQueue<CommCommand>& comm, BlockingQueue<Event>& events,
                       IMessageTransport& transport, const Protocol& protocol,
                       EventStore& eventStore, PinStore& pinStore, OutboxPublisher& outbox,
                       ReconnectBackoff& backoff)
    : QueueThread<CommCommand>(
          WorkerConfig{kName, SchedPolicy::OTHER, 0, kHeartbeatTimeout}, comm, kMaxWait),
      events_(events),
      transport_(transport),
      protocol_(protocol),
      eventStore_(eventStore),
      pinStore_(pinStore),
      outbox_(outbox),
      backoff_(backoff) {}

void CommThread::onWake(std::optional<CommCommand> item, Time now) {
    serviceLink(now);
    if (item) {
        std::visit([this](const auto& cmd) { handle(cmd); }, *item);
    }
    receiveCommands(now);
    outbox_.service(now);
    pushPending(now);
}

// ---- 1. link ---------------------------------------------------------------------------

void CommThread::serviceLink(Time now) {
    if (session_) {
        if (!transport_.connected()) {
            session_ = false;
            linkState_ = NetworkState::NET_LOST;
            outbox_.onLinkLost();
            backoff_.onLost(now);
            syslog(LOG_WARNING, "mqtt: connection lost; reconnecting");
        }
        return;
    }

    if (attempting_) {
        const OpResult r = transport_.connectResult();
        if (r.state == OpState::PENDING) {
            return;
        }
        attempting_ = false;
        if (r.state == OpState::OK) {
            onSessionReady(now);
            return;
        }
        backoff_.onFailure(now);
        // Once per episode, and again when the reason changes (e.g. from "network" to
        // "bad username or password" after the Wi-Fi came back).
        if (!failureLogged_ || r.code != loggedFailureCode_) {
            syslog(LOG_WARNING, "mqtt: connection attempt failed (code %d); retrying with backoff",
                   r.code);
            failureLogged_ = true;
            loggedFailureCode_ = r.code;
        }
        return;
    }

    if (now >= backoff_.nextAttempt()) {
        transport_.startConnect();
        attempting_ = true;
    }
}

void CommThread::onSessionReady(Time now) {
    session_ = true;
    linkState_ = NetworkState::NET_CONNECTED;
    backoff_.onConnected(now);
    failureLogged_ = false;
    syslog(LOG_INFO, "mqtt: connected");

    // §I.2 order: online -> full status -> pending events in id order.
    transport_.publish(protocol_.online(wallClockNow()), /*track=*/false);
    if (status_) {
        transport_.publish(protocol_.status(*status_, statusTime_), /*track=*/false);
    }
    outbox_.onSessionReady();
}

// ---- 2. CommQueue items ----------------------------------------------------------------

void CommThread::handle(const RecordEvent& cmd) {
    if (eventStore_.append(cmd.type, cmd.detail)) {
        outbox_.notifyNewEvent();
    }
    // A failed append was logged by EventStore; the event is lost (declared limitation).
}

void CommThread::handle(const PublishStatus& cmd) {
    status_ = cmd;
    statusTime_ = wallClockNow();  // the time of the change, kept for republishing
    if (session_) {
        transport_.publish(protocol_.status(*status_, statusTime_), /*track=*/false);
    }
}

void CommThread::handle(const SavePin& cmd) {
    pinAnswer_ = pinStore_.save(cmd.hash) ? EventType::EVT_PIN_SAVED
                                          : EventType::EVT_PIN_SAVE_FAILED;
}

void CommThread::handle(const Reply& cmd) {
    PendingRequest& slot = requests_[cmd.requestRef % kRequestSlots];
    if (cmd.requestRef == 0 || slot.ref != cmd.requestRef) {
        return;  // taken by a newer command: this reply is too old to matter
    }
    if (session_) {
        transport_.publish(protocol_.response(slot.requestId, cmd), /*track=*/false);
    }
    slot = PendingRequest{};
}

// ---- 3. commands from the app ----------------------------------------------------------

void CommThread::receiveCommands(Time now) {
    for (std::size_t i = 0; i < kMaxMessagesPerWake; ++i) {
        std::optional<InMessage> msg = transport_.tryReceive();
        if (!msg) {
            return;
        }
        const char* reason = nullptr;
        std::optional<ParsedCommand> cmd = protocol_.parseCommand(*msg, &reason);
        if (!cmd) {
            // Static text only: the payload (and any PIN in it) never reaches the log.
            syslog(LOG_NOTICE, "mqtt: command ignored (%s)", reason != nullptr ? reason : "?");
            continue;
        }

        const std::uint32_t ref = takeRef();
        PendingRequest& slot = requests_[ref % kRequestSlots];
        slot.ref = ref;
        slot.requestId = std::move(cmd->requestId);

        Event ev{eventFor(cmd->type), EventSource::REMOTE, now};
        ev.requestRef = ref;
        ev.pin = std::move(cmd->pin);        // moving wipes the source
        ev.newPin = std::move(cmd->newPin);
        if (!events_.tryPush(ev)) {
            slot = PendingRequest{};
            syslog(LOG_WARNING, "mqtt: command dropped: event queue full");
        }
    }
}

std::uint32_t CommThread::takeRef() {
    const std::uint32_t ref = nextRef_++;
    if (nextRef_ == 0) {
        nextRef_ = 1;  // 0 means "no request"
    }
    return ref;
}

// ---- 5. pushes the controller must not miss --------------------------------------------

void CommThread::pushPending(Time now) {
    if (pinAnswer_ && events_.tryPush(Event{*pinAnswer_, EventSource::NONE, now})) {
        pinAnswer_.reset();
    }
    if (linkState_ != reportedState_) {
        const EventType type = linkState_ == NetworkState::NET_CONNECTED
                                   ? EventType::EVT_NET_CONNECTED
                                   : EventType::EVT_NET_LOST;
        if (events_.tryPush(Event{type, EventSource::NONE, now})) {
            reportedState_ = linkState_;
        }
    }
}

}  // namespace vigil
