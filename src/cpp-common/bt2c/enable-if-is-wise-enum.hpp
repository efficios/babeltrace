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

/*
 * Alias of `wise_enum::string_type` if `T` is a wise_enum enumeration
 * type, or substitution failure otherwise.
 *
 * Use this to constrain, through SFINAE, a function template to
 * wise_enum enumeration types, for example a format_as() overload.
 */
template <typename T>
using EnableIfIsWiseEnum = std::enable_if_t<wise_enum::is_wise_enum_v<T>, wise_enum::string_type>;

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_ENABLE_IF_IS_WISE_ENUM_HPP */
