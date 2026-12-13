/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_SAFE_OPS_HPP
#define BABELTRACE_CPP_COMMON_BT2C_SAFE_OPS_HPP

/*
 * SAFE OPERATION TEMPLATE FUNCTIONS
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * This file offers two variants of each operation on integers:
 *
 * safeMul(), safeAdd(), and safeSub():
 *     Returns the result, or no value if the operation overflows,
 *     for example:
 *
 *         if (const auto sum = bt2c::safeAdd(a, b)) {
 *             // Use `*sum`
 *         } else {
 *             // `a` + `b` overflows
 *         }
 *
 * safeMulDbg(), safeAddDbg(), and safeSubDbg():
 *     Asserts that the operation doesn't overflow using
 *     BT_ASSERT_DBG(), and then returns the result.
 *
 *     Unless you configured the project with `BABELTRACE_DEBUG_MODE=1`,
 *     those functions only perform the operation: use them in fast or
 *     frequent code paths where an overflow is a programming error.
 *
 * The multiplication functions only accept unsigned integers, whereas
 * the addition and subtraction functions accept both signed and
 * unsigned integers.
 */

#include <limits>
#include <optional>
#include <type_traits>

#include "common/assert.h"

namespace bt2c {

/*
 * Returns `a` × `b`, or no value if it overflows.
 */
template <typename T>
constexpr std::optional<T> safeMul(const T a, const T b) noexcept
{
    static_assert(std::is_unsigned_v<T>, "`T` is an unsigned type.");

    if (a != 0 && b != 0 && a > std::numeric_limits<T>::max() / b) {
        return std::nullopt;
    }

    return static_cast<T>(a * b);
}

/*
 * Asserts that `a` × `b` doesn't overflow using BT_ASSERT_DBG(), and
 * then returns `a` × `b`.
 */
template <typename T>
T safeMulDbg(const T a, const T b) noexcept
{
    BT_ASSERT_DBG(safeMul(a, b));
    return static_cast<T>(a * b);
}

/*
 * Returns `a` + `b`, or no value if it overflows.
 */
template <typename T>
constexpr std::optional<T> safeAdd(const T a, const T b) noexcept
{
    static_assert(std::is_integral_v<T>, "`T` is an integral type.");

    if constexpr (std::is_signed_v<T>) {
        if ((b > 0 && a > std::numeric_limits<T>::max() - b) ||
            (b < 0 && a < std::numeric_limits<T>::min() - b)) {
            return std::nullopt;
        }
    } else {
        if (a > std::numeric_limits<T>::max() - b) {
            return std::nullopt;
        }
    }

    return static_cast<T>(a + b);
}

/*
 * Asserts that `a` + `b` doesn't overflow using BT_ASSERT_DBG(), and
 * then returns `a` + `b`.
 */
template <typename T>
T safeAddDbg(const T a, const T b) noexcept
{
    BT_ASSERT_DBG(safeAdd(a, b));
    return static_cast<T>(a + b);
}

/*
 * Returns `a` − `b` (`a` is the minuend and `b` is the subtrahend),
 * or no value if it overflows (with an unsigned type, `b` is greater
 * than `a`).
 */
template <typename T>
constexpr std::optional<T> safeSub(const T a, const T b) noexcept
{
    static_assert(std::is_integral_v<T>, "`T` is an integral type.");

    if constexpr (std::is_signed_v<T>) {
        if ((b < 0 && a > std::numeric_limits<T>::max() + b) ||
            (b > 0 && a < std::numeric_limits<T>::min() + b)) {
            return std::nullopt;
        }
    } else {
        if (a < b) {
            return std::nullopt;
        }
    }

    return static_cast<T>(a - b);
}

/*
 * Asserts that `a` − `b` (`a` is the minuend and `b` is the subtrahend)
 * doesn't overflow using BT_ASSERT_DBG(), and then returns `a` − `b`.
 *
 * With an unsigned type, `b` must not be greater than `a`.
 */
template <typename T>
T safeSubDbg(const T a, const T b) noexcept
{
    BT_ASSERT_DBG(safeSub(a, b));
    return static_cast<T>(a - b);
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_SAFE_OPS_HPP */
