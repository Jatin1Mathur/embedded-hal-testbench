#pragma once

#include <cstdint>

// constexpr helpers for reading and writing bit fields inside a 32-bit
// register. Everything is evaluated at compile time when the arguments are
// constants, and is checked with static_assert in the tests.
namespace util {

constexpr std::uint32_t field_mask(unsigned width, unsigned shift) {
    return (width >= 32u ? 0xFFFFFFFFu : ((1u << width) - 1u)) << shift;
}

constexpr std::uint32_t get_field(std::uint32_t reg, unsigned width, unsigned shift) {
    return (reg & field_mask(width, shift)) >> shift;
}

constexpr std::uint32_t set_field(std::uint32_t reg, unsigned width, unsigned shift,
                                  std::uint32_t value) {
    return (reg & ~field_mask(width, shift)) | ((value << shift) & field_mask(width, shift));
}

constexpr bool test_bit(std::uint32_t reg, unsigned bit) {
    return ((reg >> bit) & 1u) != 0u;
}

constexpr std::uint32_t bit(unsigned n) {
    return 1u << n;
}

}  // namespace util
