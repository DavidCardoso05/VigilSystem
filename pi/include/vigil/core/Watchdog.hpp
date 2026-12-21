#pragma once
// Watchdog: the hardware watchdog of the Pi (/dev/watchdog). Once opened, the Pi resets unless
// feed() is called at least every 15 s. Used only by main.
//
// Fail-safe: the destructor closes the device WITHOUT disabling it, so a crash, an exception or
// a forgotten disable() still ends in a reset. Only disable(), the last step of a clean stop,
// turns it off (magic close, 'V').
//
// If the device cannot be opened (laptop, or not enabled in the kernel) the object does nothing
// and active() is false: the alarm still runs, without this protection.

#include <string>

namespace vigil {

class Watchdog {
public:
    static constexpr int kTimeoutSeconds = 15;  // the maximum of bcm2835_wdt

    // An empty path means "no watchdog" (simulation build).
    explicit Watchdog(const std::string& path);
    ~Watchdog();

    Watchdog(const Watchdog&) = delete;
    Watchdog& operator=(const Watchdog&) = delete;

    bool active() const { return fd_ >= 0; }
    void feed();
    void disable();

private:
    int fd_ = -1;
};

}  // namespace vigil
