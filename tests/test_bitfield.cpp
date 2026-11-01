#include <gtest/gtest.h>

#include "util/bitfield.hpp"

using namespace util;

// Compile-time checks: these fail the build, not just the test run.
static_assert(field_mask(2, 2) == 0b1100u);
static_assert(field_mask(32, 0) == 0xFFFFFFFFu);
static_assert(get_field(0xABCD1234u, 16, 16) == 0xABCDu);
static_assert(set_field(0u, 2, 2, 3u) == 0b1100u);
static_assert(test_bit(0b100u, 2));

TEST(Bitfield, SetFieldPreservesOtherBits) {
    const std::uint32_t reg = 0xFFFFFFFFu;
    EXPECT_EQ(set_field(reg, 4, 8, 0x0u), 0xFFFFF0FFu);
}

TEST(Bitfield, SetFieldTruncatesValueToFieldWidth) {
    // 0x1F does not fit in 4 bits; only the low 4 bits may be written.
    EXPECT_EQ(set_field(0u, 4, 0, 0x1Fu), 0xFu);
}

TEST(Bitfield, GetFieldExtractsMiddleBits) {
    EXPECT_EQ(get_field(0b1011'0000u, 3, 4), 0b011u);
}
