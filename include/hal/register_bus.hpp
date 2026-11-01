#pragma once

#include <cstdint>

namespace hal {

// Hardware abstraction for a block of 32-bit memory-mapped registers.
//
// Drivers talk to this interface instead of raw pointers. On the target the
// implementation is MmioRegisterBus (real volatile memory access); on the host
// it is a simulator or a GoogleMock mock, so driver logic can be tested
// without hardware.
class IRegisterBus {
public:
    virtual ~IRegisterBus() = default;

    virtual std::uint32_t read32(std::uint32_t offset) = 0;
    virtual void write32(std::uint32_t offset, std::uint32_t value) = 0;
};

}  // namespace hal
