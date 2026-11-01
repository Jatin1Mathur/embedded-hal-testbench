#pragma once

#include <cstdint>

#include "hal/register_bus.hpp"

namespace hal {

// Target implementation: memory-mapped I/O through volatile pointers.
//
// `volatile` tells the compiler every access has a side effect on the device,
// so reads and writes are never cached in a CPU register, merged or removed.
// (On a real SoC you may also need memory barriers and an uncached mapping.)
class MmioRegisterBus final : public IRegisterBus {
public:
    explicit MmioRegisterBus(std::uintptr_t base_address) : base_(base_address) {}

    std::uint32_t read32(std::uint32_t offset) override {
        return *reinterpret_cast<volatile std::uint32_t*>(base_ + offset);
    }

    void write32(std::uint32_t offset, std::uint32_t value) override {
        *reinterpret_cast<volatile std::uint32_t*>(base_ + offset) = value;
    }

private:
    std::uintptr_t base_;
};

}  // namespace hal
