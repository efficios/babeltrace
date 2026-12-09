/*
 * Copyright (c) 2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_INTEGER_RANGE_HPP
#define BABELTRACE_CPP_COMMON_BT2_INTEGER_RANGE_HPP

#include <cstdint>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "borrowed-object.hpp"

namespace bt2 {

/*
 * Wraps an integer range (unsigned or signed).
 *
 * Template for:
 *
 * • `ConstUnsignedIntegerRange`
 * • `ConstSignedIntegerRange`
 */
template <typename LibObjT>
class ConstIntegerRange final : public BorrowedObject<LibObjT>
{
private:
    static constexpr auto _isUnsigned = std::is_same_v<LibObjT, const bt_integer_range_unsigned>;

public:
    using Value = std::conditional_t<_isUnsigned, std::uint64_t, std::int64_t>;

public:
    explicit ConstIntegerRange(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    bool operator==(const ConstIntegerRange& other) const noexcept
    {
        if constexpr (_isUnsigned) {
            return static_cast<bool>(
                bt_integer_range_unsigned_is_equal(this->libObjPtr(), other.libObjPtr()));
        } else {
            return static_cast<bool>(
                bt_integer_range_signed_is_equal(this->libObjPtr(), other.libObjPtr()));
        }
    }

    bool operator!=(const ConstIntegerRange& other) const noexcept
    {
        return !(*this == other);
    }

    Value lower() const noexcept
    {
        if constexpr (_isUnsigned) {
            return bt_integer_range_unsigned_get_lower(this->libObjPtr());
        } else {
            return bt_integer_range_signed_get_lower(this->libObjPtr());
        }
    }

    Value upper() const noexcept
    {
        if constexpr (_isUnsigned) {
            return bt_integer_range_unsigned_get_upper(this->libObjPtr());
        } else {
            return bt_integer_range_signed_get_upper(this->libObjPtr());
        }
    }
};

using ConstUnsignedIntegerRange = ConstIntegerRange<const bt_integer_range_unsigned>;
using ConstSignedIntegerRange = ConstIntegerRange<const bt_integer_range_signed>;

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_INTEGER_RANGE_HPP */
