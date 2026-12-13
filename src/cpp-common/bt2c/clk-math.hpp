/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_CLK_MATH_HPP
#define BABELTRACE_CPP_COMMON_BT2C_CLK_MATH_HPP

/*
 * CLOCK FREQUENCY AND OFFSET MATH FUNCTIONS AND RELATED STRUCTURE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * This file offers the `bt2c::ClkOffset` structure as well as
 * free functions which operate on a clock frequency (Hz), namely
 * clkFreqIsValid() to validate one, clkCyclesFromNs() to convert a
 * number of nanoseconds to a number of cycles, and clkOffsetFromSecNs()
 * and normalizeClkOffset() to build a normalized clock offset
 * from origin.
 */

#include <cstdint>

namespace bt2c {

/*
 * Clock offset from origin (seconds and cycles).
 */
struct ClkOffset final
{
    /* Offset (seconds) from origin */
    std::int64_t secs = 0;

    /* Offset (cycles) from origin, in addition to `secs` above */
    std::uint64_t cycles = 0;
};

/*
 * Returns whether or not `freqHz` is a valid clock frequency (Hz), that
 * is, greater than 0 and less than `UINT64_MAX`.
 *
 * Those are the bounds which bt_clock_class_set_frequency() accepts.
 */
bool clkFreqIsValid(std::uint64_t freqHz) noexcept;

/*
 * Returns the number of cycles, at the frequency `freqHz` Hz, which
 * correspond to `ns` ns.
 *
 * clkFreqIsValid() with `freqHz` must return true.
 */
std::uint64_t clkCyclesFromNs(std::uint64_t freqHz, std::uint64_t ns) noexcept;

/*
 * Converts the offset from origin `secs` plus `ns` to a clock offset
 * (seconds and cycles) at the frequency `freqHz` Hz.
 *
 * `ns` may be negative or greater than or equal to one second: the
 * returned offset carries as many whole seconds as possible out of it,
 * so that its cycle part is less than `freqHz`.
 *
 * clkFreqIsValid() with `freqHz` must return true.
 *
 * Throws `bt2c::OverflowError` if the seconds part of the returned
 * offset doesn't fit `std::int64_t`.
 */
ClkOffset clkOffsetFromSecNs(std::uint64_t freqHz, std::int64_t secs, std::int64_t ns);

/*
 * Normalizes the offset from origin `offset` so that the cycle part of
 * the returned offset is less than the frequency `freqHz` Hz, carrying
 * whole seconds out of the cycle part of `offset` as needed.
 *
 * clkFreqIsValid() with `freqHz` must return true.
 *
 * Throws `bt2c::OverflowError` if the number of whole seconds in the
 * cycle part of `offset`, or the seconds part of the returned offset,
 * doesn't fit `std::int64_t`.
 */
ClkOffset normalizeClkOffset(std::uint64_t freqHz, ClkOffset offset);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_CLK_MATH_HPP */
