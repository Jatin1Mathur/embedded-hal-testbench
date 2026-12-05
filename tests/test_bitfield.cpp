#include <gtest/gtest.h>

#include <type_traits>

#include "drivers/temp_sensor_regs.hpp"
#include "util/bitfield.hpp"

using util::Bit;
using util::Field;
namespace regs = drivers::temp_sensor_regs;

// Compile-time checks: these fail the build, not just the test run.
static_assert(Field<2, 2>::mask == 0b1100u);
static_assert(Field<0, 32>::mask == 0xFFFFFFFFu);  // no UB for a full-width field
static_assert(Field<16, 16>::get(0xABCD1234u) == 0xABCDu);
static_assert(Field<2, 2>::set(0u, 3u) == 0b1100u);
static_assert(Bit<2>::test(0b100u));
static_assert(Bit<31>::mask == 0x80000000u);

// Type safety: every bit and field of the register map is a distinct type.
// (Field<30, 4> or Bit<32> would not compile at all: see static_assert in bitfield.hpp.)
static_assert(!std::is_same_v<regs::CtrlStart, regs::CtrlReset>);
static_assert(!std::is_same_v<regs::CtrlResolution, regs::DataTemp>);
static_assert(regs::CtrlResolution::shift == 2u && regs::CtrlResolution::width == 2u);

TEST(Bitfield, SetFieldPreservesOtherBits) {
    const std::uint32_t reg = 0xFFFFFFFFu;
    EXPECT_EQ((Field<8, 4>::set(reg, 0x0u)), 0xFFFFF0FFu);
}

TEST(Bitfield, SetFieldTruncatesValueToFieldWidth) {
    // 0x1F does not fit in 4 bits; only the low 4 bits may be written.
    EXPECT_EQ((Field<0, 4>::set(0u, 0x1Fu)), 0xFu);
}

TEST(Bitfield, GetFieldExtractsMiddleBits) {
    EXPECT_EQ((Field<4, 3>::get(0b1011'0000u)), 0b011u);
}
