/*
 * Copyright (c) 2024 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_ENABLE_IF_IS_WISE_ENUM_HPP
#define BABELTRACE_CPP_COMMON_BT2C_ENABLE_IF_IS_WISE_ENUM_HPP

#include <type_traits>

#include "cpp-common/vendor/wise-enum/wise_enum.h"

namespace bt2c {

/*!
@brief
    Alias of <code>wise_enum::string_type</code> if \bt_p{T} is a
    wise_enum enumeration type, or substitution failure otherwise.

Use this to constrain, through SFINAE, a function template to wise_enum
enumeration types, for example a <code>format_as()</code> overload.

@tparam T
    Type of which to check whether or not it's a wise_enum
    enumeration type.
*/
template <typename T>
using EnableIfIsWiseEnum = std::enable_if_t<wise_enum::is_wise_enum_v<T>, wise_enum::string_type>;

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_ENABLE_IF_IS_WISE_ENUM_HPP */
