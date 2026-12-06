#include "vigil/devices/PowerSupplyMonitor.hpp"

#include <algorithm>

namespace vigil {

PowerSupplyMonitor::PowerSupplyMonitor(PowerMonitorConfig config) : config_(config) {}

void PowerSupplyMonitor::resetVoltageTracking() {
    lowStreak_ = 0;
    criticalStreak_ = 0;
    lowSent_ = false;
    criticalSent_ = false;
}

std::optional<PowerEvent> PowerSupplyMonitor::sample(const PowerSample& reading) {
    const int needed = config_.confirmSamples;

    // A reading between the two current thresholds says nothing, so it breaks both streaks and the previous supply is kept.
    if (reading.milliamps < config_.mainsLostBelowMilliamps) {
        lostStreak_ = std::min(lostStreak_ + 1, needed);
        backStreak_ = 0;
    } else if (reading.milliamps > config_.mainsBackAboveMilliamps) {
        backStreak_ = std::min(backStreak_ + 1, needed);
        lostStreak_ = 0;
    } else {
        lostStreak_ = 0;
        backStreak_ = 0;
    }

    if (!decided_) {
        if (lostStreak_ >= needed || backStreak_ >= needed) {
            decided_ = true;
            onBattery_ = lostStreak_ >= needed;
            resetVoltageTracking();
            const PowerFact fact = onBattery_ ? PowerFact::MAINS_LOST : PowerFact::MAINS_RESTORED;
            return PowerEvent{fact, true, reading.volts};
        }
        return std::nullopt;
    }

    if (!onBattery_ && lostStreak_ >= needed) {
        onBattery_ = true;
        resetVoltageTracking();
        return PowerEvent{PowerFact::MAINS_LOST, false, reading.volts};
    }
    if (onBattery_ && backStreak_ >= needed) {
        onBattery_ = false;
        resetVoltageTracking();
        return PowerEvent{PowerFact::MAINS_RESTORED, false, reading.volts};
    }

    // The battery level only matters while running on it.
    if (!onBattery_) {
        return std::nullopt;
    }

    lowStreak_ = reading.volts <= config_.lowBatteryVolts ? std::min(lowStreak_ + 1, needed) : 0;
    criticalStreak_ =
        reading.volts <= config_.criticalVolts ? std::min(criticalStreak_ + 1, needed) : 0;

    // If the voltage fell so fast that both are confirmed on the same sample, the critical one wins and the low-battery warning is not raised afterwards.
    if (criticalStreak_ >= needed && !criticalSent_) {
        criticalSent_ = true;
        lowSent_ = true;
        return PowerEvent{PowerFact::CRITICAL_BATTERY, false, reading.volts};
    }
    if (lowStreak_ >= needed && !lowSent_) {
        lowSent_ = true;
        return PowerEvent{PowerFact::LOW_BATTERY, false, reading.volts};
    }
    return std::nullopt;
}

}  // namespace vigil