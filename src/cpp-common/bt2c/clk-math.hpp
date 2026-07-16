/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_CLK_MATH_HPP
#define BABELTRACE_CPP_COMMON_BT2C_CLK_MATH_HPP

/*!
@file

@brief
    Clock frequency and offset math functions and related structure.

@ingroup common-cpp-bt2c

@code{.cpp}
#include "cpp-common/bt2c/clk-math.hpp"
@endcode

This file offers the bt2c::ClkOffset structure as well as free functions
which operate on a clock frequency (Hz): clkFreqIsValid() to validate
one, clkCyclesFromNs() to convert a number of nanoseconds to a number of
cycles, and clkOffsetFromSecNs() and normalizeClkOffset() to build a
normalized clock offset from origin.
*/

#include <cstdint>

namespace bt2c {

/*!
@brief
    Clock offset from origin (seconds and cycles).

@ingroup common-cpp-bt2c
*/
struct ClkOffset final
{
    /* Offset (seconds) from origin */
    std::int64_t secs = 0;

    /* Offset (cycles) from origin, in addition to `secs` above */
    std::uint64_t cycles = 0;
};

/*!
@brief
    Returns whether or not \bt_p{freqHz} is a valid clock frequency
    (Hz), that is, greater than 0 and less than `UINT64_MAX`.

@ingroup common-cpp-bt2c

Those are the bounds which <code>bt_clock_class_set_frequency()</code>
accepts.
*/
bool clkFreqIsValid(std::uint64_t freqHz) noexcept;

/*!
@brief
    Returns the number of cycles, at the frequency
    \bt_p{freqHz}&nbsp;Hz, which correspond to \bt_p{ns}&nbsp;ns.

@ingroup common-cpp-bt2c

@pre
    clkFreqIsValid() with \bt_p{freqHz} returns \c true.
*/
std::uint64_t clkCyclesFromNs(std::uint64_t freqHz, std::uint64_t ns) noexcept;

/*!
@brief
    Converts the offset from origin \bt_p{secs} plus \bt_p{ns} to a
    clock offset (seconds and cycles) at the frequency
    \bt_p{freqHz}&nbsp;Hz.

@ingroup common-cpp-bt2c

\bt_p{ns} may be negative or greater than or equal to one second: the
returned offset carries as many whole seconds as possible out of it, so
that its cycle part is less than&nbsp;\bt_p{freqHz}.

@pre
    clkFreqIsValid() with \bt_p{freqHz} returns true.

@throws bt2c::OverflowError
    The seconds part of the returned offset doesn't fit
    <code>std::int64_t</code>.
*/
ClkOffset clkOffsetFromSecNs(std::uint64_t freqHz, std::int64_t secs, std::int64_t ns);

/*!
@brief
    Normalizes the offset from origin \bt_p{offset} so that the cycle
    part of the returned offset is less than the frequency
    \bt_p{freqHz}&nbsp;Hz, carrying whole seconds out of the cycle part
    of \bt_p{offset} as needed.

@ingroup common-cpp-bt2c

@pre
    clkFreqIsValid() with \bt_p{freqHz} returns true.

@throws bt2c::OverflowError
    The number of whole seconds in the cycle part of \bt_p{offset}, or
    the seconds part of the returned offset, doesn't fit
    <code>std::int64_t</code>.
*/
ClkOffset normalizeClkOffset(std::uint64_t freqHz, ClkOffset offset);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_CLK_MATH_HPP */
