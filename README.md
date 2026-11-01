# Embedded HAL Testbench

Firmware-style C++17 code for a memory-mapped sensor device, written so that all driver and application logic can be tested on a normal Linux PC, without hardware, in CI.

![CI](https://github.com/Jatin1Mathur/embedded-hal-testbench/actions/workflows/ci.yml/badge.svg)

## What it shows

| Topic | Where |
|---|---|
| Hardware abstraction layer with dependency injection | `include/hal/register_bus.hpp` |
| Memory-mapped I/O with `volatile` | `include/hal/mmio_register_bus.hpp` |
| Datasheet-style register map, bit fields | `include/drivers/temp_sensor_regs.hpp`, `include/util/bitfield.hpp` |
| Device driver: ID check, soft reset, start/poll/read protocol, timeouts | `src/temp_sensor.cpp` |
| Two's complement sign extension, fixed-point conversion | `TempSensorDriver::raw_to_milli_celsius` |
| Lock-free SPSC ring buffer: atomics, acquire/release, cache-line alignment | `include/util/spsc_ring_buffer.hpp` |
| Fault-tolerant state machine with recovery | `src/monitor.cpp` |
| Behavioural device simulator with fault injection | `sim/sim_temp_sensor.hpp` |
| GoogleTest + GoogleMock (exact register protocol checks) | `tests/` |
| CI: GCC + Clang, ASan/UBSan and ThreadSanitizer, `-Werror` | `.github/workflows/ci.yml` |

## Architecture

```mermaid
flowchart TD
    M[app::Monitor<br/>state machine] --> D[drivers::TempSensorDriver]
    M --> RB[util::SpscRingBuffer<br/>lock-free samples]
    D --> I[hal::IRegisterBus<br/>interface]
    I --> T[MmioRegisterBus<br/>target: volatile MMIO]
    I --> S[SimTempSensor<br/>host: simulator]
    I --> K[MockRegisterBus<br/>host: GoogleMock]
```

The driver only knows `IRegisterBus`. On the target the bus is real memory-mapped I/O; in tests it is either a simulator (behaviour over time, fault injection) or a GoogleMock mock (exact order and values of register reads/writes).

### Register map (simulated device)

| Offset | Name | Bits |
|---|---|---|
| `0x00` | CTRL | `[0]` START (self-clearing), `[1]` RESET (self-clearing), `[3:2]` RESOLUTION |
| `0x04` | STATUS | `[0]` BUSY, `[1]` READY, `[2]` ERROR |
| `0x08` | DATA | `[15:0]` signed temperature, 1/16 °C, read clears READY |
| `0x0C` | ID | `0x54534E31` ("TSN1") |

### Monitor state machine

```mermaid
stateDiagram-v2
    [*] --> Uninitialised
    Uninitialised --> Running: init OK
    Uninitialised --> Failed: wrong device
    Running --> Degraded: read fault
    Degraded --> Running: good read
    Degraded --> Running: N faults, re-init OK
    Degraded --> Failed: N faults, re-init fails
```

## Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure

# with sanitizers
cmake -S . -B build-asan -DSANITIZER=address && cmake --build build-asan && ctest --test-dir build-asan
cmake -S . -B build-tsan -DSANITIZER=thread  && cmake --build build-tsan && ctest --test-dir build-tsan
```

Requires CMake ≥ 3.16 and a C++17 compiler. GoogleTest is downloaded automatically.

## Design decisions

- **Interface instead of raw pointers.** Drivers depend on `IRegisterBus`, so the same driver code runs on the target and in host tests.
- **Shadow register for CTRL.** START is OR-ed onto the stored configuration so starting a conversion never clears the resolution bits (a test checks this).
- **ERROR is checked before READY.** The driver never reads DATA if the device reports an error.
- **Bounded polling.** Every wait has a poll budget, so a stuck device gives `Timeout` instead of hanging the firmware.
- **Recovery, but not forever.** After N consecutive faults the monitor resets the device once; if that fails it reports `Failed` for a supervisor to handle.
- **Power-of-two ring buffer with separate cache lines** for head and tail, to avoid modulo division and false sharing.
