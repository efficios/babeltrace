/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <cstdint>
#include <limits>

#include "cpp-common/bt2c/clk-math.hpp"
#include "cpp-common/bt2c/exc.hpp"

#include "catch2/catch_test_macros.hpp"

namespace {

constexpr auto s64Min = std::numeric_limits<std::int64_t>::min();
constexpr auto s64Max = std::numeric_limits<std::int64_t>::max();
constexpr auto u64Max = std::numeric_limits<std::uint64_t>::max();

void checkClkOffset(const bt2c::ClkOffset& offset, const std::int64_t secs,
                    const std::uint64_t cycles)
{
    CHECK(offset.secs == secs);
    CHECK(offset.cycles == cycles);
}

} /* namespace */

TEST_CASE("bt2c::clkFreqIsValid() rejects 0")
{
    CHECK_FALSE(bt2c::clkFreqIsValid(0));
}

TEST_CASE("bt2c::clkFreqIsValid() accepts the smallest valid frequency")
{
    CHECK(bt2c::clkFreqIsValid(1));
}

TEST_CASE("bt2c::clkFreqIsValid() accepts a typical frequency")
{
    CHECK(bt2c::clkFreqIsValid(1'000'000'000));
}

TEST_CASE("bt2c::clkFreqIsValid() accepts the largest valid frequency")
{
    CHECK(bt2c::clkFreqIsValid(std::numeric_limits<std::uint64_t>::max() - 1));
}

TEST_CASE("bt2c::clkFreqIsValid() rejects `UINT64_MAX`")
{
    CHECK_FALSE(bt2c::clkFreqIsValid(std::numeric_limits<std::uint64_t>::max()));
}

TEST_CASE("bt2c::clkCyclesFromNs() with 0 ns is 0")
{
    CHECK(bt2c::clkCyclesFromNs(1'000'000'000, 0) == 0);
    CHECK(bt2c::clkCyclesFromNs(2'000'000'000, 0) == 0);
    CHECK(bt2c::clkCyclesFromNs(1, 0) == 0);
}

TEST_CASE("bt2c::clkCyclesFromNs() at 1 GHz returns the number of nanoseconds")
{
    CHECK(bt2c::clkCyclesFromNs(1'000'000'000, 12'345) == 12'345);
    CHECK(bt2c::clkCyclesFromNs(1'000'000'000, 999'999'999) == 999'999'999);
}

TEST_CASE("bt2c::clkCyclesFromNs() at 1 GHz is exact beyond `double` precision")
{
    /*
     * The 1 GHz fast path avoids floating-point arithmetic, therefore a
     * value which isn't exactly representable as a `double`
     * is preserved.
     */
    CHECK(bt2c::clkCyclesFromNs(1'000'000'000, 18'000'000'000'000'000'000ULL) ==
          18'000'000'000'000'000'000ULL);
}

TEST_CASE("bt2c::clkCyclesFromNs() above 1 GHz")
{
    CHECK(bt2c::clkCyclesFromNs(2'000'000'000, 1) == 2);
    CHECK(bt2c::clkCyclesFromNs(2'000'000'000, 500) == 1'000);
}

TEST_CASE("bt2c::clkCyclesFromNs() below 1 GHz")
{
    CHECK(bt2c::clkCyclesFromNs(1'000, 1'000'000) == 1);
    CHECK(bt2c::clkCyclesFromNs(1, 1'000'000'000) == 1);
    CHECK(bt2c::clkCyclesFromNs(1, 3'000'000'000) == 3);
}

TEST_CASE("bt2c::clkCyclesFromNs() truncates a fractional cycle count")
{
    /* 0.5 cycle */
    CHECK(bt2c::clkCyclesFromNs(1'000, 500'000) == 0);

    /* 1.5 cycles */
    CHECK(bt2c::clkCyclesFromNs(1'000, 1'500'000) == 1);

    /* 2.5 cycles */
    CHECK(bt2c::clkCyclesFromNs(1, 2'500'000'000) == 2);

    /* Less than one cycle */
    CHECK(bt2c::clkCyclesFromNs(1, 999'999'999) == 0);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() with 0 ns")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 5, 0), 5, 0);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() with sub-second ns keeps the seconds")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 5, 250), 5, 250);
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 0, 999'999'999), 0, 999'999'999);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() carries exactly one second")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 0, 1'000'000'000), 1, 0);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() carries several whole seconds")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 3, 2'500'000'000), 5, 500'000'000);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() borrows one second from a negative ns")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 5, -250), 4, 999'999'750);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() borrows exactly one second")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 5, -1'000'000'000), 4, 0);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() borrows several whole seconds")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 5, -2'500'000'000), 2, 500'000'000);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() with negative seconds")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, -5, 250), -5, 250);
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, -5, -250), -6, 999'999'750);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() converts the ns remainder to cycles at the frequency")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(2'000'000'000, 0, 250), 0, 500);
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000, 0, 500'000'000), 0, 500);
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000, 0, 1'500'000'000), 1, 500);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() reaches the extreme seconds")
{
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, s64Max, 999'999'999), s64Max,
                   999'999'999);
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, s64Min + 1, -1), s64Min, 999'999'999);
    checkClkOffset(bt2c::clkOffsetFromSecNs(1'000'000'000, 0, s64Min), -9'223'372'037, 145'224'192);
}

TEST_CASE("bt2c::clkOffsetFromSecNs() fails when the seconds don't fit")
{
    CHECK_THROWS_AS(bt2c::clkOffsetFromSecNs(1'000'000'000, s64Max, 1'000'000'000),
                    bt2c::OverflowError);
    CHECK_THROWS_AS(bt2c::clkOffsetFromSecNs(1'000'000'000, s64Min, -1), bt2c::OverflowError);
    CHECK_THROWS_AS(bt2c::clkOffsetFromSecNs(1'000'000'000, s64Min, s64Min), bt2c::OverflowError);
}

TEST_CASE("bt2c::normalizeClkOffset() leaves a sub-frequency cycle count untouched")
{
    checkClkOffset(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {5, 999}), 5, 999);
    checkClkOffset(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {5, 0}), 5, 0);
}

TEST_CASE("bt2c::normalizeClkOffset() carries exactly one second")
{
    checkClkOffset(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {5, 1'000}), 6, 0);
}

TEST_CASE("bt2c::normalizeClkOffset() carries several whole seconds")
{
    checkClkOffset(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {5, 2'500}), 7, 500);
    checkClkOffset(bt2c::normalizeClkOffset(1'000'000'000, bt2c::ClkOffset {0, 3'500'000'000}), 3,
                   500'000'000);
}

TEST_CASE("bt2c::normalizeClkOffset() with negative seconds")
{
    checkClkOffset(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {-5, 2'500}), -3, 500);
}

TEST_CASE("bt2c::normalizeClkOffset() at 1 Hz turns every cycle into a second")
{
    checkClkOffset(bt2c::normalizeClkOffset(1, bt2c::ClkOffset {0, 5}), 5, 0);
    checkClkOffset(bt2c::normalizeClkOffset(1, bt2c::ClkOffset {10, 0}), 10, 0);
}

TEST_CASE("bt2c::normalizeClkOffset() reaches the extreme seconds")
{
    checkClkOffset(bt2c::normalizeClkOffset(1, bt2c::ClkOffset {0, s64Max}), s64Max, 0);
    checkClkOffset(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {s64Max - 1, 1'999}), s64Max,
                   999);
    checkClkOffset(bt2c::normalizeClkOffset(2, bt2c::ClkOffset {s64Min, u64Max}), -1, 1);
}

TEST_CASE("bt2c::normalizeClkOffset() fails when the seconds don't fit")
{
    CHECK_THROWS_AS(bt2c::normalizeClkOffset(1'000, bt2c::ClkOffset {s64Max, 1'000}),
                    bt2c::OverflowError);
    CHECK_THROWS_AS(bt2c::normalizeClkOffset(1, bt2c::ClkOffset {s64Max, 1}), bt2c::OverflowError);
}

TEST_CASE(
    "bt2c::normalizeClkOffset() fails when the whole seconds of the cycles don't fit `std::int64_t`")
{
    CHECK_THROWS_AS(bt2c::normalizeClkOffset(1, bt2c::ClkOffset {s64Min, u64Max}),
                    bt2c::OverflowError);
}
