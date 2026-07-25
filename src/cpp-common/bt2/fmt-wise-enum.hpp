/*
 * Copyright (c) 2024 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_FMT_WISE_ENUM_HPP
#define BABELTRACE_CPP_COMMON_BT2_FMT_WISE_ENUM_HPP

#include "cpp-common/bt2c/enable-if-is-wise-enum.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

namespace bt2 {

template <typename T>
bt2c::EnableIfIsWiseEnum<T> format_as(const T val) noexcept
{
    return wise_enum::to_string<T>(val);
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_FMT_WISE_ENUM_HPP */
