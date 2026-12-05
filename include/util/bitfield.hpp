#pragma once

#include <cstdint>

// Type-safe, compile-time helpers for bits and bit fields inside a 32-bit
// register.
//
// Each field is its own type, e.g. `using CtrlResolution = Field<2, 2>;`.
// Position and width are template parameters, so:
//  * a field that does not fit in 32 bits (or has width 0) fails to compile,
//  * shift and width can never be swapped or mistyped at a call site,
//  * a single Bit cannot be passed where a multi-bit Field is expected,
//  * masks are computed at compile time; there is no runtime cost.
namespace util {

template <unsigned Shift, unsigned Width>
struct Field {
    static_assert(Width >= 1u, "a field needs at least one bit");
    static_assert(Width <= 32u && Shift < 32u && Shift + Width <= 32u,
                  "field does not fit in a 32-bit register");

    static constexpr unsigned shift = Shift;
    static constexpr unsigned width = Width;

    // Width 32 is a special case: `1u << 32` would be undefined behaviour.
    static constexpr std::uint32_t mask =
        (Width == 32u ? 0xFFFFFFFFu : ((1u << Width) - 1u)) << Shift;

    // Extract the field value from a register value.
    static constexpr std::uint32_t get(std::uint32_t reg) { return (reg & mask) >> Shift; }

    // Return `reg` with this field replaced by `value`. Bits outside the field
    // are preserved; a value wider than the field is truncated to fit.
    static constexpr std::uint32_t set(std::uint32_t reg, std::uint32_t value) {
        return (reg & ~mask) | ((value << Shift) & mask);
    }
};

template <unsigned Pos>
struct Bit {
    static_assert(Pos < 32u, "bit position must be 0..31");

    static constexpr unsigned pos = Pos;
    static constexpr std::uint32_t mask = 1u << Pos;

    static constexpr bool test(std::uint32_t reg) { return (reg & mask) != 0u; }
};

}  // namespace util
