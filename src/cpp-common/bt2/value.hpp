/*
 * Copyright (c) 2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_VALUE_HPP
#define BABELTRACE_CPP_COMMON_BT2_VALUE_HPP

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "common/common.h"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "exc.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "internal/utils.hpp"
#include "optional-borrowed-object.hpp"
#include "raw-value-proxy.hpp"
#include "shared-object.hpp"
#include "visit.hpp"

namespace bt2 {

template <typename ObjT, typename LibObjT>
using SharedValue = SharedObject<ObjT, LibObjT, bt_value_get_ref, bt_value_put_ref>;

template <typename LibObjT>
class CommonNullValue;

template <typename LibObjT>
class CommonBoolValue;

template <typename LibObjT>
class CommonUnsignedIntegerValue;

template <typename LibObjT>
class CommonSignedIntegerValue;

template <typename LibObjT>
class CommonRealValue;

template <typename LibObjT>
class CommonStringValue;

template <typename LibObjT>
class CommonArrayValue;

template <typename LibObjT>
class CommonMapValue;

/* clang-format off */

WISE_ENUM_CLASS(ValueType,
    (Null, BT_VALUE_TYPE_NULL),
    (Bool, BT_VALUE_TYPE_BOOL),
    (UnsignedInteger, BT_VALUE_TYPE_UNSIGNED_INTEGER),
    (SignedInteger, BT_VALUE_TYPE_SIGNED_INTEGER),
    (Real, BT_VALUE_TYPE_REAL),
    (String, BT_VALUE_TYPE_STRING),
    (Array, BT_VALUE_TYPE_ARRAY),
    (Map, BT_VALUE_TYPE_MAP));

/* clang-format on */

template <typename ValueObjT>
class CommonValueRawValueProxy final
{
public:
    explicit CommonValueRawValueProxy(const ValueObjT obj)
        : _mObj {obj}
    {
    }

    CommonValueRawValueProxy& operator=(const bool rawVal) noexcept
    {
        _mObj.asBool().value(rawVal);
        return *this;
    }

    CommonValueRawValueProxy& operator=(const std::int64_t rawVal) noexcept
    {
        _mObj.asSignedInteger().value(rawVal);
        return *this;
    }

    CommonValueRawValueProxy& operator=(const std::uint64_t rawVal) noexcept
    {
        _mObj.asUnsignedInteger().value(rawVal);
        return *this;
    }

    CommonValueRawValueProxy& operator=(const double rawVal) noexcept
    {
        _mObj.asReal().value(rawVal);
        return *this;
    }

    CommonValueRawValueProxy& operator=(const char * const rawVal)
    {
        _mObj.asString().value(rawVal);
        return *this;
    }

    CommonValueRawValueProxy& operator=(const bt2c::CStringView rawVal)
    {
        _mObj.asString().value(rawVal);
        return *this;
    }

    operator bool() const noexcept
    {
        return _mObj.asBool().value();
    }

    operator std::int64_t() const noexcept
    {
        return _mObj.asSignedInteger().value();
    }

    operator std::uint64_t() const noexcept
    {
        return _mObj.asUnsignedInteger().value();
    }

    operator double() const noexcept
    {
        return _mObj.asReal().value();
    }

    operator bt2c::CStringView() const noexcept
    {
        return _mObj.asString().value();
    }

private:
    ValueObjT _mObj;
};

/*
 * Wraps a value of any type.
 *
 * Template for:
 *
 * • `Value`
 * • `ConstValue`
 *
 * Base of:
 *
 * • `CommonNullValue`
 * • `CommonBoolValue`
 * • `CommonUnsignedIntegerValue`
 * • `CommonSignedIntegerValue`
 * • `CommonRealValue`
 * • `CommonStringValue`
 * • `CommonArrayValue`
 * • `CommonMapValue`
 */
template <typename LibObjT>
class CommonValue : public BorrowedObject<LibObjT>
{
public:
    using Shared = SharedValue<CommonValue<LibObjT>, LibObjT>;

    explicit CommonValue(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstValue` from a `Value`.
     */
    template <typename OtherLibObjT>
    CommonValue(const CommonValue<OtherLibObjT> val) noexcept
        : BorrowedObject<LibObjT> {val}
    {
    }

    ValueType type() const noexcept
    {
        return static_cast<ValueType>(bt_value_get_type(this->libObjPtr()));
    }

    bool isNull() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_NULL);
    }

    bool isBool() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_BOOL);
    }

    bool isInteger() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_INTEGER);
    }

    bool isUnsignedInteger() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_UNSIGNED_INTEGER);
    }

    bool isSignedInteger() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_SIGNED_INTEGER);
    }

    bool isReal() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_REAL);
    }

    bool isString() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_STRING);
    }

    bool isArray() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_ARRAY);
    }

    bool isMap() const noexcept
    {
        return this->_libTypeIs(BT_VALUE_TYPE_MAP);
    }

    template <typename OtherLibObjT>
    bool operator==(const CommonValue<OtherLibObjT> other) const noexcept
    {
        return static_cast<bool>(bt_value_is_equal(this->libObjPtr(), other.libObjPtr()));
    }

    template <typename OtherLibObjT>
    bool operator!=(const CommonValue<OtherLibObjT> other) const noexcept
    {
        return !(*this == other);
    }

    CommonValueRawValueProxy<CommonValue> operator*() const noexcept
    {
        return CommonValueRawValueProxy {*this};
    }

    SharedValue<CommonValue<bt_value>, bt_value> copy() const
    {
        bt_value *copy;

        if (bt_value_copy(this->libObjPtr(), &copy) == BT_VALUE_COPY_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return SharedValue<CommonValue<bt_value>, bt_value>::createWithoutRef(copy);
    }

    std::uint64_t arrayLength() const noexcept
    {
        return this->asArray().length();
    }

    bool arrayIsEmpty() const noexcept
    {
        return this->asArray().isEmpty();
    }

    CommonValue<LibObjT> operator[](const std::uint64_t index) const noexcept
    {
        return this->asArray()[index];
    }

    template <typename T>
    void append(T&& elem) const
    {
        this->asArray().append(std::forward<T>(elem));
    }

    CommonArrayValue<bt_value> appendEmptyArray() const;
    CommonMapValue<bt_value> appendEmptyMap() const;

    std::uint64_t mapLength() const noexcept
    {
        return this->asMap().length();
    }

    bool mapIsEmpty() const noexcept
    {
        return this->asMap().isEmpty();
    }

    template <typename KeyT>
    OptionalBorrowedObject<CommonValue<LibObjT>> operator[](KeyT&& key) const noexcept
    {
        return this->asMap()[std::forward<KeyT>(key)];
    }

    template <typename KeyT>
    bool hasEntry(KeyT&& key) const noexcept
    {
        return this->asMap().hasEntry(std::forward<KeyT>(key));
    }

    template <typename KeyT, typename ValT>
    void insert(KeyT&& key, ValT&& val) const
    {
        this->asMap().insert(std::forward<KeyT>(key), std::forward<ValT>(val));
    }

    CommonArrayValue<bt_value> insertEmptyArray(bt2c::CStringView key) const;
    CommonMapValue<bt_value> insertEmptyMap(bt2c::CStringView key) const;

    template <typename ValueT>
    ValueT as() const noexcept
    {
        return ValueT {this->libObjPtr()};
    }

    CommonNullValue<LibObjT> asNull() const noexcept
    {
        return CommonNullValue<LibObjT> {this->libObjPtr()};
    }

    CommonBoolValue<LibObjT> asBool() const noexcept
    {
        return CommonBoolValue<LibObjT> {this->libObjPtr()};
    }

    CommonSignedIntegerValue<LibObjT> asSignedInteger() const noexcept
    {
        return CommonSignedIntegerValue<LibObjT> {this->libObjPtr()};
    }

    CommonUnsignedIntegerValue<LibObjT> asUnsignedInteger() const noexcept
    {
        return CommonUnsignedIntegerValue<LibObjT> {this->libObjPtr()};
    }

    CommonRealValue<LibObjT> asReal() const noexcept
    {
        return CommonRealValue<LibObjT> {this->libObjPtr()};
    }

    CommonStringValue<LibObjT> asString() const noexcept
    {
        return CommonStringValue<LibObjT> {this->libObjPtr()};
    }

    CommonArrayValue<LibObjT> asArray() const noexcept
    {
        return CommonArrayValue<LibObjT> {this->libObjPtr()};
    }

    CommonMapValue<LibObjT> asMap() const noexcept
    {
        return CommonMapValue<LibObjT> {this->libObjPtr()};
    }

protected:
    bool _libTypeIs(const bt_value_type type) const noexcept
    {
        return bt_value_type_is(bt_value_get_type(this->libObjPtr()), type);
    }
};

using Value = CommonValue<bt_value>;
using ConstValue = CommonValue<const bt_value>;

/*
 * Value to append or insert when creating an array or a map value.
 *
 * Implicitly constructible from what CommonArrayValue::append() and
 * CommonMapValue::insert() accept: a value object or a raw value.
 */
class NewValue final
{
public:
    NewValue(const Value val) noexcept
        : _mVal {std::in_place_type<Value>, val}
    {
    }

    NewValue(const bool rawVal) noexcept
        : _mVal {std::in_place_type<bool>, rawVal}
    {
    }

    NewValue(const std::uint64_t rawVal) noexcept
        : _mVal {std::in_place_type<std::uint64_t>, rawVal}
    {
    }

    NewValue(const std::int64_t rawVal) noexcept
        : _mVal {std::in_place_type<std::int64_t>, rawVal}
    {
    }

    NewValue(const double rawVal) noexcept
        : _mVal {std::in_place_type<double>, rawVal}
    {
    }

    NewValue(const char * const rawVal) noexcept
        : _mVal {std::in_place_type<const char *>, rawVal}
    {
    }

    NewValue(const bt2c::CStringView rawVal) noexcept
        : _mVal {std::in_place_type<const char *>, rawVal.data()}
    {
    }

    template <typename FuncT>
    void visit(FuncT&& func) const
    {
        std::visit(std::forward<FuncT>(func), _mVal);
    }

private:
    std::variant<Value, bool, std::uint64_t, std::int64_t, double, const char *> _mVal;
};

/*
 * Wraps a value of type `BT_VALUE_TYPE_NULL`.
 *
 * Template for:
 *
 * • `NullValue`
 * • `ConstNullValue`
 */
template <typename LibObjT>
class CommonNullValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonNullValue<LibObjT>, LibObjT>;

    CommonNullValue() noexcept
        : CommonValue<LibObjT> {bt_value_null}
    {
    }

    explicit CommonNullValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isNull());
    }

    /*
     * Builds a `ConstNullValue` from a `NullValue`.
     */
    template <typename OtherLibObjT>
    CommonNullValue(const CommonNullValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }
};

using NullValue = CommonNullValue<bt_value>;
using ConstNullValue = CommonNullValue<const bt_value>;

/*
 * Wraps a value of type `BT_VALUE_TYPE_BOOL`.
 *
 * Template for:
 *
 * • `BoolValue`
 * • `ConstBoolValue`
 */
template <typename LibObjT>
class CommonBoolValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonBoolValue<LibObjT>, LibObjT>;
    using Value = bool;

    explicit CommonBoolValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBool());
    }

    /*
     * Builds a `ConstBoolValue` from a `BoolValue`.
     */
    template <typename OtherLibObjT>
    CommonBoolValue(const CommonBoolValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    static Shared create(const Value rawVal = false)
    {
        return internal::sharedFromCreatedObjPtr<CommonBoolValue>(
            bt_value_bool_create_init(static_cast<bt_bool>(rawVal)));
    }

    RawValueProxy<CommonBoolValue> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    Value value() const noexcept
    {
        return static_cast<Value>(bt_value_bool_get(this->libObjPtr()));
    }

    CommonBoolValue value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstBoolValue`.");

        bt_value_bool_set(this->libObjPtr(), static_cast<bt_bool>(val));
        return *this;
    }
};

using BoolValue = CommonBoolValue<bt_value>;
using ConstBoolValue = CommonBoolValue<const bt_value>;

/*
 * Wraps a value of type `BT_VALUE_TYPE_UNSIGNED_INTEGER`.
 *
 * Template for:
 *
 * • `UnsignedIntegerValue`
 * • `ConstUnsignedIntegerValue`
 */
template <typename LibObjT>
class CommonUnsignedIntegerValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonUnsignedIntegerValue<LibObjT>, LibObjT>;
    using Value = std::uint64_t;

    explicit CommonUnsignedIntegerValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isUnsignedInteger());
    }

    static Shared create(const Value rawVal = 0)
    {
        return internal::sharedFromCreatedObjPtr<CommonUnsignedIntegerValue>(
            bt_value_integer_unsigned_create_init(rawVal));
    }

    /*
     * Builds a `ConstUnsignedIntegerValue` from an
     * `UnsignedIntegerValue`.
     */
    template <typename OtherLibObjT>
    CommonUnsignedIntegerValue(const CommonUnsignedIntegerValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    RawValueProxy<CommonUnsignedIntegerValue> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonUnsignedIntegerValue value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstUnsignedIntegerValue`.");

        bt_value_integer_unsigned_set(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_value_integer_unsigned_get(this->libObjPtr());
    }
};

using UnsignedIntegerValue = CommonUnsignedIntegerValue<bt_value>;
using ConstUnsignedIntegerValue = CommonUnsignedIntegerValue<const bt_value>;

/*
 * Wraps a value of type `BT_VALUE_TYPE_SIGNED_INTEGER`.
 *
 * Template for:
 *
 * • `SignedIntegerValue`
 * • `ConstSignedIntegerValue`
 */
template <typename LibObjT>
class CommonSignedIntegerValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonSignedIntegerValue<LibObjT>, LibObjT>;
    using Value = std::int64_t;

    explicit CommonSignedIntegerValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isSignedInteger());
    }

    static Shared create(const Value rawVal = 0)
    {
        return internal::sharedFromCreatedObjPtr<CommonSignedIntegerValue>(
            bt_value_integer_signed_create_init(rawVal));
    }

    /*
     * Builds a `ConstSignedIntegerValue` from a `SignedIntegerValue`.
     */
    template <typename OtherLibObjT>
    CommonSignedIntegerValue(const CommonSignedIntegerValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    RawValueProxy<CommonSignedIntegerValue> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonSignedIntegerValue value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstSignedIntegerValue`.");

        bt_value_integer_signed_set(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_value_integer_signed_get(this->libObjPtr());
    }
};

using SignedIntegerValue = CommonSignedIntegerValue<bt_value>;
using ConstSignedIntegerValue = CommonSignedIntegerValue<const bt_value>;

/*
 * Wraps a value of type `BT_VALUE_TYPE_REAL`.
 *
 * Template for:
 *
 * • `RealValue`
 * • `ConstRealValue`
 */
template <typename LibObjT>
class CommonRealValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonRealValue<LibObjT>, LibObjT>;
    using Value = double;

    explicit CommonRealValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isReal());
    }

    static Shared create(const Value rawVal = 0)
    {
        return internal::sharedFromCreatedObjPtr<CommonRealValue>(
            bt_value_real_create_init(rawVal));
    }

    /*
     * Builds a `ConstRealValue` from a `RealValue`.
     */
    template <typename OtherLibObjT>
    CommonRealValue(const CommonRealValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    RawValueProxy<CommonRealValue> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonRealValue value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstRealValue`.");

        bt_value_real_set(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_value_real_get(this->libObjPtr());
    }
};

using RealValue = CommonRealValue<bt_value>;
using ConstRealValue = CommonRealValue<const bt_value>;

/*
 * Wraps a value of type `BT_VALUE_TYPE_STRING`.
 *
 * Template for:
 *
 * • `StringValue`
 * • `ConstStringValue`
 */
template <typename LibObjT>
class CommonStringValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonStringValue<LibObjT>, LibObjT>;
    using Value = bt2c::CStringView;

    explicit CommonStringValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isString());
    }

    static Shared create(const bt2c::CStringView rawVal = "")
    {
        return internal::sharedFromCreatedObjPtr<CommonStringValue>(
            bt_value_string_create_init(rawVal));
    }

    /*
     * Builds a `ConstStringValue` from a `StringValue`.
     */
    template <typename OtherLibObjT>
    CommonStringValue(const CommonStringValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    RawValueProxy<CommonStringValue> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonStringValue value(const Value val) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStringValue`.");

        if (bt_value_string_set(this->libObjPtr(), *val) ==
            BT_VALUE_STRING_SET_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    Value value() const noexcept
    {
        return bt_value_string_get(this->libObjPtr());
    }
};

using StringValue = CommonStringValue<bt_value>;
using ConstStringValue = CommonStringValue<const bt_value>;

/*
 * Wraps a value of type `BT_VALUE_TYPE_ARRAY`.
 *
 * Template for:
 *
 * • `ArrayValue`
 * • `ConstArrayValue`
 */
template <typename LibObjT>
class CommonArrayValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonArrayValue<LibObjT>, LibObjT>;
    using Iterator = BorrowedObjectIterator<CommonArrayValue<LibObjT>>;

    explicit CommonArrayValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isArray());
    }

    static Shared create(const std::initializer_list<NewValue> elems = {})
    {
        const auto arrayVal =
            internal::sharedFromCreatedObjPtr<CommonArrayValue>(bt_value_array_create());

        for (const auto& elem : elems) {
            elem.visit([&arrayVal](const auto val) {
                arrayVal->append(val);
            });
        }

        return arrayVal;
    }

    /*
     * Builds a `ConstArrayValue` from an `ArrayValue`.
     */
    template <typename OtherLibObjT>
    CommonArrayValue(const CommonArrayValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_value_array_get_length(this->libObjPtr());
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }

    bool isEmpty() const noexcept
    {
        return this->length() == 0;
    }

    CommonValue<LibObjT> operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return CommonValue<LibObjT> {
                bt_value_array_borrow_element_by_index_const(this->libObjPtr(), index)};
        } else {
            return CommonValue<LibObjT> {
                bt_value_array_borrow_element_by_index(this->libObjPtr(), index)};
        }
    }

    CommonArrayValue append(const Value val) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

        const auto status = bt_value_array_append_element(this->libObjPtr(), val.libObjPtr());

        this->_handleAppendLibStatus(status);
        return *this;
    }

    CommonArrayValue append(const bool rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

        const auto status =
            bt_value_array_append_bool_element(this->libObjPtr(), static_cast<bt_bool>(rawVal));

        this->_handleAppendLibStatus(status);
        return *this;
    }

    CommonArrayValue append(const std::uint64_t rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

        const auto status =
            bt_value_array_append_unsigned_integer_element(this->libObjPtr(), rawVal);

        this->_handleAppendLibStatus(status);
        return *this;
    }

    CommonArrayValue append(const std::int64_t rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

        const auto status = bt_value_array_append_signed_integer_element(this->libObjPtr(), rawVal);

        this->_handleAppendLibStatus(status);
        return *this;
    }

    CommonArrayValue append(const double rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

        const auto status = bt_value_array_append_real_element(this->libObjPtr(), rawVal);

        this->_handleAppendLibStatus(status);
        return *this;
    }

    CommonArrayValue append(const char * const rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

        const auto status = bt_value_array_append_string_element(this->libObjPtr(), rawVal);

        this->_handleAppendLibStatus(status);
        return *this;
    }

    CommonArrayValue append(const bt2c::CStringView rawVal) const
    {
        return this->append(rawVal.data());
    }

    CommonArrayValue<bt_value> appendEmptyArray() const;
    CommonMapValue<bt_value> appendEmptyMap() const;

    void operator+=(const Value val) const
    {
        this->append(val);
    }

    void operator+=(const bool rawVal) const
    {
        this->append(rawVal);
    }

    void operator+=(const std::uint64_t rawVal) const
    {
        this->append(rawVal);
    }

    void operator+=(const std::int64_t rawVal) const
    {
        this->append(rawVal);
    }

    void operator+=(const double rawVal) const
    {
        this->append(rawVal);
    }

    void operator+=(const char * const rawVal) const
    {
        this->append(rawVal);
    }

    void operator+=(const bt2c::CStringView rawVal) const
    {
        this->append(rawVal);
    }

private:
    void _handleAppendLibStatus(const bt_value_array_append_element_status status) const
    {
        if (status == BT_VALUE_ARRAY_APPEND_ELEMENT_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }
    }
};

using ArrayValue = CommonArrayValue<bt_value>;
using ConstArrayValue = CommonArrayValue<const bt_value>;

namespace internal {

/*
 * Type of a user function passed to `CommonMapValue<ObjT>::forEach()`.
 *
 * First argument is the entry's key, second is its value.
 */
template <typename ObjT>
using CommonMapValueForEachUserFunc = std::function<void(bt2c::CStringView, ObjT)>;

/*
 * Template of a function to be passed to bt_value_map_foreach_entry()
 * for bt_value_map_foreach_entry_const() which calls a user function.
 *
 * `userData` is casted to a `const` pointer to
 * `CommonMapValueForEachUserFunc<ObjT>` (the user function to call).
 *
 * This function catches any exception which the user function throws
 * and returns the `ErrorStatus` value. If there's no exception, this
 * function returns the `OkStatus` value.
 */
template <typename ObjT, typename LibObjT, typename LibStatusT, int OkStatus, int ErrorStatus>
LibStatusT mapValueForEachLibFunc(const char * const key, LibObjT * const libObjPtr,
                                  void * const userData)
{
    const auto& userFunc = *reinterpret_cast<const CommonMapValueForEachUserFunc<ObjT> *>(userData);

    try {
        userFunc(key, ObjT {libObjPtr});
    } catch (...) {
        return static_cast<LibStatusT>(ErrorStatus);
    }

    return static_cast<LibStatusT>(OkStatus);
}

} /* namespace internal */

/*
 * Wraps a value of type `BT_VALUE_TYPE_MAP`.
 *
 * Template for:
 *
 * • `MapValue`
 * • `ConstMapValue`
 */
template <typename LibObjT>
class CommonMapValue final : public CommonValue<LibObjT>
{
public:
    using Shared = SharedValue<CommonMapValue<LibObjT>, LibObjT>;

    /* Entry to insert when creating a map value */
    struct NewEntry final
    {
        /* Key of the entry */
        bt2c::CStringView key;

        /* Value of the entry */
        NewValue value;
    };

    explicit CommonMapValue(LibObjT * const libObjPtr) noexcept
        : CommonValue<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isMap());
    }

    static Shared create(const std::initializer_list<NewEntry> entries = {})
    {
        const auto mapVal =
            internal::sharedFromCreatedObjPtr<CommonMapValue>(bt_value_map_create());

        for (const auto& entry : entries) {
            entry.value.visit([&mapVal, &entry](const auto val) {
                mapVal->insert(entry.key, val);
            });
        }

        return mapVal;
    }

    /*
     * Builds a `ConstMapValue` from a `MapValue`.
     */
    template <typename OtherLibObjT>
    CommonMapValue(const CommonMapValue<OtherLibObjT> val) noexcept
        : CommonValue<LibObjT> {val}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_value_map_get_size(this->libObjPtr());
    }

    bool isEmpty() const noexcept
    {
        return this->length() == 0;
    }

    OptionalBorrowedObject<CommonValue<LibObjT>>
    operator[](const bt2c::CStringView key) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_value_map_borrow_entry_value_const(this->libObjPtr(), key);
        } else {
            return bt_value_map_borrow_entry_value(this->libObjPtr(), key);
        }
    }

    bool hasEntry(const bt2c::CStringView key) const noexcept
    {
        return static_cast<bool>(bt_value_map_has_entry(this->libObjPtr(), key));
    }

    CommonMapValue insert(const bt2c::CStringView key, const Value val) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

        const auto status = bt_value_map_insert_entry(this->libObjPtr(), key, val.libObjPtr());

        this->_handleInsertLibStatus(status);
        return *this;
    }

    CommonMapValue insert(const bt2c::CStringView key, const bool rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

        const auto status =
            bt_value_map_insert_bool_entry(this->libObjPtr(), key, static_cast<bt_bool>(rawVal));

        this->_handleInsertLibStatus(status);
        return *this;
    }

    CommonMapValue insert(const bt2c::CStringView key, const std::uint64_t rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

        const auto status =
            bt_value_map_insert_unsigned_integer_entry(this->libObjPtr(), key, rawVal);

        this->_handleInsertLibStatus(status);
        return *this;
    }

    CommonMapValue insert(const bt2c::CStringView key, const std::int64_t rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

        const auto status =
            bt_value_map_insert_signed_integer_entry(this->libObjPtr(), key, rawVal);

        this->_handleInsertLibStatus(status);
        return *this;
    }

    CommonMapValue insert(const bt2c::CStringView key, const double rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

        const auto status = bt_value_map_insert_real_entry(this->libObjPtr(), key, rawVal);

        this->_handleInsertLibStatus(status);
        return *this;
    }

    CommonMapValue insert(const bt2c::CStringView key, const char *rawVal) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

        const auto status = bt_value_map_insert_string_entry(this->libObjPtr(), key, rawVal);

        this->_handleInsertLibStatus(status);
        return *this;
    }

    CommonMapValue insert(const bt2c::CStringView key, const bt2c::CStringView rawVal) const
    {
        return this->insert(key, rawVal.data());
    }

    CommonArrayValue<bt_value> insertEmptyArray(bt2c::CStringView key) const;
    CommonMapValue<bt_value> insertEmptyMap(bt2c::CStringView key) const;

    CommonMapValue
    forEach(const internal::CommonMapValueForEachUserFunc<CommonValue<LibObjT>>& func) const
    {
        const auto userData = const_cast<void *>(reinterpret_cast<const void *>(&func));

        if constexpr (std::is_const_v<LibObjT>) {
            const auto status = bt_value_map_foreach_entry_const(
                this->libObjPtr(),
                internal::mapValueForEachLibFunc<
                    ConstValue, const bt_value, bt_value_map_foreach_entry_const_func_status,
                    BT_VALUE_MAP_FOREACH_ENTRY_CONST_FUNC_STATUS_OK,
                    BT_VALUE_MAP_FOREACH_ENTRY_CONST_FUNC_STATUS_ERROR>,
                userData);

            switch (status) {
            case BT_VALUE_MAP_FOREACH_ENTRY_CONST_STATUS_OK:
                return *this;
            case BT_VALUE_MAP_FOREACH_ENTRY_CONST_STATUS_USER_ERROR:
            case BT_VALUE_MAP_FOREACH_ENTRY_CONST_STATUS_ERROR:
                throw Error {};
            default:
                bt_common_abort();
            }
        } else {
            const auto status = bt_value_map_foreach_entry(
                this->libObjPtr(),
                internal::mapValueForEachLibFunc<Value, bt_value,
                                                 bt_value_map_foreach_entry_func_status,
                                                 BT_VALUE_MAP_FOREACH_ENTRY_FUNC_STATUS_OK,
                                                 BT_VALUE_MAP_FOREACH_ENTRY_FUNC_STATUS_ERROR>,
                userData);

            switch (status) {
            case BT_VALUE_MAP_FOREACH_ENTRY_STATUS_OK:
                return *this;
            case BT_VALUE_MAP_FOREACH_ENTRY_STATUS_USER_ERROR:
            case BT_VALUE_MAP_FOREACH_ENTRY_STATUS_ERROR:
                throw Error {};
            default:
                bt_common_abort();
            }
        }
    }

private:
    void _handleInsertLibStatus(const bt_value_map_insert_entry_status status) const
    {
        if (status == BT_VALUE_MAP_INSERT_ENTRY_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }
    }
};

using MapValue = CommonMapValue<bt_value>;
using ConstMapValue = CommonMapValue<const bt_value>;

template <typename LibObjT>
ArrayValue CommonValue<LibObjT>::appendEmptyArray() const
{
    return this->asArray().appendEmptyArray();
}

template <typename LibObjT>
MapValue CommonValue<LibObjT>::appendEmptyMap() const
{
    return this->asArray().appendEmptyMap();
}

template <typename LibObjT>
ArrayValue CommonValue<LibObjT>::insertEmptyArray(const bt2c::CStringView key) const
{
    return this->asMap().insertEmptyArray(key);
}

template <typename LibObjT>
MapValue CommonValue<LibObjT>::insertEmptyMap(const bt2c::CStringView key) const
{
    return this->asMap().insertEmptyMap(key);
}

template <typename LibObjT>
ArrayValue CommonArrayValue<LibObjT>::appendEmptyArray() const
{
    static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

    bt_value *libElemPtr;
    const auto status = bt_value_array_append_empty_array_element(this->libObjPtr(), &libElemPtr);

    this->_handleAppendLibStatus(status);
    return ArrayValue {libElemPtr};
}

template <typename LibObjT>
MapValue CommonArrayValue<LibObjT>::appendEmptyMap() const
{
    static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstArrayValue`.");

    bt_value *libElemPtr;
    const auto status = bt_value_array_append_empty_map_element(this->libObjPtr(), &libElemPtr);

    this->_handleAppendLibStatus(status);
    return MapValue {libElemPtr};
}

template <typename LibObjT>
ArrayValue CommonMapValue<LibObjT>::insertEmptyArray(const bt2c::CStringView key) const
{
    static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

    bt_value *libEntryPtr;
    const auto status = bt_value_map_insert_empty_array_entry(this->libObjPtr(), key, &libEntryPtr);

    this->_handleInsertLibStatus(status);
    return ArrayValue {libEntryPtr};
}

template <typename LibObjT>
MapValue CommonMapValue<LibObjT>::insertEmptyMap(const bt2c::CStringView key) const
{
    static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstMapValue`.");

    bt_value *libEntryPtr;
    const auto status = bt_value_map_insert_empty_map_entry(this->libObjPtr(), key, &libEntryPtr);

    this->_handleInsertLibStatus(status);
    return MapValue {libEntryPtr};
}

inline BoolValue::Shared createValue(const bool rawVal)
{
    return BoolValue::create(rawVal);
}

inline UnsignedIntegerValue::Shared createValue(const std::uint64_t rawVal)
{
    return UnsignedIntegerValue::create(rawVal);
}

inline SignedIntegerValue::Shared createValue(const std::int64_t rawVal)
{
    return SignedIntegerValue::create(rawVal);
}

inline RealValue::Shared createValue(const double rawVal)
{
    return RealValue::create(rawVal);
}

inline StringValue::Shared createValue(const char * const rawVal)
{
    return StringValue::create(rawVal);
}

inline StringValue::Shared createValue(const bt2c::CStringView rawVal)
{
    return StringValue::create(rawVal);
}

namespace internal {

/*
 * Visiting traits of the value hierarchy.
 */
template <>
struct VisitTraits<bt_value> final
{
    /* clang-format off */
    template <typename LibObjT>
    using FinalObjs = std::tuple<CommonNullValue<LibObjT>,
                                 CommonBoolValue<LibObjT>,
                                 CommonUnsignedIntegerValue<LibObjT>,
                                 CommonSignedIntegerValue<LibObjT>,
                                 CommonRealValue<LibObjT>,
                                 CommonStringValue<LibObjT>,
                                 CommonArrayValue<LibObjT>,
                                 CommonMapValue<LibObjT>>;
    /* clang-format on */

    template <typename LibObjT, typename FuncT>
    static decltype(auto) dispatch(const CommonValue<LibObjT> val, const FuncT& func)
    {
        switch (val.type()) {
        case ValueType::Null:
            return func(val.asNull());
        case ValueType::Bool:
            return func(val.asBool());
        case ValueType::UnsignedInteger:
            return func(val.asUnsignedInteger());
        case ValueType::SignedInteger:
            return func(val.asSignedInteger());
        case ValueType::Real:
            return func(val.asReal());
        case ValueType::String:
            return func(val.asString());
        case ValueType::Array:
            return func(val.asArray());
        case ValueType::Map:
            return func(val.asMap());
        }

        bt_common_abort();
    }
};

} /* namespace internal */
} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_VALUE_HPP */
