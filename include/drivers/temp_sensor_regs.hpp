#pragma once

#include <cstdint>

#include "util/bitfield.hpp"

// Register map of a (simulated) memory-mapped temperature sensor.
// Written like a datasheet: offsets, bit positions and field widths.
namespace drivers::temp_sensor_regs {

// Register offsets from the device base address.
constexpr std::uint32_t kCtrl = 0x00;    // control register        (R/W)
constexpr std::uint32_t kStatus = 0x04;  // status register         (R)
constexpr std::uint32_t kData = 0x08;    // conversion result       (R, read clears READY)
constexpr std::uint32_t kId = 0x0C;      // device identification   (R)

// CTRL bits and fields
constexpr unsigned kCtrlStartBit = 0;   // write 1: start one conversion (self-clearing)
constexpr unsigned kCtrlResetBit = 1;   // write 1: soft reset (self-clearing)
constexpr unsigned kCtrlResShift = 2;   // RESOLUTION field [3:2]
constexpr unsigned kCtrlResWidth = 2;

// STATUS bits
constexpr unsigned kStatusBusyBit = 0;   // conversion in progress
constexpr unsigned kStatusReadyBit = 1;  // result available in DATA
constexpr unsigned kStatusErrorBit = 2;  // conversion failed

// DATA: signed 16-bit two's complement in bits [15:0], unit = 1/16 degC
constexpr unsigned kDataShift = 0;
constexpr unsigned kDataWidth = 16;

// ID register value: ASCII "TSN1"
constexpr std::uint32_t kDeviceId = 0x54534E31;

}  // namespace drivers::temp_sensor_regs
