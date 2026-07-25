/*
 * Copyright (c) 2024 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_FMT_WISE_ENUM_HPP
#define BABELTRACE_CPP_COMMON_BT2C_FMT_WISE_ENUM_HPP

#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "enable-if-is-wise-enum.hpp"

namespace bt2c {

template <typename T>
EnableIfIsWiseEnum<T> format_as(const T val) noexcept
{
    return wise_enum::to_string<T>(val);
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_FMT_WISE_ENUM_HPP */
