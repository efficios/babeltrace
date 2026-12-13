/*
 * Copyright (c) 2016-2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_TEXT_LOC_STR_HPP
#define BABELTRACE_CPP_COMMON_BT2C_TEXT_LOC_STR_HPP

#include <string>

#include "text-loc.hpp"

namespace bt2c {

/*
 * Text location string format.
 *
 * To be used with textLocStr().
 */
enum class TextLocStrFmt
{
    /* Show offset only */
    Offset,

    /* Show line/column numbers and offset */
    LineColNosAndOffset,

    /* Show line/column numbers only */
    LineColNos,
};

/*
 * Returns the string of the text location `loc`, honouring the
 * format `fmt`.
 */
std::string textLocStr(const TextLoc& loc, TextLocStrFmt fmt);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_TEXT_LOC_STR_HPP */
