#include "drivers/temp_sensor.hpp"

#include "drivers/temp_sensor_regs.hpp"
#include "util/bitfield.hpp"

namespace drivers {

namespace regs = temp_sensor_regs;

TempSensorDriver::TempSensorDriver(hal::IRegisterBus& bus, std::uint32_t max_polls)
    : bus_(bus), max_polls_(max_polls) {}

SensorStatus TempSensorDriver::init(Resolution resolution) {
    if (bus_.read32(regs::kId) != regs::kDeviceId) {
        return SensorStatus::WrongDevice;
    }

    // Soft reset first, so the device starts from a known state.
    bus_.write32(regs::kCtrl, util::bit(regs::kCtrlResetBit));

    // Then configure the resolution field; keep a shadow copy so later writes
    // (START) do not accidentally clear the configuration.
    ctrl_shadow_ = util::set_field(0u, regs::kCtrlResWidth, regs::kCtrlResShift,
                                   static_cast<std::uint32_t>(resolution));
    bus_.write32(regs::kCtrl, ctrl_shadow_);
    return SensorStatus::Ok;
}

Reading TempSensorDriver::read() {
    bus_.write32(regs::kCtrl, ctrl_shadow_ | util::bit(regs::kCtrlStartBit));

    for (std::uint32_t poll = 0; poll < max_polls_; ++poll) {
        const std::uint32_t status = bus_.read32(regs::kStatus);

        if (util::test_bit(status, regs::kStatusErrorBit)) {
            return {SensorStatus::DeviceError, 0};
        }
        if (util::test_bit(status, regs::kStatusReadyBit)) {
            const std::uint32_t data = bus_.read32(regs::kData);
            const std::uint32_t raw = util::get_field(data, regs::kDataWidth, regs::kDataShift);
            return {SensorStatus::Ok, raw_to_milli_celsius(raw)};
        }
    }
    return {SensorStatus::Timeout, 0};
}

std::int32_t TempSensorDriver::raw_to_milli_celsius(std::uint32_t raw16) {
    // Sign-extend the 16-bit two's complement value.
    const auto value = static_cast<std::int16_t>(static_cast<std::uint16_t>(raw16 & 0xFFFFu));
    // 1 LSB = 1/16 degC = 62.5 milli-degC  ->  value * 1000 / 16 = value * 125 / 2
    return (static_cast<std::int32_t>(value) * 125) / 2;
}

}  // namespace drivers
