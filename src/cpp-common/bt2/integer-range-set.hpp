/*
 * Copyright (c) 2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_INTEGER_RANGE_SET_HPP
#define BABELTRACE_CPP_COMMON_BT2_INTEGER_RANGE_SET_HPP

#include <cstdint>
#include <functional>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "exc.hpp"
#include "integer-range.hpp"
#include "internal/utils.hpp"
#include "shared-object.hpp"

namespace bt2 {

template <typename LibObjT>
class CommonIntegerRangeSet final : public BorrowedObject<LibObjT>
{
private:
    using typename BorrowedObject<LibObjT>::_ThisBorrowedObject;
    using _ConstLibObjT = std::add_const_t<LibObjT>;

    static constexpr auto _isUnsigned =
        std::is_same_v<_ConstLibObjT, const bt_integer_range_set_unsigned>;

    static constexpr auto _getRefFunc = [] {
        if constexpr (_isUnsigned) {
            return bt_integer_range_set_unsigned_get_ref;
        } else {
            return bt_integer_range_set_signed_get_ref;
        }
    }();

    static constexpr auto _putRefFunc = [] {
        if constexpr (_isUnsigned) {
            return bt_integer_range_set_unsigned_put_ref;
        } else {
            return bt_integer_range_set_signed_put_ref;
        }
    }();

public:
    using typename BorrowedObject<LibObjT>::LibObjPtr;

    using Shared = SharedObject<CommonIntegerRangeSet, LibObjT, _getRefFunc, _putRefFunc>;

    using Range =
        std::conditional_t<_isUnsigned, ConstUnsignedIntegerRange, ConstSignedIntegerRange>;

    using Value = typename Range::Value;
    using Iterator = BorrowedObjectIterator<CommonIntegerRangeSet>;

    explicit CommonIntegerRangeSet(const LibObjPtr libObjPtr) noexcept
        : _ThisBorrowedObject {libObjPtr}
    {
    }

    static Shared create()
    {
        const auto libObjPtr = std::invoke([] {
            if constexpr (_isUnsigned) {
                return bt_integer_range_set_unsigned_create();
            } else {
                return bt_integer_range_set_signed_create();
            }
        });

        internal::validateCreatedObjPtr(libObjPtr);
        return CommonIntegerRangeSet::Shared::createWithoutRef(libObjPtr);
    }

    template <typename OtherLibObjT>
    CommonIntegerRangeSet(const CommonIntegerRangeSet<OtherLibObjT> rangeSet) noexcept
        : _ThisBorrowedObject {rangeSet}
    {
    }

    template <typename OtherLibObjT>
    CommonIntegerRangeSet operator=(const CommonIntegerRangeSet<OtherLibObjT> rangeSet) noexcept
    {
        _ThisBorrowedObject::operator=(rangeSet);
        return *this;
    }

    _ConstLibObjT asConst() const noexcept
    {
        return _ConstLibObjT {*this};
    }

    template <typename OtherLibObjT>
    bool operator==(const CommonIntegerRangeSet<OtherLibObjT> other) const noexcept
    {
        if constexpr (_isUnsigned) {
            return static_cast<bool>(
                bt_integer_range_set_unsigned_is_equal(this->libObjPtr(), other.libObjPtr()));
        } else {
            return static_cast<bool>(
                bt_integer_range_set_signed_is_equal(this->libObjPtr(), other.libObjPtr()));
        }
    }

    template <typename OtherLibObjT>
    bool operator!=(const CommonIntegerRangeSet<OtherLibObjT> other) const noexcept
    {
        return !(*this == other);
    }

    CommonIntegerRangeSet addRange(const Value lower, const Value upper) const
    {
        static_assert(
            !std::is_const_v<LibObjT>,
            "Not available with `bt2::ConstUnsignedIntegerRangeSet` or `bt2::ConstSignedIntegerRangeSet`.");

        const auto status = std::invoke([&] {
            if constexpr (_isUnsigned) {
                return bt_integer_range_set_unsigned_add_range(this->libObjPtr(), lower, upper);
            } else {
                return bt_integer_range_set_signed_add_range(this->libObjPtr(), lower, upper);
            }
        });

        if (status == BT_INTEGER_RANGE_SET_ADD_RANGE_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    std::uint64_t length() const noexcept
    {
        if constexpr (_isUnsigned) {
            return bt_integer_range_set_get_range_count(
                bt_integer_range_set_unsigned_as_range_set_const(this->libObjPtr()));
        } else {
            return bt_integer_range_set_get_range_count(
                bt_integer_range_set_signed_as_range_set_const(this->libObjPtr()));
        }
    }

    Range operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (_isUnsigned) {
            return Range {bt_integer_range_set_unsigned_borrow_range_by_index_const(
                this->libObjPtr(), index)};
        } else {
            return Range {
                bt_integer_range_set_signed_borrow_range_by_index_const(this->libObjPtr(), index)};
        }
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }

    Shared shared() const noexcept
    {
        return Shared::createWithRef(*this);
    }
};

using UnsignedIntegerRangeSet = CommonIntegerRangeSet<bt_integer_range_set_unsigned>;
using ConstUnsignedIntegerRangeSet = CommonIntegerRangeSet<const bt_integer_range_set_unsigned>;
using SignedIntegerRangeSet = CommonIntegerRangeSet<bt_integer_range_set_signed>;
using ConstSignedIntegerRangeSet = CommonIntegerRangeSet<const bt_integer_range_set_signed>;

namespace internal {

struct UnsignedIntegerRangeSetTypeDescr
{
    using Const = ConstUnsignedIntegerRangeSet;
    using NonConst = UnsignedIntegerRangeSet;
};

template <>
struct TypeDescr<UnsignedIntegerRangeSet> : public UnsignedIntegerRangeSetTypeDescr
{
};

template <>
struct TypeDescr<ConstUnsignedIntegerRangeSet> : public UnsignedIntegerRangeSetTypeDescr
{
};

struct SignedIntegerRangeSetTypeDescr
{
    using Const = ConstSignedIntegerRangeSet;
    using NonConst = SignedIntegerRangeSet;
};

template <>
struct TypeDescr<SignedIntegerRangeSet> : public SignedIntegerRangeSetTypeDescr
{
};

template <>
struct TypeDescr<ConstSignedIntegerRangeSet> : public SignedIntegerRangeSetTypeDescr
{
};

} /* namespace internal */
} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_INTEGER_RANGE_SET_HPP */
