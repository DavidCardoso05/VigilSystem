#pragma once
// FakeTransport: IMessageTransport for the L1 tests of OutboxPublisher and CommThread, so they
// run without a broker. The test decides what the "broker" answers and reads what was sent.
// Thread-safe: CommThread calls it from its own thread while the test thread inspects it.
//
// Behaviour by default: a connection attempt succeeds at once; a tracked publish stays
// PENDING until the test completes it, unless autoAck is set (then OK at once).

#include <cstddef>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "vigil/core/Time.hpp"
#include "vigil/net/IMessageTransport.hpp"

namespace vigil::test {

class FakeTransport final : public IMessageTransport {
public:
    struct Sent {
        OutMessage msg;
        bool tracked = false;
        OpId id = 0;
    };

    // ---- script (test thread) ----------------------------------------------------------

    // Result of the following attempts; PENDING keeps them in progress.
    void setConnectOutcome(OpResult r) {
        std::lock_guard<std::mutex> lock(m_);
        connectOutcome_ = r;
    }
    // Completes an attempt left PENDING by setConnectOutcome({PENDING}).
    void finishConnect(OpResult r) {
        std::lock_guard<std::mutex> lock(m_);
        last_ = r;
        connected_ = r.state == OpState::OK;
    }
    void dropLink() {
        std::lock_guard<std::mutex> lock(m_);
        connected_ = false;
        results_.clear();  // a real transport forgets its tracked publishes
    }
    void setAutoAck(bool on) {
        std::lock_guard<std::mutex> lock(m_);
        autoAck_ = on;
    }
    void complete(OpId id, OpResult r) {
        std::lock_guard<std::mutex> lock(m_);
        if (results_.count(id) != 0) {
            results_[id] = r;
        }
    }
    void deliver(InMessage msg) {
        std::lock_guard<std::mutex> lock(m_);
        inbox_.push_back(std::move(msg));
    }

    // ---- inspection (test thread) ------------------------------------------------------

    std::vector<Sent> sent() const {
        std::lock_guard<std::mutex> lock(m_);
        return sent_;
    }
    std::vector<Sent> sentOn(const std::string& topic) const {
        std::lock_guard<std::mutex> lock(m_);
        std::vector<Sent> out;
        for (const Sent& s : sent_) {
            if (s.msg.topic == topic) {
                out.push_back(s);
            }
        }
        return out;
    }
    int connectCalls() const {
        std::lock_guard<std::mutex> lock(m_);
        return connectCalls_;
    }
    std::size_t inboxSize() const {
        std::lock_guard<std::mutex> lock(m_);
        return inbox_.size();
    }
    // When each message was handed out by tryReceive(), to group them by wake-up.
    std::vector<Time> receiveTimes() const {
        std::lock_guard<std::mutex> lock(m_);
        return receiveTimes_;
    }

    // ---- IMessageTransport -------------------------------------------------------------

    void startConnect() override {
        std::lock_guard<std::mutex> lock(m_);
        ++connectCalls_;
        last_ = connectOutcome_;
        connected_ = last_.state == OpState::OK;
    }
    OpResult connectResult() const override {
        std::lock_guard<std::mutex> lock(m_);
        return last_;
    }
    bool connected() const override {
        std::lock_guard<std::mutex> lock(m_);
        return connected_;
    }
    OpId publish(const OutMessage& msg, bool track) override {
        std::lock_guard<std::mutex> lock(m_);
        if (!connected_) {
            return 0;
        }
        Sent s{msg, track, 0};
        if (track) {
            s.id = nextId_++;
            results_[s.id] = autoAck_ ? OpResult{OpState::OK, 0} : OpResult{};
        }
        sent_.push_back(s);
        return s.id;
    }
    OpResult result(OpId id) override {
        std::lock_guard<std::mutex> lock(m_);
        const auto it = results_.find(id);
        if (it == results_.end()) {
            return OpResult{OpState::FAILED, kUnknownOp};
        }
        const OpResult r = it->second;
        if (r.state != OpState::PENDING) {
            results_.erase(it);  // read once, as the real transport
        }
        return r;
    }
    std::optional<InMessage> tryReceive() override {
        std::lock_guard<std::mutex> lock(m_);
        if (inbox_.empty()) {
            return std::nullopt;
        }
        InMessage msg = std::move(inbox_.front());
        inbox_.pop_front();
        receiveTimes_.push_back(Clock::now());
        return msg;
    }
    void close() override {
        std::lock_guard<std::mutex> lock(m_);
        connected_ = false;
    }

private:
    mutable std::mutex m_;
    OpResult connectOutcome_{OpState::OK, 0};
    OpResult last_{};
    bool connected_ = false;
    bool autoAck_ = false;
    int connectCalls_ = 0;
    OpId nextId_ = 1;
    std::map<OpId, OpResult> results_;
    std::vector<Sent> sent_;
    std::deque<InMessage> inbox_;
    std::vector<Time> receiveTimes_;
};

}  // namespace vigil::test
