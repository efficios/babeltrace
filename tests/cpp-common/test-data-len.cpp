/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <limits>
#include <string>
#include <type_traits>

#include "cpp-common/bt2c/data-len.hpp"
#include "cpp-common/bt2c/exc.hpp"
#include "cpp-common/bt2c/fmt.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers.hpp"

using namespace bt2c::literals::datalen;

TEST_CASE("bt2c::BitDataLen::fromBits() sets the expected number of bits")
{
    CHECK(bt2c::BitDataLen::fromBits(10).bits() == 10);
    CHECK(bt2c::BitDataLen::fromBits(0).bits() == 0);
    CHECK(bt2c::BitDataLen::fromBits(~0ULL).bits() == ~0ULL);
}

TEST_CASE("bt2c::BitDataLen::fromBytes(unsigned long long) sets the expected number of bits")
{
    CHECK(bt2c::BitDataLen::fromBytes(4).bits() == 32);
    CHECK(bt2c::BitDataLen::fromBytes(0).bits() == 0);
    CHECK(bt2c::BitDataLen::fromBytes((1ULL << 61) - 1).bits() == ~7ULL);
}

TEST_CASE(
    "bt2c::BitDataLen::fromBytes(unsigned long long) throws when the number of bits doesn't fit")
{
    CHECK_THROWS_AS(bt2c::BitDataLen::fromBytes(1ULL << 61), bt2c::OverflowError);
    CHECK_THROWS_WITH(bt2c::BitDataLen::fromBytes(1ULL << 61),
                      "`2305843009213693952 * 8` doesn't fit a 64-bit unsigned integer");
}

TEST_CASE("bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen) returns the equivalent bit data length")
{
    CHECK(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBytes(4)) == 32_bits);
    CHECK(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBytes(0)) == 0_bits);
    CHECK(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBytes((1ULL << 61) - 1)).bits() ==
          ~7ULL);
}

TEST_CASE(
    "bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen) throws when the number of bits doesn't fit")
{
    CHECK_THROWS_AS(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBytes(1ULL << 61)),
                    bt2c::OverflowError);
    CHECK_THROWS_WITH(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBytes(1ULL << 61)),
                      "`2305843009213693952 * 8` doesn't fit a 64-bit unsigned integer");
}

TEST_CASE("bt2c::BitDataLen::fromBytesDbg(unsigned long long) sets the expected number of bits")
{
    CHECK(bt2c::BitDataLen::fromBytesDbg(4).bits() == 32);
    CHECK(bt2c::BitDataLen::fromBytesDbg(0).bits() == 0);
    CHECK(bt2c::BitDataLen::fromBytesDbg((1ULL << 61) - 1).bits() == ~7ULL);
}

TEST_CASE(
    "bt2c::BitDataLen::fromBytesDbg(bt2c::ByteDataLen) returns the equivalent bit data length")
{
    CHECK(bt2c::BitDataLen::fromBytesDbg(bt2c::ByteDataLen::fromBytes(4)) == 32_bits);
    CHECK(bt2c::BitDataLen::fromBytesDbg(bt2c::ByteDataLen::fromBytes(0)) == 0_bits);
    CHECK(bt2c::BitDataLen::fromBytesDbg(bt2c::ByteDataLen::fromBytes((1ULL << 61) - 1)).bits() ==
          ~7ULL);
}

TEST_CASE("bt2c::BitDataLen operations which may throw are only `noexcept` with the `Dbg` suffix")
{
    constexpr auto len = bt2c::BitDataLen::fromBits(8);
    auto mutLen = len;

    STATIC_REQUIRE_FALSE(noexcept(bt2c::BitDataLen::fromBytes(1)));
    STATIC_REQUIRE_FALSE(noexcept(len + len));
    STATIC_REQUIRE_FALSE(noexcept(len - len));
    STATIC_REQUIRE_FALSE(noexcept(mutLen += len));
    STATIC_REQUIRE_FALSE(noexcept(mutLen -= len));
    STATIC_REQUIRE(noexcept(bt2c::BitDataLen::fromBytesDbg(1)));
    STATIC_REQUIRE(noexcept(len.addDbg(len)));
    STATIC_REQUIRE(noexcept(len.subDbg(len)));
    STATIC_REQUIRE(noexcept(bt2c::BitDataLen::fromBits(1)));
    STATIC_REQUIRE(noexcept(len.bits()));
    STATIC_REQUIRE(noexcept(len.bytes()));
    STATIC_REQUIRE(noexcept(*len));
    STATIC_REQUIRE(noexcept(len.hasExtraBits()));
    STATIC_REQUIRE(noexcept(len.extraBitCount()));
    STATIC_REQUIRE(noexcept(len.isPowOfTwo()));
    STATIC_REQUIRE(noexcept(len < len));
}

TEST_CASE("bt2c::BitDataLen::operator+=() throws when the sum doesn't fit")
{
    auto len = bt2c::BitDataLen::fromBits(~0ULL);

    CHECK_THROWS_WITH(len += 1_bits,
                      "`18446744073709551615 + 1` doesn't fit a 64-bit unsigned integer");
    CHECK(len.bits() == ~0ULL);
}

TEST_CASE("bt2c::BitDataLen::operator-=() throws when the difference is negative")
{
    auto len = bt2c::BitDataLen::fromBits(8);

    CHECK_THROWS_WITH(len -= 9_bits, "`8 - 9` doesn't fit a 64-bit unsigned integer");
    CHECK(len.bits() == 8);
}

TEST_CASE("operator+() and operator-() with `bt2c::BitDataLen` throw on overflow")
{
    CHECK_THROWS_AS(bt2c::BitDataLen::fromBits(1ULL << 63) + bt2c::BitDataLen::fromBits(1ULL << 63),
                    bt2c::OverflowError);
    CHECK_THROWS_AS(1_bits - 2_bits, bt2c::OverflowError);
}

TEST_CASE("bt2c::BitDataLen::addDbg() returns the sum")
{
    const auto len = 8_bits;

    CHECK(len.addDbg(4_bits) == 12_bits);
    CHECK(len == 8_bits);
}

TEST_CASE("bt2c::BitDataLen::subDbg() returns the difference")
{
    const auto len = 8_bits;

    CHECK(len.subDbg(3_bits) == 5_bits);
    CHECK(len == 8_bits);
}

TEST_CASE("bt2c::BitDataLen is usable in constant expressions")
{
    STATIC_REQUIRE((2_KiBits + 8_bits - 2_bits).bits() == 2 * 1024 + 6);
    STATIC_REQUIRE((bt2c::BitDataLen::fromBytes(3) + bt2c::BitDataLen::fromBytes(3)).bits() == 48);
    STATIC_REQUIRE(bt2c::BitDataLen::fromBytesDbg(3).addDbg(5_bits).subDbg(1_bits).bits() == 28);
    STATIC_REQUIRE((8_bits - 3_bits).bits() == 5);
    STATIC_REQUIRE(*bt2c::BitDataLen::fromBits(7) == 7);
    STATIC_REQUIRE(bt2c::BitDataLen::fromBits(23).bytes() == 2);
    STATIC_REQUIRE(bt2c::BitDataLen::fromBits(23).hasExtraBits());
    STATIC_REQUIRE(bt2c::BitDataLen::fromBits(23).extraBitCount() == 7);
    STATIC_REQUIRE(bt2c::BitDataLen::fromBits(8).isPowOfTwo());
    STATIC_REQUIRE(3_bits < 4_bits);
    STATIC_REQUIRE(3_bits == 3_bits);
}

TEST_CASE("bt2c::BitDataLen::bytes() floors the number of bytes")
{
    CHECK(bt2c::BitDataLen::fromBits(10).bytes() == 1);
    CHECK(bt2c::BitDataLen::fromBits(16).bytes() == 2);
    CHECK(bt2c::BitDataLen::fromBits(23).bytes() == 2);
}

TEST_CASE("bt2c::BitDataLen::hasExtraBits() with extra bits")
{
    CHECK(bt2c::BitDataLen::fromBits(10).hasExtraBits());
}

TEST_CASE("bt2c::BitDataLen::hasExtraBits() without extra bits")
{
    CHECK_FALSE(bt2c::BitDataLen::fromBits(16).hasExtraBits());
    CHECK_FALSE(bt2c::BitDataLen::fromBits(0).hasExtraBits());
}

TEST_CASE("bt2c::BitDataLen::extraBitCount() returns the expected value")
{
    CHECK(bt2c::BitDataLen::fromBits(10).extraBitCount() == 2);
    CHECK(bt2c::BitDataLen::fromBits(16).extraBitCount() == 0);
    CHECK(bt2c::BitDataLen::fromBits(23).extraBitCount() == 7);
}

TEST_CASE("bt2c::BitDataLen::isPowOfTwo() with a power of two")
{
    CHECK(bt2c::BitDataLen::fromBits(1).isPowOfTwo());
    CHECK(bt2c::BitDataLen::fromBits(8).isPowOfTwo());
    CHECK(bt2c::BitDataLen::fromBits(1024).isPowOfTwo());
}

TEST_CASE("bt2c::BitDataLen::isPowOfTwo() with a value which isn't a power of two")
{
    CHECK_FALSE(bt2c::BitDataLen::fromBits(0).isPowOfTwo());
    CHECK_FALSE(bt2c::BitDataLen::fromBits(9).isPowOfTwo());
    CHECK_FALSE(bt2c::BitDataLen::fromBits(1023).isPowOfTwo());
}

TEST_CASE("Dereference operator of `bt2c::BitDataLen` is an alias of bits()")
{
    const auto len = bt2c::BitDataLen::fromBits(42);

    CHECK(*len == len.bits());
}

TEST_CASE("bt2c::BitDataLen::operator==() works as expected")
{
    CHECK(bt2c::BitDataLen::fromBits(8) == bt2c::BitDataLen::fromBits(8));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(8) == bt2c::BitDataLen::fromBits(9));
}

TEST_CASE("bt2c::BitDataLen::operator!=() works as expected")
{
    CHECK(bt2c::BitDataLen::fromBits(8) != bt2c::BitDataLen::fromBits(9));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(8) != bt2c::BitDataLen::fromBits(8));
}

TEST_CASE("bt2c::BitDataLen::operator<() works as expected")
{
    CHECK(bt2c::BitDataLen::fromBits(8) < bt2c::BitDataLen::fromBits(9));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(9) < bt2c::BitDataLen::fromBits(8));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(8) < bt2c::BitDataLen::fromBits(8));
}

TEST_CASE("bt2c::BitDataLen::operator<=() works as expected")
{
    CHECK(bt2c::BitDataLen::fromBits(8) <= bt2c::BitDataLen::fromBits(9));
    CHECK(bt2c::BitDataLen::fromBits(8) <= bt2c::BitDataLen::fromBits(8));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(9) <= bt2c::BitDataLen::fromBits(8));
}

TEST_CASE("bt2c::BitDataLen::operator>() works as expected")
{
    CHECK(bt2c::BitDataLen::fromBits(9) > bt2c::BitDataLen::fromBits(8));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(8) > bt2c::BitDataLen::fromBits(9));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(8) > bt2c::BitDataLen::fromBits(8));
}

TEST_CASE("bt2c::BitDataLen::operator>=() works as expected")
{
    CHECK(bt2c::BitDataLen::fromBits(9) >= bt2c::BitDataLen::fromBits(8));
    CHECK(bt2c::BitDataLen::fromBits(8) >= bt2c::BitDataLen::fromBits(8));
    CHECK_FALSE(bt2c::BitDataLen::fromBits(8) >= bt2c::BitDataLen::fromBits(9));
}

TEST_CASE("bt2c::BitDataLen::operator+=() adds bits")
{
    auto len = bt2c::BitDataLen::fromBits(8);
    auto& ret = (len += bt2c::BitDataLen::fromBits(4));

    CHECK(len == bt2c::BitDataLen::fromBits(12));
    CHECK(&ret == &len);
}

TEST_CASE("bt2c::BitDataLen::operator-=() subtracts bits")
{
    auto len = bt2c::BitDataLen::fromBits(8);
    auto& ret = (len -= bt2c::BitDataLen::fromBits(4));

    CHECK(len == bt2c::BitDataLen::fromBits(4));
    CHECK(&ret == &len);
}

TEST_CASE("operator+() returns the sum of two `bt2c::BitDataLen` instances")
{
    const auto len = bt2c::BitDataLen::fromBits(8);

    CHECK(len + bt2c::BitDataLen::fromBits(4) == bt2c::BitDataLen::fromBits(12));
    CHECK(len == bt2c::BitDataLen::fromBits(8));
}

TEST_CASE("operator-() returns the difference of two `bt2c::BitDataLen` instances")
{
    const auto len = bt2c::BitDataLen::fromBits(8);

    CHECK(len - bt2c::BitDataLen::fromBits(4) == bt2c::BitDataLen::fromBits(4));
    CHECK(len == bt2c::BitDataLen::fromBits(8));
}

TEST_CASE("`_bits` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(10_bits == bt2c::BitDataLen::fromBits(10));
}

TEST_CASE("`_KiBits` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(2_KiBits == bt2c::BitDataLen::fromBits(2 * 1024ULL));
}

TEST_CASE("`_MiBits` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(2_MiBits == bt2c::BitDataLen::fromBits(2 * 1024ULL * 1024));
}

TEST_CASE("`_GiBits` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(2_GiBits == bt2c::BitDataLen::fromBits(2 * 1024ULL * 1024 * 1024));
}

TEST_CASE("bt2c::ByteDataLen::fromBytes() sets the expected number of bytes")
{
    CHECK(bt2c::ByteDataLen::fromBytes(10).bytes() == 10);
    CHECK(bt2c::ByteDataLen::fromBytes(0).bytes() == 0);
    CHECK(bt2c::ByteDataLen::fromBytes(~0ULL).bytes() == ~0ULL);
}

TEST_CASE("bt2c::ByteDataLen::fromBits(unsigned long long) sets the expected number of bytes")
{
    CHECK(bt2c::ByteDataLen::fromBits(32).bytes() == 4);
    CHECK(bt2c::ByteDataLen::fromBits(0).bytes() == 0);
    CHECK(bt2c::ByteDataLen::fromBits(~7ULL).bytes() == (1ULL << 61) - 1);
}

TEST_CASE(
    "bt2c::ByteDataLen::fromBits(unsigned long long) throws when the number of bits isn't a multiple of 8")
{
    CHECK_THROWS_AS(bt2c::ByteDataLen::fromBits(13), bt2c::ValueError);
    CHECK_THROWS_AS(bt2c::ByteDataLen::fromBits(13), bt2c::Error);
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(13),
                      "Bit data length of 13 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(1),
                      "Bit data length of 1 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(7),
                      "Bit data length of 7 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(65),
                      "Bit data length of 65 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(~0ULL),
                      "Bit data length of 18446744073709551615 bits isn't a multiple of 8 bits");
}

TEST_CASE("bt2c::ByteDataLen::fromBitsDbg(unsigned long long) sets the expected number of bytes")
{
    CHECK(bt2c::ByteDataLen::fromBitsDbg(32).bytes() == 4);
    CHECK(bt2c::ByteDataLen::fromBitsDbg(0).bytes() == 0);
    CHECK(bt2c::ByteDataLen::fromBitsDbg(~7ULL).bytes() == (1ULL << 61) - 1);
}

TEST_CASE("bt2c::ByteDataLen::fromBits(bt2c::BitDataLen) returns the equivalent byte data length")
{
    CHECK(bt2c::ByteDataLen::fromBits(32_bits) == bt2c::ByteDataLen::fromBytes(4));
    CHECK(bt2c::ByteDataLen::fromBits(0_bits) == bt2c::ByteDataLen::fromBytes(0));
    CHECK(bt2c::ByteDataLen::fromBits(bt2c::BitDataLen::fromBits(~7ULL)).bytes() ==
          (1ULL << 61) - 1);
}

TEST_CASE(
    "bt2c::ByteDataLen::fromBits(bt2c::BitDataLen) throws when the bit data length has extra bits")
{
    CHECK_THROWS_AS(bt2c::ByteDataLen::fromBits(13_bits), bt2c::ValueError);
    CHECK_THROWS_AS(bt2c::ByteDataLen::fromBits(13_bits), bt2c::Error);
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(13_bits),
                      "Bit data length of 13 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(1_bits),
                      "Bit data length of 1 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(7_bits),
                      "Bit data length of 7 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(65_bits),
                      "Bit data length of 65 bits isn't a multiple of 8 bits");
    CHECK_THROWS_WITH(bt2c::ByteDataLen::fromBits(bt2c::BitDataLen::fromBits(~0ULL)),
                      "Bit data length of 18446744073709551615 bits isn't a multiple of 8 bits");
}

TEST_CASE(
    "bt2c::ByteDataLen::fromBitsDbg(bt2c::BitDataLen) returns the equivalent byte data length")
{
    CHECK(bt2c::ByteDataLen::fromBitsDbg(32_bits) == bt2c::ByteDataLen::fromBytes(4));
    CHECK(bt2c::ByteDataLen::fromBitsDbg(0_bits) == bt2c::ByteDataLen::fromBytes(0));
    CHECK(bt2c::ByteDataLen::fromBitsDbg(bt2c::BitDataLen::fromBits(~7ULL)).bytes() ==
          (1ULL << 61) - 1);
}

TEST_CASE("bt2c::ByteDataLen operations which may throw are only `noexcept` with the `Dbg` suffix")
{
    constexpr auto len = bt2c::ByteDataLen::fromBytes(8);
    auto mutLen = len;

    STATIC_REQUIRE_FALSE(noexcept(bt2c::BitDataLen::fromBytes(len)));
    STATIC_REQUIRE_FALSE(noexcept(bt2c::ByteDataLen::fromBits(8)));
    STATIC_REQUIRE_FALSE(noexcept(bt2c::ByteDataLen::fromBits(8_bits)));
    STATIC_REQUIRE_FALSE(noexcept(len + len));
    STATIC_REQUIRE_FALSE(noexcept(len - len));
    STATIC_REQUIRE_FALSE(noexcept(mutLen += len));
    STATIC_REQUIRE_FALSE(noexcept(mutLen -= len));
    STATIC_REQUIRE(noexcept(bt2c::BitDataLen::fromBytesDbg(len)));
    STATIC_REQUIRE(noexcept(len.addDbg(len)));
    STATIC_REQUIRE(noexcept(len.subDbg(len)));
    STATIC_REQUIRE(noexcept(bt2c::ByteDataLen::fromBytes(1)));
    STATIC_REQUIRE(noexcept(bt2c::ByteDataLen::fromBitsDbg(8)));
    STATIC_REQUIRE(noexcept(bt2c::ByteDataLen::fromBitsDbg(8_bits)));
    STATIC_REQUIRE(noexcept(len.bytes()));
    STATIC_REQUIRE(noexcept(*len));
    STATIC_REQUIRE(noexcept(len.isPowOfTwo()));
    STATIC_REQUIRE(noexcept(len < len));
}

TEST_CASE("bt2c::ByteDataLen::operator+=() throws when the sum doesn't fit")
{
    auto len = bt2c::ByteDataLen::fromBytes(~0ULL);

    CHECK_THROWS_WITH(len += bt2c::ByteDataLen::fromBytes(1),
                      "`18446744073709551615 + 1` doesn't fit a 64-bit unsigned integer");
    CHECK(len.bytes() == ~0ULL);
}

TEST_CASE("bt2c::ByteDataLen::operator-=() throws when the difference is negative")
{
    auto len = bt2c::ByteDataLen::fromBytes(8);

    CHECK_THROWS_WITH(len -= bt2c::ByteDataLen::fromBytes(9),
                      "`8 - 9` doesn't fit a 64-bit unsigned integer");
    CHECK(len.bytes() == 8);
}

TEST_CASE("operator+() and operator-() with `bt2c::ByteDataLen` throw on overflow")
{
    CHECK_THROWS_AS(bt2c::ByteDataLen::fromBytes(1ULL << 63) +
                        bt2c::ByteDataLen::fromBytes(1ULL << 63),
                    bt2c::OverflowError);
    CHECK_THROWS_AS(bt2c::ByteDataLen::fromBytes(1) - bt2c::ByteDataLen::fromBytes(2),
                    bt2c::OverflowError);
}

TEST_CASE("bt2c::ByteDataLen::addDbg() returns the sum")
{
    const auto len = bt2c::ByteDataLen::fromBytes(8);

    CHECK(len.addDbg(bt2c::ByteDataLen::fromBytes(4)) == bt2c::ByteDataLen::fromBytes(12));
    CHECK(len == bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("bt2c::ByteDataLen::subDbg() returns the difference")
{
    const auto len = bt2c::ByteDataLen::fromBytes(8);

    CHECK(len.subDbg(bt2c::ByteDataLen::fromBytes(3)) == bt2c::ByteDataLen::fromBytes(5));
    CHECK(len == bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("bt2c::ByteDataLen is usable in constant expressions")
{
    STATIC_REQUIRE((bt2c::ByteDataLen::fromBytes(3) + bt2c::ByteDataLen::fromBytes(3)).bytes() ==
                   6);
    STATIC_REQUIRE(bt2c::BitDataLen::fromBytesDbg(bt2c::ByteDataLen::fromBytes(3)
                                                      .addDbg(bt2c::ByteDataLen::fromBytes(5))
                                                      .subDbg(bt2c::ByteDataLen::fromBytes(1)))
                       .bits() == 56);
    STATIC_REQUIRE((bt2c::ByteDataLen::fromBytes(8) - bt2c::ByteDataLen::fromBytes(3)).bytes() ==
                   5);
    STATIC_REQUIRE(*bt2c::ByteDataLen::fromBytes(7) == 7);
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBytes(8).isPowOfTwo());
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBytes(3) < bt2c::ByteDataLen::fromBytes(4));
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBytes(3) == bt2c::ByteDataLen::fromBytes(3));
    STATIC_REQUIRE(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBytes(3)).bits() == 24);
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBits(32).bytes() == 4);
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBitsDbg(32).bytes() == 4);
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBits(32_bits).bytes() == 4);
    STATIC_REQUIRE(bt2c::ByteDataLen::fromBitsDbg(32_bits).bytes() == 4);
}

TEST_CASE("bt2c::ByteDataLen::isPowOfTwo() with a power of two")
{
    CHECK(bt2c::ByteDataLen::fromBytes(1).isPowOfTwo());
    CHECK(bt2c::ByteDataLen::fromBytes(8).isPowOfTwo());
    CHECK(bt2c::ByteDataLen::fromBytes(1024).isPowOfTwo());
}

TEST_CASE("bt2c::ByteDataLen::isPowOfTwo() with a value which isn't a power of two")
{
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(0).isPowOfTwo());
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(9).isPowOfTwo());
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(1023).isPowOfTwo());
}

TEST_CASE("Dereference operator of `bt2c::ByteDataLen` is an alias of bytes()")
{
    const auto len = bt2c::ByteDataLen::fromBytes(42);

    CHECK(*len == len.bytes());
}

TEST_CASE("bt2c::ByteDataLen::operator==() works as expected")
{
    CHECK(bt2c::ByteDataLen::fromBytes(8) == bt2c::ByteDataLen::fromBytes(8));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(8) == bt2c::ByteDataLen::fromBytes(9));
}

TEST_CASE("bt2c::ByteDataLen::operator!=() works as expected")
{
    CHECK(bt2c::ByteDataLen::fromBytes(8) != bt2c::ByteDataLen::fromBytes(9));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(8) != bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("bt2c::ByteDataLen::operator<() works as expected")
{
    CHECK(bt2c::ByteDataLen::fromBytes(8) < bt2c::ByteDataLen::fromBytes(9));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(9) < bt2c::ByteDataLen::fromBytes(8));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(8) < bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("bt2c::ByteDataLen::operator<=() works as expected")
{
    CHECK(bt2c::ByteDataLen::fromBytes(8) <= bt2c::ByteDataLen::fromBytes(9));
    CHECK(bt2c::ByteDataLen::fromBytes(8) <= bt2c::ByteDataLen::fromBytes(8));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(9) <= bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("bt2c::ByteDataLen::operator>() works as expected")
{
    CHECK(bt2c::ByteDataLen::fromBytes(9) > bt2c::ByteDataLen::fromBytes(8));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(8) > bt2c::ByteDataLen::fromBytes(9));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(8) > bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("bt2c::ByteDataLen::operator>=() works as expected")
{
    CHECK(bt2c::ByteDataLen::fromBytes(9) >= bt2c::ByteDataLen::fromBytes(8));
    CHECK(bt2c::ByteDataLen::fromBytes(8) >= bt2c::ByteDataLen::fromBytes(8));
    CHECK_FALSE(bt2c::ByteDataLen::fromBytes(8) >= bt2c::ByteDataLen::fromBytes(9));
}

TEST_CASE("operator==() between `bt2c::BitDataLen` and `bt2c::ByteDataLen` works as expected")
{
    CHECK(64_bits == 8_bytes);
    CHECK(8_bytes == 64_bits);
    CHECK_FALSE(65_bits == 8_bytes);
    CHECK_FALSE(8_bytes == 65_bits);
    CHECK_FALSE(63_bits == 8_bytes);
    CHECK_FALSE(8_bytes == 63_bits);
}

TEST_CASE("operator!=() between `bt2c::BitDataLen` and `bt2c::ByteDataLen` works as expected")
{
    CHECK(65_bits != 8_bytes);
    CHECK(8_bytes != 65_bits);
    CHECK(63_bits != 8_bytes);
    CHECK(8_bytes != 63_bits);
    CHECK_FALSE(64_bits != 8_bytes);
    CHECK_FALSE(8_bytes != 64_bits);
}

TEST_CASE("operator<() between `bt2c::BitDataLen` and `bt2c::ByteDataLen` works as expected")
{
    CHECK(63_bits < 8_bytes);
    CHECK_FALSE(64_bits < 8_bytes);
    CHECK_FALSE(65_bits < 8_bytes);
    CHECK(8_bytes < 65_bits);
    CHECK_FALSE(8_bytes < 64_bits);
    CHECK_FALSE(8_bytes < 63_bits);
}

TEST_CASE("operator<=() between `bt2c::BitDataLen` and `bt2c::ByteDataLen` works as expected")
{
    CHECK(63_bits <= 8_bytes);
    CHECK(64_bits <= 8_bytes);
    CHECK_FALSE(65_bits <= 8_bytes);
    CHECK(8_bytes <= 65_bits);
    CHECK(8_bytes <= 64_bits);
    CHECK_FALSE(8_bytes <= 63_bits);
}

TEST_CASE("operator>() between `bt2c::BitDataLen` and `bt2c::ByteDataLen` works as expected")
{
    CHECK(65_bits > 8_bytes);
    CHECK_FALSE(64_bits > 8_bytes);
    CHECK_FALSE(63_bits > 8_bytes);
    CHECK(8_bytes > 63_bits);
    CHECK_FALSE(8_bytes > 64_bits);
    CHECK_FALSE(8_bytes > 65_bits);
}

TEST_CASE("operator>=() between `bt2c::BitDataLen` and `bt2c::ByteDataLen` works as expected")
{
    CHECK(65_bits >= 8_bytes);
    CHECK(64_bits >= 8_bytes);
    CHECK_FALSE(63_bits >= 8_bytes);
    CHECK(8_bytes >= 63_bits);
    CHECK(8_bytes >= 64_bits);
    CHECK_FALSE(8_bytes >= 65_bits);
}

TEST_CASE("Comparison operators between `bt2c::BitDataLen` and `bt2c::ByteDataLen` "
          "handle byte data lengths of which the number of bits doesn't fit")
{
    /* The number of bits of `maxBytes` doesn't fit an `unsigned long long` */
    const auto maxBits = bt2c::BitDataLen::fromBits(std::numeric_limits<unsigned long long>::max());
    const auto maxBytes =
        bt2c::ByteDataLen::fromBytes(std::numeric_limits<unsigned long long>::max());

    CHECK(maxBits < maxBytes);
    CHECK(maxBits <= maxBytes);
    CHECK(maxBits != maxBytes);
    CHECK_FALSE(maxBits == maxBytes);
    CHECK_FALSE(maxBits > maxBytes);
    CHECK_FALSE(maxBits >= maxBytes);
    CHECK(maxBytes > maxBits);
    CHECK(maxBytes >= maxBits);
}

TEST_CASE("Comparison operators between `bt2c::BitDataLen` and `bt2c::ByteDataLen` are "
          "usable in constant expressions")
{
    static_assert(64_bits == 8_bytes);
    static_assert(8_bytes == 64_bits);
    static_assert(63_bits < 8_bytes);
    static_assert(8_bytes < 65_bits);
}

TEST_CASE("bt2c::ByteDataLen::operator+=() adds bytes")
{
    auto len = bt2c::ByteDataLen::fromBytes(8);
    auto& ret = (len += bt2c::ByteDataLen::fromBytes(4));

    CHECK(len == bt2c::ByteDataLen::fromBytes(12));
    CHECK(&ret == &len);
}

TEST_CASE("bt2c::ByteDataLen::operator-=() subtracts bytes")
{
    auto len = bt2c::ByteDataLen::fromBytes(8);
    auto& ret = (len -= bt2c::ByteDataLen::fromBytes(4));

    CHECK(len == bt2c::ByteDataLen::fromBytes(4));
    CHECK(&ret == &len);
}

TEST_CASE("operator+() returns the sum of two `bt2c::ByteDataLen` instances")
{
    const auto len = bt2c::ByteDataLen::fromBytes(8);

    CHECK(len + bt2c::ByteDataLen::fromBytes(4) == bt2c::ByteDataLen::fromBytes(12));
    CHECK(len == bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("operator-() returns the difference of two `bt2c::ByteDataLen` instances")
{
    const auto len = bt2c::ByteDataLen::fromBytes(8);

    CHECK(len - bt2c::ByteDataLen::fromBytes(3) == bt2c::ByteDataLen::fromBytes(5));
    CHECK(len == bt2c::ByteDataLen::fromBytes(8));
}

TEST_CASE("`_bytes` user-defined literal creates the expected `bt2c::ByteDataLen`")
{
    CHECK(10_bytes == bt2c::ByteDataLen::fromBytes(10));
}

TEST_CASE("`_KiBytes` user-defined literal creates the expected `bt2c::ByteDataLen`")
{
    CHECK(2_KiBytes == bt2c::ByteDataLen::fromBytes(2 * 1024ULL));
}

TEST_CASE("`_MiBytes` user-defined literal creates the expected `bt2c::ByteDataLen`")
{
    CHECK(2_MiBytes == bt2c::ByteDataLen::fromBytes(2 * 1024ULL * 1024));
}

TEST_CASE("`_GiBytes` user-defined literal creates the expected `bt2c::ByteDataLen`")
{
    CHECK(2_GiBytes == bt2c::ByteDataLen::fromBytes(2 * 1024ULL * 1024 * 1024));
}

TEST_CASE("Converting between `bt2c::ByteDataLen` and `bt2c::BitDataLen` round-trips")
{
    const auto byteLen = bt2c::ByteDataLen::fromBytes(1234);
    const auto bitLen = bt2c::BitDataLen::fromBits(1234 * 8);

    CHECK(bt2c::ByteDataLen::fromBits(bt2c::BitDataLen::fromBytes(byteLen)) == byteLen);
    CHECK(bt2c::ByteDataLen::fromBitsDbg(bt2c::BitDataLen::fromBytesDbg(byteLen)) == byteLen);
    CHECK(bt2c::BitDataLen::fromBytes(bt2c::ByteDataLen::fromBits(bitLen)) == bitLen);
    CHECK(bt2c::BitDataLen::fromBytesDbg(bt2c::ByteDataLen::fromBitsDbg(bitLen)) == bitLen);
}

TEST_CASE("bt2c::ValueError is a `bt2c::Error` with the expected default reason")
{
    STATIC_REQUIRE(std::is_base_of<bt2c::Error, bt2c::ValueError>::value);
    CHECK(std::string {bt2c::ValueError {}.what()} == "Value error");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` in bits")
{
    CHECK(fmt::format("{:b}", 0_bits) == "0b");
    CHECK(fmt::format("{:b}", 923_bits) == "923b");
    CHECK(fmt::format("{:b}", 283'492_bits) == "283492b");
    CHECK(fmt::format("{:b}", bt2c::BitDataLen::fromBytes(1_bytes)) == "8b");
    CHECK(fmt::format("{:b}", bt2c::BitDataLen::fromBytes(1'234'567'890_bytes)) == "9876543120b");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` in bytes")
{
    CHECK(fmt::format("{:B}", 0_bits) == "0B");
    CHECK(fmt::format("{:B}", bt2c::BitDataLen::fromBytes(193'932_bytes)) == "193932B");
    CHECK(fmt::format("{:B}", 8_bits) == "1B");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` in bytes with extra bits")
{
    CHECK(fmt::format("{:B}", 3_bits) == "0B+3b");
    CHECK(fmt::format("{:B}", bt2c::BitDataLen::fromBytes(193'932_bytes) + 5_bits) == "193932B+5b");
}

TEST_CASE("{fmt} human-readable formatting of an exact `bt2c::BitDataLen`")
{
    CHECK(fmt::format("{:h}", 0_bits) == "0B");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(937_bytes)) == "937B");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1023_bytes)) == "1023B");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1_KiBytes)) == "1KiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(78_KiBytes)) == "78KiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(44_MiBytes)) == "44MiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(133_GiBytes)) == "133GiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1024_GiBytes)) == "1TiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1ULL << 60)) == "1EiB");
}

TEST_CASE("{fmt} human-readable formatting of an inexact `bt2c::BitDataLen`")
{
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(133_GiBytes + 409_MiBytes)) ==
          "~133.4GiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(78_KiBytes + 133_bytes)) == "~78.1KiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(3_MiBytes + 17_bytes)) == "~3.0MiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(937_bytes) + 3_bits) == "~937.4B");
    CHECK(fmt::format("{:h}", 3_bits) == "~0.4B");
}

TEST_CASE(
    "{fmt} human-readable formatting of a `bt2c::BitDataLen` which is inexact by a single bit")
{
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(133_GiBytes) + 1_bits) == "~133.0GiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(44_MiBytes) - 1_bits) == "~44.0MiB");
}

TEST_CASE("{fmt} human-readable formatting of a `bt2c::BitDataLen` near a unit boundary")
{
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1_GiBytes - 1_bytes)) == "~1.0GiB");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1_KiBytes - 1_bytes)) == "1023B");
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBytes(1_KiBytes) - 1_bits) == "~1023.9B");
}

TEST_CASE("{fmt} human-readable formatting of the maximum `bt2c::BitDataLen`")
{
    CHECK(fmt::format("{:h}", bt2c::BitDataLen::fromBits(~0ULL)) == "~2.0EiB");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` without a format specifier")
{
    CHECK(fmt::format("{}", 0_bits) == "0B");
    CHECK(fmt::format("{}", bt2c::BitDataLen::fromBytes(193'932_bytes)) == "193932B");
    CHECK(fmt::format("{}", bt2c::BitDataLen::fromBytes(1687_bytes) + 5_bits) == "1687B+5b");
    CHECK(fmt::format("{}", 3_bits) == "0B+3b");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` with an invalid format specifier")
{
    CHECK_THROWS_AS(fmt::format(fmt::runtime("{:x}"), 1_bits), fmt::format_error);
    CHECK_THROWS_AS(fmt::format(fmt::runtime("{:bb}"), 1_bits), fmt::format_error);
}

TEST_CASE("{fmt} formatting of `bt2c::ByteDataLen` in bytes")
{
    CHECK(fmt::format("{:B}", 0_bytes) == "0B");
    CHECK(fmt::format("{:B}", 193'932_bytes) == "193932B");
    CHECK(fmt::format("{:B}", 1_KiBytes) == "1024B");
}

TEST_CASE("{fmt} human-readable formatting of an exact `bt2c::ByteDataLen`")
{
    CHECK(fmt::format("{:h}", 0_bytes) == "0B");
    CHECK(fmt::format("{:h}", 937_bytes) == "937B");
    CHECK(fmt::format("{:h}", 1023_bytes) == "1023B");
    CHECK(fmt::format("{:h}", 1_KiBytes) == "1KiB");
    CHECK(fmt::format("{:h}", 78_KiBytes) == "78KiB");
    CHECK(fmt::format("{:h}", 44_MiBytes) == "44MiB");
    CHECK(fmt::format("{:h}", 133_GiBytes) == "133GiB");
    CHECK(fmt::format("{:h}", 1024_GiBytes) == "1TiB");
    CHECK(fmt::format("{:h}", bt2c::ByteDataLen::fromBytes(1ULL << 60)) == "1EiB");
}

TEST_CASE("{fmt} human-readable formatting of an inexact `bt2c::ByteDataLen`")
{
    CHECK(fmt::format("{:h}", 133_GiBytes + 409_MiBytes) == "~133.4GiB");
    CHECK(fmt::format("{:h}", 78_KiBytes + 133_bytes) == "~78.1KiB");
    CHECK(fmt::format("{:h}", 3_MiBytes + 17_bytes) == "~3.0MiB");
    CHECK(fmt::format("{:h}", 133_GiBytes + 1_bytes) == "~133.0GiB");
    CHECK(fmt::format("{:h}", bt2c::ByteDataLen::fromBytes(~0ULL)) == "~16.0EiB");
}

TEST_CASE("{fmt} human-readable formatting of a `bt2c::ByteDataLen` near a unit boundary")
{
    CHECK(fmt::format("{:h}", 1_GiBytes - 1_bytes) == "~1.0GiB");
    CHECK(fmt::format("{:h}", 1_KiBytes - 1_bytes) == "1023B");
}

TEST_CASE("{fmt} formatting of `bt2c::ByteDataLen` without a format specifier")
{
    CHECK(fmt::format("{}", 0_bytes) == "0B");
    CHECK(fmt::format("{}", 193'932_bytes) == "193932B");
}

TEST_CASE("{fmt} formatting of `bt2c::ByteDataLen` in bits")
{
    CHECK(fmt::format("{:b}", 0_bytes) == "0b");
    CHECK(fmt::format("{:b}", 1_bytes) == "8b");
    CHECK(fmt::format("{:b}", 2_bytes) == "16b");
    CHECK(fmt::format("{:b}", 9_bytes) == "72b");
    CHECK(fmt::format("{:b}", 19_bytes) == "152b");
    CHECK(fmt::format("{:b}", 193'932_bytes) == "1551456b");
    CHECK(fmt::format("{:b}", 1'234'567'890_bytes) == "9876543120b");
}

TEST_CASE("{fmt} formatting of `bt2c::ByteDataLen` in bits doesn't overflow")
{
    /* 2^61 - 1 bytes: 2^64 - 8 bits, the largest which fits */
    CHECK(fmt::format("{:b}", bt2c::ByteDataLen::fromBytes((1ULL << 61) - 1)) ==
          "18446744073709551608b");

    /* 2^61 bytes: 2^64 bits */
    CHECK(fmt::format("{:b}", bt2c::ByteDataLen::fromBytes(1ULL << 61)) == "18446744073709551616b");

    /* (2^64 - 1) * 8 bits */
    CHECK(fmt::format("{:b}", bt2c::ByteDataLen::fromBytes(~0ULL)) == "147573952589676412920b");
}

TEST_CASE("{fmt} formatting of `bt2c::ByteDataLen` with an invalid format specifier")
{
    CHECK_THROWS_AS(fmt::format(fmt::runtime("{:x}"), 1_bytes), fmt::format_error);
    CHECK_THROWS_AS(fmt::format(fmt::runtime("{:bb}"), 1_bytes), fmt::format_error);
}
