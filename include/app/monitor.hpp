#pragma once

#include <cstdint>

#include "drivers/temp_sensor.hpp"
#include "util/spsc_ring_buffer.hpp"

namespace app {

enum class MonitorState {
    Uninitialised,  // device not configured yet
    Running,        // healthy, producing samples
    Degraded,       // recent read failed, still retrying
    Failed,         // recovery failed or wrong device; needs intervention
};

using SampleBuffer = util::SpscRingBuffer<std::int32_t, 64>;

struct MonitorStats {
    std::uint32_t samples = 0;
    std::uint32_t faults = 0;
    std::uint32_t dropped = 0;     // samples lost because the buffer was full
    std::uint32_t recoveries = 0;  // successful re-initialisations
};

// Fault-tolerant acquisition state machine. Call step() once per cycle
// (e.g. from a timer). Samples go into a lock-free ring buffer that another
// thread drains.
class Monitor {
public:
    Monitor(drivers::TempSensorDriver& sensor, SampleBuffer& buffer,
            std::uint32_t max_consecutive_faults = 3,
            drivers::Resolution resolution = drivers::Resolution::Bits12);

    MonitorState step();

    MonitorState state() const { return state_; }
    const MonitorStats& stats() const { return stats_; }

private:
    void handle_reading(const drivers::Reading& reading);
    void try_recover();

    drivers::TempSensorDriver& sensor_;
    SampleBuffer& buffer_;
    std::uint32_t max_consecutive_faults_;
    drivers::Resolution resolution_;

    MonitorState state_ = MonitorState::Uninitialised;
    std::uint32_t consecutive_faults_ = 0;
    MonitorStats stats_{};
};

}  // namespace app
