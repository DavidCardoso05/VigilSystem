#include "vigil/net/ReconnectBackoff.hpp"

#include <algorithm>

namespace vigil {

ReconnectBackoff::ReconnectBackoff(std::uint32_t seed) : rng_(seed) {}

void ReconnectBackoff::onFailure(Time now) {
    schedule(now);
}

void ReconnectBackoff::onConnected(Time now) {
    connectedAt_ = now;
}

void ReconnectBackoff::onLost(Time now) {
    if (connectedAt_ && now - *connectedAt_ >= kStableSession) {
        bound_ = kMinWait;
    }
    connectedAt_.reset();
    schedule(now);
}

void ReconnectBackoff::schedule(Time now) {
    const Duration::rep hi = bound_.count();
    std::uniform_int_distribution<Duration::rep> wait(hi / 2, hi);
    next_ = now + Duration{wait(rng_)};
    bound_ = std::min(bound_ * 2, kMaxWait);
}

}  // namespace vigil
