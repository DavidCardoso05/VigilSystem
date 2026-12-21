// L1 tests for the neutral devices and OfflineTransport, through the real classes that use
// them: with every component missing, nothing is reported and nothing breaks.
#include <gtest/gtest.h>

#include <array>

#include "vigil/devices/DebouncedInput.hpp"
#include "vigil/devices/KeypadScanner.hpp"
#include "vigil/hw/NullDevices.hpp"
#include "vigil/net/OfflineTransport.hpp"
#include "vigil/outputs/AlarmOutputs.hpp"

using namespace vigil;

TEST(NeutralDevices, AnInputNeverActivates) {
    for (const Level active : {Level::LOW, Level::HIGH}) {
        NullGpioInput line{active == Level::LOW ? Level::HIGH : Level::LOW};
        DebouncedInputConfig cfg;
        cfg.activeLevel = active;
        cfg.baselineInactive = true;  // would report a line that starts active
        DebouncedInput input{line, cfg};
        for (int i = 0; i < 20; ++i) {
            EXPECT_EQ(input.sample(Time{} + Duration{i * 100}), InputEdge::NONE);
        }
    }
}

TEST(NeutralDevices, AMissingKeypadGivesNoKey) {
    NullGpioInput row{Level::HIGH};
    NullGpioOutput column;
    KeypadScanner keypad{{&row, &row, &row, &row}, {&column, &column, &column}};
    for (int i = 0; i < 20; ++i) {
        EXPECT_FALSE(keypad.scan());
    }
}

TEST(NeutralDevices, OutputsAcceptEverythingWithoutAFailure) {
    NullPwm pwm;
    NullGpioOutput rgb;
    AlarmOutputs outputs{pwm, rgb, rgb, rgb};
    DesiredOutputs d;
    d.speaker = SpeakerBase::FIRE;
    d.redLed = RedLedMode::ON;
    outputs.apply(d, Time{});
    EXPECT_EQ(outputs.pwmFailures(), 0u);
}

TEST(NeutralDevices, APowerSensorHasNoReading) {
    EXPECT_FALSE(NullPowerSensor{}.read());
}

TEST(OfflineTransport, EveryAttemptFailsAndNothingIsSent) {
    OfflineTransport t;
    t.startConnect();
    EXPECT_EQ(t.connectResult().state, OpState::FAILED);
    EXPECT_FALSE(t.connected());
    EXPECT_EQ(t.publish(OutMessage{}, true), 0u);
    EXPECT_FALSE(t.tryReceive());
    t.close();
}
