#pragma once

#include <cstdint>

#include "hal/register_bus.hpp"

namespace drivers {

enum class SensorStatus {
    Ok,
    Timeout,      // READY never set within the poll budget
    DeviceError,  // device raised the ERROR bit
    WrongDevice,  // ID register did not match
};

enum class Resolution : std::uint32_t {
    Bits9 = 0,
    Bits10 = 1,
    Bits11 = 2,
    Bits12 = 3,
};

struct Reading {
    SensorStatus status;
    std::int32_t milli_celsius;  // valid only when status == Ok
};

// Driver for the memory-mapped temperature sensor described in
// temp_sensor_regs.hpp. Depends only on hal::IRegisterBus (dependency
// injection), so it runs unchanged on the target and in host tests.
class TempSensorDriver {
public:
    explicit TempSensorDriver(hal::IRegisterBus& bus, std::uint32_t max_polls = 100);

    // Check the device ID, soft-reset the device and configure resolution.
    SensorStatus init(Resolution resolution);

    // Start one conversion, poll STATUS until READY / ERROR / timeout, then
    // read and convert the result.
    Reading read();

    // Exposed for unit tests: raw 1/16 degC (two's complement) -> milli-degC.
    static std::int32_t raw_to_milli_celsius(std::uint32_t raw16);

private:
    hal::IRegisterBus& bus_;
    std::uint32_t max_polls_;
    std::uint32_t ctrl_shadow_ = 0;  // last value written to CTRL (without self-clearing bits)
};

}  // namespace drivers
