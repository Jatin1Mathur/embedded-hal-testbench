#include "app/monitor.hpp"

namespace app {

using drivers::SensorStatus;

Monitor::Monitor(drivers::TempSensorDriver& sensor, SampleBuffer& buffer,
                 std::uint32_t max_consecutive_faults, drivers::Resolution resolution)
    : sensor_(sensor),
      buffer_(buffer),
      max_consecutive_faults_(max_consecutive_faults),
      resolution_(resolution) {}

MonitorState Monitor::step() {
    switch (state_) {
        case MonitorState::Uninitialised: {
            const SensorStatus status = sensor_.init(resolution_);
            if (status == SensorStatus::Ok) {
                state_ = MonitorState::Running;
            } else {
                ++stats_.faults;
                state_ = MonitorState::Failed;
            }
            break;
        }
        case MonitorState::Running:
        case MonitorState::Degraded:
            handle_reading(sensor_.read());
            break;
        case MonitorState::Failed:
            break;  // stay failed; a supervisor must reset the system
    }
    return state_;
}

void Monitor::handle_reading(const drivers::Reading& reading) {
    if (reading.status == SensorStatus::Ok) {
        consecutive_faults_ = 0;
        state_ = MonitorState::Running;
        ++stats_.samples;
        if (!buffer_.push(reading.milli_celsius)) {
            ++stats_.dropped;
        }
        return;
    }

    ++stats_.faults;
    ++consecutive_faults_;
    state_ = MonitorState::Degraded;

    if (consecutive_faults_ >= max_consecutive_faults_) {
        try_recover();
    }
}

void Monitor::try_recover() {
    // Re-initialise the device (soft reset + reconfigure). If that fails too,
    // give up and report Failed instead of looping forever.
    if (sensor_.init(resolution_) == SensorStatus::Ok) {
        ++stats_.recoveries;
        consecutive_faults_ = 0;
        state_ = MonitorState::Running;
    } else {
        state_ = MonitorState::Failed;
    }
}

}  // namespace app
