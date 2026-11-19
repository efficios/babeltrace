/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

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
}

TEST_CASE("bt2c::BitDataLen::fromBytes() sets the expected number of bits")
{
    CHECK(bt2c::BitDataLen::fromBytes(4).bits() == 32);
}

TEST_CASE("bt2c::BitDataLen::fromBytes() throws when the number of bits doesn't fit")
{
    CHECK_THROWS_WITH(bt2c::BitDataLen::fromBytes(1ULL << 61),
                      "`2305843009213693952 * 8` doesn't fit a 64-bit unsigned integer");
}

TEST_CASE("bt2c::BitDataLen::fromBytesDbg() sets the expected number of bits")
{
    CHECK(bt2c::BitDataLen::fromBytesDbg(4).bits() == 32);
}

TEST_CASE(
    "bt2c::BitDataLen operations which may overflow are only `noexcept` with the `Dbg` suffix")
{
    constexpr auto len = bt2c::BitDataLen::fromBits(8);

    STATIC_REQUIRE_FALSE(noexcept(bt2c::BitDataLen::fromBytes(1)));
    STATIC_REQUIRE_FALSE(noexcept(len + len));
    STATIC_REQUIRE_FALSE(noexcept(len - len));
    STATIC_REQUIRE(noexcept(bt2c::BitDataLen::fromBytesDbg(1)));
    STATIC_REQUIRE(noexcept(len.addDbg(len)));
    STATIC_REQUIRE(noexcept(len.subDbg(len)));
    STATIC_REQUIRE(noexcept(bt2c::BitDataLen::fromBits(1)));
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
    STATIC_REQUIRE((2_KiBytes + 8_bits - 2_bits).bits() == 2 * 1024 * 8 + 6);
    STATIC_REQUIRE((bt2c::BitDataLen::fromBytes(3) + bt2c::BitDataLen::fromBytes(3)).bits() == 48);
    STATIC_REQUIRE(bt2c::BitDataLen::fromBytesDbg(3).addDbg(5_bits).subDbg(1_bits).bits() == 28);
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

    len += bt2c::BitDataLen::fromBits(4);
    CHECK(len == bt2c::BitDataLen::fromBits(12));
}

TEST_CASE("bt2c::BitDataLen::operator-=() subtracts bits")
{
    auto len = bt2c::BitDataLen::fromBits(8);

    len -= bt2c::BitDataLen::fromBits(4);
    CHECK(len == bt2c::BitDataLen::fromBits(4));
}

TEST_CASE("operator+() returns the sum of two `bt2c::BitDataLen` instances")
{
    CHECK(bt2c::BitDataLen::fromBits(8) + bt2c::BitDataLen::fromBits(4) ==
          bt2c::BitDataLen::fromBits(12));
}

TEST_CASE("operator-() returns the difference of two `bt2c::BitDataLen` instances")
{
    CHECK(bt2c::BitDataLen::fromBits(8) - bt2c::BitDataLen::fromBits(4) ==
          bt2c::BitDataLen::fromBits(4));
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

TEST_CASE("`_bytes` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(10_bytes == bt2c::BitDataLen::fromBytes(10));
}

TEST_CASE("`_KiBytes` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(2_KiBytes == bt2c::BitDataLen::fromBytes(2 * 1024ULL));
}

TEST_CASE("`_MiBytes` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(2_MiBytes == bt2c::BitDataLen::fromBytes(2 * 1024ULL * 1024));
}

TEST_CASE("`_GiBytes` user-defined literal creates the expected `bt2c::BitDataLen`")
{
    CHECK(2_GiBytes == bt2c::BitDataLen::fromBytes(2 * 1024ULL * 1024 * 1024));
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` in bits")
{
    CHECK(fmt::format("{:b}", 0_bits) == "0b");
    CHECK(fmt::format("{:b}", 923_bits) == "923b");
    CHECK(fmt::format("{:b}", 283492_bits) == "283492b");
    CHECK(fmt::format("{:b}", 1_bytes) == "8b");
    CHECK(fmt::format("{:b}", 1234567890_bytes) == "9876543120b");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` in bytes")
{
    CHECK(fmt::format("{:B}", 0_bits) == "0B");
    CHECK(fmt::format("{:B}", 193932_bytes) == "193932B");
    CHECK(fmt::format("{:B}", 8_bits) == "1B");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` in bytes with extra bits")
{
    CHECK(fmt::format("{:B}", 3_bits) == "0B+3b");
    CHECK(fmt::format("{:B}", 193932_bytes + 5_bits) == "193932B+5b");
}

TEST_CASE("{fmt} human-readable formatting of an exact `bt2c::BitDataLen`")
{
    CHECK(fmt::format("{:h}", 0_bits) == "0B");
    CHECK(fmt::format("{:h}", 937_bytes) == "937B");
    CHECK(fmt::format("{:h}", 1023_bytes) == "1023B");
    CHECK(fmt::format("{:h}", 1_KiBytes) == "1KiB");
    CHECK(fmt::format("{:h}", 78_KiBytes) == "78KiB");
    CHECK(fmt::format("{:h}", 44_MiBytes) == "44MiB");
    CHECK(fmt::format("{:h}", 133_GiBytes) == "133GiB");
    CHECK(fmt::format("{:h}", 1024_GiBytes) == "1TiB");
}

TEST_CASE("{fmt} human-readable formatting of an inexact `bt2c::BitDataLen`")
{
    CHECK(fmt::format("{:h}", 133_GiBytes + 409_MiBytes) == "~133.4GiB");
    CHECK(fmt::format("{:h}", 78_KiBytes + 133_bytes) == "~78.1KiB");
    CHECK(fmt::format("{:h}", 3_MiBytes + 17_bytes) == "~3.0MiB");
    CHECK(fmt::format("{:h}", 937_bytes + 3_bits) == "~937.4B");
    CHECK(fmt::format("{:h}", 3_bits) == "~0.4B");
}

TEST_CASE(
    "{fmt} human-readable formatting of a `bt2c::BitDataLen` which is inexact by a single bit")
{
    CHECK(fmt::format("{:h}", 133_GiBytes + 1_bits) == "~133.0GiB");
    CHECK(fmt::format("{:h}", 44_MiBytes - 1_bits) == "~44.0MiB");
}

TEST_CASE("{fmt} human-readable formatting of a `bt2c::BitDataLen` near a unit boundary")
{
    CHECK(fmt::format("{:h}", 1_GiBytes - 1_bytes) == "~1.0GiB");
    CHECK(fmt::format("{:h}", 1_KiBytes - 1_bytes) == "1023B");
    CHECK(fmt::format("{:h}", 1_KiBytes - 1_bits) == "~1023.9B");
}

TEST_CASE("{fmt} formatting of `bt2c::BitDataLen` without a format specifier")
{
    CHECK(fmt::format("{}", 0_bits) == "0B");
    CHECK(fmt::format("{}", 193932_bytes) == "193932B");
    CHECK(fmt::format("{}", 1687_bytes + 5_bits) == "1687B+5b");
    CHECK(fmt::format("{}", 3_bits) == "0B+3b");
}
