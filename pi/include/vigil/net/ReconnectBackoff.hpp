#pragma once
// ReconnectBackoff: when to try the next broker connection. Pure: time is injected and the
// random source is seeded by the caller, so the tests are deterministic.
//
// Exponential backoff with jitter:
//  - after each failed attempt the wait bound doubles, 1 s -> 2 -> 4 ... -> 60 s (cap);
//  - the actual wait is random in [bound/2, bound], so many homes reconnecting after a broker
//    outage do not all retry at the same instant (and it never exceeds 60 s);
//  - the bound returns to 1 s only after a session that lasted at least 60 s. A broker that
//    accepts and drops the connection at once (e.g. two Pis with the same home_id taking the
//    session from each other) therefore backs off instead of reconnecting every second.
// The first attempt is immediate.

#include <cstdint>
#include <optional>
#include <random>

#include "vigil/core/Time.hpp"

namespace vigil {

class ReconnectBackoff {
public:
    static constexpr Duration kMinWait{1000};
    static constexpr Duration kMaxWait{60000};
    static constexpr Duration kStableSession{60000};

    explicit ReconnectBackoff(std::uint32_t seed);

    // When the next attempt may start. Time::min() until the first failure: try at once.
    Time nextAttempt() const { return next_; }

    // An attempt failed at `now`: schedules the next one and doubles the bound.
    void onFailure(Time now);

    // An attempt succeeded at `now` (the session started).
    void onConnected(Time now);

    // The session was lost at `now`: resets the bound if the session was stable, then
    // schedules the next attempt like a failure.
    void onLost(Time now);

    // The current upper bound of the next wait (for the tests and the log).
    Duration bound() const { return bound_; }

private:
    void schedule(Time now);

    std::minstd_rand rng_;
    Duration bound_ = kMinWait;
    Time next_ = Time::min();
    std::optional<Time> connectedAt_;
};

}  // namespace vigil
