#pragma once
// Neutral devices: what main gives to the other classes in place of a component that failed at
// start-up. They do nothing, so the rest of the system runs without a single "is it there?"
// check. main reports the FAULT; these classes are silent.

#include "vigil/hw/IGpioInput.hpp"
#include "vigil/hw/IGpioOutput.hpp"
#include "vigil/hw/IPowerSensor.hpp"
#include "vigil/hw/IPwm.hpp"

namespace vigil {

// A line that never changes. Give it the level that means "inactive" for that component.
class NullGpioInput final : public IGpioInput {
public:
    explicit NullGpioInput(Level inactive) : level_(inactive) {}
    Level read() override { return level_; }

private:
    Level level_;
};

class NullGpioOutput final : public IGpioOutput {
public:
    void write(Level) override {}
};

// Accepts every sequence: a refusal would raise a second reason for the same FAULT.
class NullPwm final : public IPwm {
public:
    bool play(PwmChannel, const PwmSequence&) override { return true; }
    void stop(PwmChannel) override {}
};

// Never has a reading, so no power fact is ever produced.
class NullPowerSensor final : public IPowerSensor {
public:
    std::optional<PowerSample> read() override { return std::nullopt; }
};

}  // namespace vigil
