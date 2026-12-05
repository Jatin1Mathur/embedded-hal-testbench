#pragma once

#include <cstdint>

#include "drivers/temp_sensor_regs.hpp"
#include "hal/register_bus.hpp"

namespace sim {

// Behavioural model of the temperature sensor's register block, used for
// host-side testing. It reacts to register writes like the real device would
// (START -> BUSY for N status reads -> READY), and lets tests inject faults.
class SimTempSensor final : public hal::IRegisterBus {
public:
    // Test knobs
    std::int16_t raw_temperature = 400;   // 1/16 degC units -> 25.000 degC
    std::uint32_t conversion_polls = 3;   // STATUS reads until READY
    bool inject_error = false;            // next conversions end with ERROR
    bool stuck_busy = false;              // device never finishes (timeout)
    std::uint32_t device_id = drivers::temp_sensor_regs::kDeviceId;

    // Observability for tests
    std::uint32_t resets = 0;
    std::uint32_t conversions_started = 0;
    std::uint32_t ctrl = 0;

    std::uint32_t read32(std::uint32_t offset) override {
        namespace r = drivers::temp_sensor_regs;
        switch (offset) {
            case r::kStatus:
                advance_conversion();
                return status_;
            case r::kData:
                status_ &= ~r::StatusReady::mask;  // read clears READY
                return static_cast<std::uint16_t>(raw_temperature);
            case r::kId:
                return device_id;
            case r::kCtrl:
                return ctrl;
            default:
                return 0xDEADBEEF;  // unmapped register
        }
    }

    void write32(std::uint32_t offset, std::uint32_t value) override {
        namespace r = drivers::temp_sensor_regs;
        if (offset != r::kCtrl) {
            return;  // other registers are read-only
        }
        if (r::CtrlReset::test(value)) {
            ++resets;
            status_ = 0;
            remaining_ = 0;
            ctrl = 0;
            return;
        }
        // START and RESET are self-clearing; keep only the configuration.
        ctrl = value & ~(r::CtrlStart::mask | r::CtrlReset::mask);
        if (r::CtrlStart::test(value)) {
            ++conversions_started;
            status_ = r::StatusBusy::mask;
            remaining_ = conversion_polls;
        }
    }

private:
    void advance_conversion() {
        namespace r = drivers::temp_sensor_regs;
        if (!r::StatusBusy::test(status_) || stuck_busy) {
            return;
        }
        if (remaining_ > 0) {
            --remaining_;
            return;
        }
        status_ = inject_error ? r::StatusError::mask : r::StatusReady::mask;
    }

    std::uint32_t status_ = 0;
    std::uint32_t remaining_ = 0;
};

}  // namespace sim
