#pragma once

#include <optional>

namespace vigil {

struct PowerSample {
    double volts = 0.0;      // battery bus voltage
    double milliamps = 0.0;  // negative while the battery is discharging
};

// One reading of the power rail. Real implementation: Ina219 (I2C).
class IPowerSensor {
public:
    virtual ~IPowerSensor() = default;

    // Empty when the sensor could not be read; the caller turns that into a component fault.
    virtual std::optional<PowerSample> read() = 0;
};

}  // namespace vigil