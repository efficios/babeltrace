/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#include <cstdint>
#include <limits>

#include "common/assert.h"

#include "clk-math.hpp"
#include "safe-int.hpp"

namespace bt2c {
namespace {

constexpr std::int64_t nsPerS = 1'000'000'000;

} /* namespace */

bool clkFreqIsValid(const std::uint64_t freqHz) noexcept
{
    return freqHz > 0 && freqHz < std::numeric_limits<std::uint64_t>::max();
}

std::uint64_t clkCyclesFromNs(const std::uint64_t freqHz, const std::uint64_t ns) noexcept
{
    BT_ASSERT(clkFreqIsValid(freqHz));
    return freqHz == static_cast<std::uint64_t>(nsPerS) ?
               ns :
               static_cast<std::uint64_t>((static_cast<double>(ns) * static_cast<double>(freqHz)) /
                                          1e9);
}

ClkOffset clkOffsetFromSecNs(const std::uint64_t freqHz, const std::int64_t secs, std::int64_t ns)
{
    BT_ASSERT(clkFreqIsValid(freqHz));

    /*
     * Carry as many nanoseconds as possible over to seconds, so that
     * what's left is within [0, 1[ second and therefore becomes a cycle
     * count which is less than the frequency.
     */
    auto extraS = ns / nsPerS;

    ns %= nsPerS;

    if (ns < 0) {
        --extraS;
        ns += nsPerS;
    }

    BT_ASSERT(ns >= 0);
    BT_ASSERT(ns < nsPerS);
    return ClkOffset {(SafeS64 {secs} + extraS).val(),
                      clkCyclesFromNs(freqHz, static_cast<std::uint64_t>(ns))};
}

ClkOffset normalizeClkOffset(const std::uint64_t freqHz, const ClkOffset offset)
{
    BT_ASSERT(clkFreqIsValid(freqHz));
    return ClkOffset {(SafeS64 {offset.secs} + SafeS64 {offset.cycles / freqHz}).val(),
                      offset.cycles % freqHz};
}

} /* namespace bt2c */
