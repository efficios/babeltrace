/*
 * Copyright (c) 2026 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_STRIP_HPP
#define BABELTRACE_CPP_COMMON_BT2C_STRIP_HPP

#include <cctype>
#include <cstddef>
#include <string_view>

namespace bt2c {

/*
 * Returns `str` without any leading or trailing whitespace character.
 *
 * A whitespace character is one for which std::isspace() returns a
 * non-zero value.
 */
inline std::string_view strip(const std::string_view str) noexcept
{
    std::size_t begin = 0;
    std::size_t end = str.size();

    while (begin < end && std::isspace(static_cast<unsigned char>(str[begin]))) {
        ++begin;
    }

    while (end > begin && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }

    return str.substr(begin, end - begin);
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_STRIP_HPP */
