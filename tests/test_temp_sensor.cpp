#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "drivers/temp_sensor.hpp"
#include "drivers/temp_sensor_regs.hpp"
#include "sim/sim_temp_sensor.hpp"
#include "util/bitfield.hpp"

using drivers::Resolution;
using drivers::SensorStatus;
using drivers::TempSensorDriver;
using ::testing::_;
using ::testing::InSequence;
using ::testing::Return;
namespace regs = drivers::temp_sensor_regs;

// ---- GoogleMock: verify the exact register protocol ------------------------

class MockRegisterBus : public hal::IRegisterBus {
public:
    MOCK_METHOD(std::uint32_t, read32, (std::uint32_t offset), (override));
    MOCK_METHOD(void, write32, (std::uint32_t offset, std::uint32_t value), (override));
};

TEST(TempSensorDriverMock, InitChecksIdThenResetsThenConfigures) {
    MockRegisterBus bus;
    InSequence order;  // the calls below must happen in exactly this order

    EXPECT_CALL(bus, read32(regs::kId)).WillOnce(Return(regs::kDeviceId));
    EXPECT_CALL(bus, write32(regs::kCtrl, util::bit(regs::kCtrlResetBit)));
    EXPECT_CALL(bus, write32(regs::kCtrl, 0b1100u));  // RESOLUTION = 3 in bits [3:2]

    TempSensorDriver driver(bus);
    EXPECT_EQ(driver.init(Resolution::Bits12), SensorStatus::Ok);
}

TEST(TempSensorDriverMock, InitRejectsWrongDeviceWithoutWriting) {
    MockRegisterBus bus;
    EXPECT_CALL(bus, read32(regs::kId)).WillOnce(Return(0x12345678u));
    EXPECT_CALL(bus, write32(_, _)).Times(0);  // must not touch an unknown device

    TempSensorDriver driver(bus);
    EXPECT_EQ(driver.init(Resolution::Bits12), SensorStatus::WrongDevice);
}

TEST(TempSensorDriverMock, StartKeepsResolutionBits) {
    MockRegisterBus bus;
    EXPECT_CALL(bus, read32(regs::kId)).WillOnce(Return(regs::kDeviceId));
    EXPECT_CALL(bus, write32(regs::kCtrl, _)).Times(2);  // reset + configure
    TempSensorDriver driver(bus, /*max_polls=*/1);
    driver.init(Resolution::Bits10);

    // START must be OR-ed onto the configuration, not overwrite it.
    EXPECT_CALL(bus, write32(regs::kCtrl, 0b0100u | util::bit(regs::kCtrlStartBit)));
    EXPECT_CALL(bus, read32(regs::kStatus)).WillOnce(Return(util::bit(regs::kStatusReadyBit)));
    EXPECT_CALL(bus, read32(regs::kData)).WillOnce(Return(16u));  // 1.000 degC

    const auto reading = driver.read();
    EXPECT_EQ(reading.status, SensorStatus::Ok);
    EXPECT_EQ(reading.milli_celsius, 1000);
}

TEST(TempSensorDriverMock, ErrorBitWinsOverReady) {
    MockRegisterBus bus;
    EXPECT_CALL(bus, write32(_, _)).Times(::testing::AnyNumber());
    EXPECT_CALL(bus, read32(regs::kStatus))
        .WillOnce(Return(util::bit(regs::kStatusErrorBit) | util::bit(regs::kStatusReadyBit)));
    EXPECT_CALL(bus, read32(regs::kData)).Times(0);  // never read invalid data

    TempSensorDriver driver(bus);
    EXPECT_EQ(driver.read().status, SensorStatus::DeviceError);
}

// ---- Conversion maths ------------------------------------------------------

TEST(TempSensorConversion, PositiveNegativeAndFractional) {
    EXPECT_EQ(TempSensorDriver::raw_to_milli_celsius(400), 25000);     // 25 degC
    EXPECT_EQ(TempSensorDriver::raw_to_milli_celsius(1), 62);          // 0.0625 degC (truncated)
    EXPECT_EQ(TempSensorDriver::raw_to_milli_celsius(0xFFF0u), -1000); // -1 degC, two's complement
    EXPECT_EQ(TempSensorDriver::raw_to_milli_celsius(0x8000u), -2048000);  // most negative
}

// ---- Simulator: behaviour over time ----------------------------------------

TEST(TempSensorDriverSim, ReadsAfterBusyPhase) {
    sim::SimTempSensor device;
    device.raw_temperature = 360;  // 22.5 degC
    device.conversion_polls = 5;

    TempSensorDriver driver(device);
    ASSERT_EQ(driver.init(Resolution::Bits12), SensorStatus::Ok);

    const auto reading = driver.read();
    EXPECT_EQ(reading.status, SensorStatus::Ok);
    EXPECT_EQ(reading.milli_celsius, 22500);
    EXPECT_EQ(device.conversions_started, 1u);
}

TEST(TempSensorDriverSim, TimesOutWhenDeviceStuckBusy) {
    sim::SimTempSensor device;
    device.stuck_busy = true;

    TempSensorDriver driver(device, /*max_polls=*/10);
    driver.init(Resolution::Bits12);
    EXPECT_EQ(driver.read().status, SensorStatus::Timeout);
}

TEST(TempSensorDriverSim, ReportsDeviceError) {
    sim::SimTempSensor device;
    device.inject_error = true;

    TempSensorDriver driver(device);
    driver.init(Resolution::Bits12);
    EXPECT_EQ(driver.read().status, SensorStatus::DeviceError);
}

TEST(TempSensorDriverSim, NegativeTemperature) {
    sim::SimTempSensor device;
    device.raw_temperature = -160;  // -10 degC

    TempSensorDriver driver(device);
    driver.init(Resolution::Bits12);
    EXPECT_EQ(driver.read().milli_celsius, -10000);
}
