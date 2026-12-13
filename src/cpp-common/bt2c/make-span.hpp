/*
 * Copyright (c) 2024 EfficiOS Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_MAKE_SPAN_HPP
#define BABELTRACE_CPP_COMMON_BT2C_MAKE_SPAN_HPP

#include "cpp-common/bt2s/span.hpp"

namespace bt2c {

/*
 * Builds a span from `ptr` and `count` (utility to help with type
 * deduction in C++11).
 *
 * This helper exists because C++11 doesn't have class template argument
 * deduction [1], therefore building a `bt2s::span` from constructor
 * needs an explicit template argument:
 *
 *     // Without makeSpan()
 *     const bt2s::span<int> mySpan {ptr, 32};
 *
 *     // With makeSpan()
 *     const auto mySpace = bt2c::makeSpan(ptr, 32);
 *
 * See the corresponding `bt2s::span` constructor for the meaning of
 * `ptr` and `count`.
 *
 * See also makeSpan(T *, T *).
 *
 * [1]: https://en.cppreference.com/w/cpp/language/class_template_argument_deduction
 */
template <class T>
inline constexpr bt2s::span<T> makeSpan(T * const ptr, const size_t count) noexcept
{
    return nonstd::make_span(ptr, count);
}

/*
 * Builds a span from `first` and `last` (utility to help with type
 * deduction in C++11).
 *
 * This helper exists because C++11 doesn't have class template argument
 * deduction [1], therefore building a `bt2s::span` from constructor
 * needs an explicit template argument:
 *
 *     // Without makeSpan()
 *     const bt2s::span<int> mySpan {begin, end};
 *
 *     // With makeSpan()
 *     const auto mySpace = bt2c::makeSpan(begin, end);
 *
 * See the corresponding `bt2s::span` constructor for the meaning of
 * `first` and `last`.
 *
 * See also makeSpan(T *, size_t).
 *
 * [1]: https://en.cppreference.com/w/cpp/language/class_template_argument_deduction
 */
template <class T>
inline constexpr bt2s::span<T> makeSpan(T *first, T *last) noexcept
{
    return nonstd::make_span(first, last);
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_MAKE_SPAN_HPP */
