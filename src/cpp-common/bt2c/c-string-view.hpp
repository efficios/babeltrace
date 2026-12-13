/*
 * Copyright (c) 2023 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_C_STRING_VIEW_HPP
#define BABELTRACE_CPP_COMMON_BT2C_C_STRING_VIEW_HPP

/*
 * C STRING VIEW CLASS AND RELATED FUNCTIONS
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * This file mainly offers the `bt2c::CStringView` class as well as
 * related functions like bt2c::format_as() and equalOrBothNull().
 */

#include <cstddef>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>

#include <fmt/format.h> /* IWYU pragma: keep */

#include "common/assert.h"

#include "type-traits.hpp"

namespace bt2c {

/*
 * C string view.
 *
 * A C string view is a view of a constant null-terminated C string.
 *
 * This is similar to `std::string_view`, but since we know it's
 * null-terminated, len() and end() compute the string length on demand.
 *
 * A C string view is a zero-cost way to receive and return a
 * C string while having access to common string methods as well as
 * implicit conversion to and from `const char *`, `std::string`,
 * and `std::string_view`.
 *
 * Like `const char *`, a C string view may be empty
 * (contain `nullptr`).
 *
 * A `CStringView` instance is lightweight: it only contains a pointer.
 * Pass and return by copy.
 */
class CStringView final
{
public:
    /*
     * Builds an empty view (data() returns `nullptr`).
     */
    constexpr CStringView() noexcept = default;

    /*
     * Builds a view of the C string `str`, which can be `nullptr`.
     *
     * Intentionally not explicit.
     */
    constexpr CStringView(const char * const str) noexcept
        : _mStr {str}
    {
    }

    /*
     * Builds a view of the C string of `str`.
     *
     * Intentionally not explicit.
     *
     * The created C string view is valid as long as `str`
     * isn't modified.
     */
    CStringView(const std::string& str) noexcept
        : _mStr {str.c_str()}
    {
    }

    /*
     * Builds a view of the C string of `*str`, or of `nullptr` if `str`
     * doesn't have a value.
     *
     * Intentionally not explicit.
     *
     * The created C string view is valid as long as `*str`
     * isn't modified.
     */
    CStringView(const std::optional<std::string>& str) noexcept
        : _mStr {str ? str->c_str() : nullptr}
    {
    }

    /*
     * Views the C string `str`, which can be `nullptr`, and
     * returns `*this`.
     */
    CStringView& operator=(const char * const str) noexcept
    {
        _mStr = str;
        return *this;
    }

    /*
     * Viewed null-terminated C string, or `nullptr` if none.
     */
    const char *data() const noexcept
    {
        return _mStr;
    }

    /*
     * Alias of data().
     */
    operator const char *() const noexcept
    {
        return this->data();
    }

    /*
     * Alias of data().
     */
    const char *operator*() const noexcept
    {
        return this->data();
    }

    /*
     * Alias of data().
     *
     * data() must not return `nullptr`.
     */
    const char *begin() const noexcept
    {
        BT_ASSERT_DBG(_mStr);
        return this->data();
    }

    /*
     * Pointer to the null character of the viewed C string.
     *
     * data() must not return `nullptr`.
     */
    const char *end() const noexcept
    {
        BT_ASSERT_DBG(_mStr);
        return _mStr + this->len();
    }

    /*
     * Length of the viewed C string, excluding the null character.
     *
     * data() must not return `nullptr`.
     */
    std::size_t len() const noexcept
    {
        BT_ASSERT_DBG(_mStr);
        return std::strlen(_mStr);
    }

    /*
     * `std::string` instance containing a copy of the viewed C string.
     *
     * data() must not return `nullptr`.
     */
    std::string str() const
    {
        BT_ASSERT_DBG(_mStr);
        return std::string {_mStr};
    }

    /*
     * Alias of str().
     */
    operator std::string() const
    {
        return this->str();
    }

    /*
     * `std::string_view` instance viewing the contents, excluding the
     * null character, of the viewed C string.
     */
    std::string_view strView() const noexcept
    {
        if (_mStr) {
            return std::string_view {this->begin(), this->len()};
        } else {
            return {};
        }
    }

    /*
     * Alias of strView().
     */
    operator std::string_view() const noexcept
    {
        return this->strView();
    }

    /*
     * Character of the viewed C string at index `i`.
     *
     * Preconditions:
     *
     * • data() doesn't return `nullptr`.
     * • `i` < len().
     */
    char operator[](const std::size_t i) const noexcept
    {
        BT_ASSERT_DBG(_mStr);
        BT_ASSERT_DBG(i < this->len());
        return _mStr[i];
    }

    /*
     * Returns whether or not the viewed C string starts with the
     * substring `prefix`.
     *
     * Preconditions:
     *
     * • data() doesn't return `nullptr`.
     * • `prefix.data()` doesn't return `nullptr`.
     */
    bool startsWith(const CStringView prefix) const noexcept
    {
        BT_ASSERT_DBG(_mStr);
        BT_ASSERT_DBG(prefix);
        return std::strncmp(_mStr, prefix, prefix.len()) == 0;
    }

private:
    const char *_mStr = nullptr;
};

/*
 * {fmt} formatter for `CStringView` (handles `nullptr`).
 */
inline const char *format_as(const CStringView& str)
{
    return str ? *str : "(null)";
}

namespace internal {

template <typename StrT>
const char *asConstCharPtr(StrT&& val) noexcept
{
    return val.data();
}

inline const char *asConstCharPtr(const char * const val) noexcept
{
    return val;
}

template <typename StrT>
using ComparableWithCStringView =
    IsOneOf<std::decay_t<StrT>, CStringView, std::string, const char *>;

template <typename StrT>
inline constexpr bool ComparableWithCStringViewV =
    IsOneOfV<std::decay_t<StrT>, CStringView, std::string, const char *>;

} /* namespace internal */

/*
 * Returns whether or not `lhs` is equal to `rhs`.
 *
 * `LhsT` and `RhsT` may be any of:
 *
 * • `const char *`
 * • `std::string`
 * • `bt2c::CStringView`
 *
 * Preconditions:
 *
 * • If `LhsT` is `const char *` or `bt2c::CStringView`, then `lhs` does
 *   not contain `nullptr`.
 *
 * • If `RhsT` is `const char *` or `bt2c::CStringView`, then `rhs` does
 *   not contain `nullptr`.
 */
template <typename LhsT, typename RhsT,
          typename = std::enable_if_t<internal::ComparableWithCStringViewV<LhsT>>,
          typename = std::enable_if_t<internal::ComparableWithCStringViewV<RhsT>>>
bool operator==(LhsT&& lhs, RhsT&& rhs) noexcept
{
    const auto rawLhs = internal::asConstCharPtr(lhs);
    const auto rawRhs = internal::asConstCharPtr(rhs);

    BT_ASSERT_DBG(rawLhs);
    BT_ASSERT_DBG(rawRhs);
    return std::strcmp(rawLhs, rawRhs) == 0;
}

/*
 * Returns whether or not `lhs` is not equal to `rhs`.
 *
 * `LhsT` and `RhsT` may be any of:
 *
 * • `const char *`
 * • `std::string`
 * • `bt2c::CStringView`
 *
 * Preconditions:
 *
 * • If `LhsT` is `const char *` or `bt2c::CStringView`, then `lhs` does
 *   not contain `nullptr`.
 *
 * • If `RhsT` is `const char *` or `bt2c::CStringView`, then `rhs` does
 *   not contain `nullptr`.
 */
template <typename LhsT, typename RhsT,
          typename = std::enable_if_t<internal::ComparableWithCStringViewV<LhsT>>,
          typename = std::enable_if_t<internal::ComparableWithCStringViewV<RhsT>>>
bool operator!=(LhsT&& lhs, RhsT&& rhs) noexcept
{
    return !(std::forward<LhsT>(lhs) == std::forward<RhsT>(rhs));
}

} /* namespace bt2c */

/*
 * Appends `rhs` to `lhs`.
 *
 * `rhs.data()` must not return `nullptr`.
 */
inline void operator+=(std::string& lhs, bt2c::CStringView rhs)
{
    lhs += rhs.data();
}

/*
 * Returns whether or not the C string views `a` and `b` are equal or
 * both contain `nullptr`.
 *
 * In other words, returns true if either:
 *
 * • `a` and `b` are both non-`nullptr` and equal.
 * • `a` and `b` are both `nullptr`.
 */
inline bool equalOrBothNull(const bt2c::CStringView a, const bt2c::CStringView b)
{
    if (a && b) {
        return a == b;
    } else {
        return static_cast<bool>(a) == static_cast<bool>(b);
    }
}

#endif /* BABELTRACE_CPP_COMMON_BT2C_C_STRING_VIEW_HPP */
