#include <gtest/gtest.h>

#include "app/monitor.hpp"
#include "sim/sim_temp_sensor.hpp"

using app::Monitor;
using app::MonitorState;
using app::SampleBuffer;
using drivers::TempSensorDriver;

namespace {

struct MonitorFixture : ::testing::Test {
    sim::SimTempSensor device;
    TempSensorDriver driver{device, /*max_polls=*/10};
    SampleBuffer buffer;
    Monitor monitor{driver, buffer, /*max_consecutive_faults=*/3};
};

}  // namespace

TEST_F(MonitorFixture, InitialisesThenProducesSamples) {
    EXPECT_EQ(monitor.step(), MonitorState::Running);  // init
    EXPECT_EQ(monitor.step(), MonitorState::Running);  // first sample

    ASSERT_EQ(buffer.size(), 1u);
    EXPECT_EQ(buffer.pop(), 25000);
    EXPECT_EQ(monitor.stats().samples, 1u);
}

TEST_F(MonitorFixture, WrongDeviceGoesStraightToFailed) {
    device.device_id = 0;
    EXPECT_EQ(monitor.step(), MonitorState::Failed);
    EXPECT_EQ(monitor.step(), MonitorState::Failed);  // stays failed
}

TEST_F(MonitorFixture, SingleFaultDegradesThenRecoversOnNextGoodRead) {
    monitor.step();  // init

    device.inject_error = true;
    EXPECT_EQ(monitor.step(), MonitorState::Degraded);

    device.inject_error = false;
    EXPECT_EQ(monitor.step(), MonitorState::Running);
    EXPECT_EQ(monitor.stats().faults, 1u);
    EXPECT_EQ(monitor.stats().recoveries, 0u);
}

TEST_F(MonitorFixture, RepeatedFaultsTriggerDeviceReset) {
    monitor.step();  // init -> 1 reset
    device.stuck_busy = true;

    monitor.step();
    monitor.step();
    EXPECT_EQ(monitor.state(), MonitorState::Degraded);

    // Third consecutive fault: monitor soft-resets and re-initialises the device.
    EXPECT_EQ(monitor.step(), MonitorState::Running);
    EXPECT_EQ(device.resets, 2u);
    EXPECT_EQ(monitor.stats().recoveries, 1u);
}

TEST_F(MonitorFixture, FailedRecoveryEndsInFailed) {
    monitor.step();  // init
    device.inject_error = true;
    monitor.step();
    monitor.step();

    device.device_id = 0;  // re-init will now fail
    EXPECT_EQ(monitor.step(), MonitorState::Failed);
}

TEST_F(MonitorFixture, CountsDroppedSamplesWhenConsumerFallsBehind) {
    monitor.step();  // init
    for (std::size_t i = 0; i < SampleBuffer::capacity() + 5; ++i) {
        monitor.step();
    }
    EXPECT_EQ(buffer.size(), SampleBuffer::capacity());
    EXPECT_EQ(monitor.stats().dropped, 5u);
}
