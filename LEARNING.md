# Learning guide (read this before putting the project on your CV)

You must be able to explain every line of this project in an interview. Work through the steps below in order; each one ends with questions an interviewer could ask.

## 1. HAL and dependency injection (`include/hal/`)
Read `register_bus.hpp` and `mmio_register_bus.hpp`.
- Why does the driver take `IRegisterBus&` instead of a base address?
- What does `volatile` prevent the compiler from doing? Why is `volatile` *not* enough for thread synchronisation?
- What is the cost of a virtual call, and when would firmware avoid it? (Answer: templates/static polymorphism.)

## 2. Registers and bit fields (`temp_sensor_regs.hpp`, `bitfield.hpp`)
- Work out `Field<2, 2>::set(0, 3)` on paper (shift=2, width=2, value=3).
- Why is `Field<0, 32>::mask` a special case? (Shifting a 32-bit value by 32 is undefined behaviour.)
- What makes the helpers type-safe? (Each field is its own type; shift/width are template parameters checked by `static_assert`, so an invalid field does not compile and a `Bit` cannot be used as a `Field`.)
- Why are START and RESET "self-clearing"?

## 3. The driver (`src/temp_sensor.cpp`)
- Explain the protocol: ID check → reset → configure → start → poll → read.
- Why keep `ctrl_shadow_`? Which test proves it matters?
- Convert raw `0xFFF0` to °C by hand (two's complement, 1/16 °C).
- Why is ERROR checked before READY?

## 4. Lock-free ring buffer (`spsc_ring_buffer.hpp`) — computer architecture
- Why must capacity be a power of two?
- What is a cache line? What is false sharing, and how does `alignas(64)` avoid it?
- Explain acquire/release in the push/pop pair. What could go wrong with `memory_order_relaxed` everywhere?
- Why is this safe for one producer and one consumer, but not for two producers?

## 5. State machine (`src/monitor.cpp`)
- Draw the state diagram from memory.
- Why does recovery happen only once before `Failed`?

## 6. Tests and CI
- Difference between the simulator (fake) and GoogleMock (mock). When do you use which?
- What does `InSequence` check?
- What do ASan, UBSan and TSan each find?

## 7. Extend it yourself (pick at least two — this makes it truly yours)
1. **Interrupt simulation:** add an `on_conversion_done` callback the simulator calls instead of polling; the producer side pushes from the "ISR".
2. **CRC check:** add a CRC-8 byte to DATA bits `[23:16]`, verify it in the driver, and test corrupted data.
3. **Second device:** add a pressure sensor with its own register map behind the same `IRegisterBus`.
4. **Static polymorphism:** make a `TempSensorDriver<Bus>` template version and compare binary size/performance.
5. **Code coverage:** add a gcov/lcov CI job and a coverage badge.
6. **Run on hardware:** implement `IRegisterBus` for your ESP32 using real I²C to a sensor.
