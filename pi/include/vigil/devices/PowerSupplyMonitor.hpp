#pragma once

#include <optional>
#include "vigil/hw/IPowerSensor.hpp"

namespace vigil {

struct PowerMonitorConfig {
    // IMPORTANTE: Current thresholds are provisional: the sign of the INA219 current still has to be checked on the real board, so they are parameters and not constants.
    double mainsLostBelowMilliamps = -100.0;
    double mainsBackAboveMilliamps = 50.0;
    double lowBatteryVolts = 6.7;
    double criticalVolts = 6.4;
    // Consecutive samples that must agree before a change is believed.(TO AVOID/MINIMIZE ERRORS DUE TO NOISE)
    int confirmSamples = 3;
};

enum class PowerFact {
    MAINS_LOST,
    MAINS_RESTORED,
    LOW_BATTERY,       // only while on battery, once per outage
    CRITICAL_BATTERY,  // only while on battery, once per outage
};

struct PowerEvent {
    PowerFact fact = PowerFact::MAINS_RESTORED;
    // True for the first decision after start: it tells which supply the system started on and must not raise an alert.
    bool initial = false;
    double volts = 0.0;  // battery voltage at the moment of the event
};

// Turns one reading per second into confirmed power facts. It decides nothing about alarms or
// alerts: those rules belong to the power state machine.
class PowerSupplyMonitor {
public:
    explicit PowerSupplyMonitor(PowerMonitorConfig config = {});

    // Feed one reading. Returns a fact only on the sample that confirms it.
    std::optional<PowerEvent> sample(const PowerSample& reading);

    bool onBattery() const { return onBattery_; }

private:
    void resetVoltageTracking();

    PowerMonitorConfig config_;

    bool decided_ = false;    // false until the first confirmed mains reading
    bool onBattery_ = false;  // mains is assumed until the first decision
    int lostStreak_ = 0;
    int backStreak_ = 0;

    int lowStreak_ = 0;
    int criticalStreak_ = 0;
    bool lowSent_ = false;
    bool criticalSent_ = false;
};

}  // namespace vigil