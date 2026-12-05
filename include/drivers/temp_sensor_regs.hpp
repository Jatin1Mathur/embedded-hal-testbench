#pragma once

#include <cstdint>

#include "util/bitfield.hpp"

// Register map of a (simulated) memory-mapped temperature sensor.
// Written like a datasheet: offsets, bit positions and field widths.
// Every bit and field is its own type (see util/bitfield.hpp).
namespace drivers::temp_sensor_regs {

// Register offsets from the device base address.
constexpr std::uint32_t kCtrl = 0x00;    // control register        (R/W)
constexpr std::uint32_t kStatus = 0x04;  // status register         (R)
constexpr std::uint32_t kData = 0x08;    // conversion result       (R, read clears READY)
constexpr std::uint32_t kId = 0x0C;      // device identification   (R)

// CTRL bits and fields
using CtrlStart = util::Bit<0>;           // write 1: start one conversion (self-clearing)
using CtrlReset = util::Bit<1>;           // write 1: soft reset (self-clearing)
using CtrlResolution = util::Field<2, 2>; // RESOLUTION field [3:2]

// STATUS bits
using StatusBusy = util::Bit<0>;   // conversion in progress
using StatusReady = util::Bit<1>;  // result available in DATA
using StatusError = util::Bit<2>;  // conversion failed

// DATA: signed 16-bit two's complement in bits [15:0], unit = 1/16 degC
using DataTemp = util::Field<0, 16>;

// ID register value: ASCII "TSN1"
constexpr std::uint32_t kDeviceId = 0x54534E31;

}  // namespace drivers::temp_sensor_regs
