/*
 * Copyright (c) 2016-2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_TEXT_LOC_HPP
#define BABELTRACE_CPP_COMMON_BT2C_TEXT_LOC_HPP

namespace bt2c {

/*
 * Text location.
 *
 * A text location is a tuple of offset (bytes), line number, and column
 * number within some text.
 *
 * Format a text location with textLocStr().
 */
class TextLoc final
{
public:
    /*
     * Builds a text location which targets offset `offset` bytes,
     * zero-based line number `lineNo`, and zero-based column number
     * `colNo` (bytes).
     */
    explicit TextLoc(unsigned long long offset = 0, unsigned long long lineNo = 0,
                     unsigned long long colNo = 0) noexcept;

    /*
     * Offset (bytes).
     */
    unsigned long long offset() const noexcept
    {
        return _mOffset;
    }

    /*
     * Zero-based line number.
     */
    unsigned long long lineNo() const noexcept
    {
        return _mLineNo;
    }

    /*
     * Zero-based column number.
     */
    unsigned long long colNo() const noexcept
    {
        return _mColNo;
    }

    /*
     * One-based line number.
     */
    unsigned long long naturalLineNo() const noexcept
    {
        return _mLineNo + 1;
    }

    /*
     * One-based column number.
     */
    unsigned long long naturalColNo() const noexcept
    {
        return _mColNo + 1;
    }

private:
    unsigned long long _mOffset = 0;
    unsigned long long _mLineNo = 0;
    unsigned long long _mColNo = 0;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_TEXT_LOC_HPP */
