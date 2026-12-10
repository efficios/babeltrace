/*
 * Copyright (c) 2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_FIELD_HPP
#define BABELTRACE_CPP_COMMON_BT2_FIELD_HPP

#include <cstdint>
#include <tuple>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/bt2s/span.hpp"

#include "borrowed-object.hpp"
#include "field-class.hpp"
#include "internal/utils.hpp"
#include "optional-borrowed-object.hpp"
#include "raw-value-proxy.hpp"
#include "visit.hpp"

namespace bt2 {

template <typename LibObjT>
class CommonBoolField;

template <typename LibObjT>
class CommonBitArrayField;

template <typename LibObjT>
class CommonUnsignedIntegerField;

template <typename LibObjT>
class CommonSignedIntegerField;

template <typename LibObjT>
class CommonUnsignedEnumerationField;

template <typename LibObjT>
class CommonSignedEnumerationField;

template <typename LibObjT>
class CommonSinglePrecisionRealField;

template <typename LibObjT>
class CommonDoublePrecisionRealField;

template <typename LibObjT>
class CommonStringField;

template <typename LibObjT>
class CommonBlobField;

template <typename LibObjT>
class CommonDynamicBlobField;

template <typename LibObjT>
class CommonStructureField;

template <typename LibObjT>
class CommonArrayField;

template <typename LibObjT>
class CommonDynamicArrayField;

template <typename LibObjT>
class CommonOptionField;

template <typename LibObjT>
class CommonVariantField;

/*
 * Wraps a field of any type.
 *
 * Template for:
 *
 * • `Field`
 * • `ConstField`
 *
 * Base of:
 *
 * • `CommonBoolField`
 * • `CommonBitArrayField`
 * • `CommonUnsignedIntegerField`
 * • `CommonSignedIntegerField`
 * • `CommonSinglePrecisionRealField`
 * • `CommonDoublePrecisionRealField`
 * • `CommonStringField`
 * • `CommonBlobField`
 * • `CommonStructureField`
 * • `CommonArrayField`
 * • `CommonOptionField`
 * • `CommonVariantField`
 */
template <typename LibObjT>
class CommonField : public BorrowedObject<LibObjT>
{
public:
    using Class = internal::DepFc<LibObjT>;

    explicit CommonField(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstField` from a `Field`.
     */
    template <typename OtherLibObjT>
    CommonField(const CommonField<OtherLibObjT> val) noexcept
        : BorrowedObject<LibObjT> {val}
    {
    }

    FieldClassType classType() const noexcept
    {
        return static_cast<FieldClassType>(bt_field_get_class_type(this->libObjPtr()));
    }

    Class cls() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return Class {bt_field_borrow_class_const(this->libObjPtr())};
        } else {
            return Class {bt_field_borrow_class(this->libObjPtr())};
        }
    }

    bool isBool() const noexcept
    {
        return this->cls().isBool();
    }

    bool isBitArray() const noexcept
    {
        return this->cls().isBitArray();
    }

    bool isUnsignedInteger() const noexcept
    {
        return this->cls().isUnsignedInteger();
    }

    bool isSignedInteger() const noexcept
    {
        return this->cls().isSignedInteger();
    }

    bool isUnsignedEnumeration() const noexcept
    {
        return this->cls().isUnsignedEnumeration();
    }

    bool isSignedEnumeration() const noexcept
    {
        return this->cls().isSignedEnumeration();
    }

    bool isSinglePrecisionReal() const noexcept
    {
        return this->cls().isSinglePrecisionReal();
    }

    bool isDoublePrecisionReal() const noexcept
    {
        return this->cls().isDoublePrecisionReal();
    }

    bool isString() const noexcept
    {
        return this->cls().isString();
    }

    bool isBlob() const noexcept
    {
        return this->cls().isBlob();
    }

    bool isDynamicBlob() const noexcept
    {
        return this->cls().isDynamicBlob();
    }

    bool isStructure() const noexcept
    {
        return this->cls().isStructure();
    }

    bool isArray() const noexcept
    {
        return this->cls().isArray();
    }

    bool isDynamicArray() const noexcept
    {
        return this->cls().isDynamicArray();
    }

    bool isOption() const noexcept
    {
        return this->cls().isOption();
    }

    bool isVariant() const noexcept
    {
        return this->cls().isVariant();
    }

    template <typename FieldT>
    FieldT as() const noexcept
    {
        return FieldT {this->libObjPtr()};
    }

    CommonBoolField<LibObjT> asBool() const noexcept
    {
        return CommonBoolField<LibObjT> {this->libObjPtr()};
    }

    CommonBitArrayField<LibObjT> asBitArray() const noexcept
    {
        return CommonBitArrayField<LibObjT> {this->libObjPtr()};
    }

    CommonUnsignedIntegerField<LibObjT> asUnsignedInteger() const noexcept
    {
        return CommonUnsignedIntegerField<LibObjT> {this->libObjPtr()};
    }

    CommonSignedIntegerField<LibObjT> asSignedInteger() const noexcept
    {
        return CommonSignedIntegerField<LibObjT> {this->libObjPtr()};
    }

    CommonUnsignedEnumerationField<LibObjT> asUnsignedEnumeration() const noexcept
    {
        return CommonUnsignedEnumerationField<LibObjT> {this->libObjPtr()};
    }

    CommonSignedEnumerationField<LibObjT> asSignedEnumeration() const noexcept
    {
        return CommonSignedEnumerationField<LibObjT> {this->libObjPtr()};
    }

    CommonSinglePrecisionRealField<LibObjT> asSinglePrecisionReal() const noexcept
    {
        return CommonSinglePrecisionRealField<LibObjT> {this->libObjPtr()};
    }

    CommonDoublePrecisionRealField<LibObjT> asDoublePrecisionReal() const noexcept
    {
        return CommonDoublePrecisionRealField<LibObjT> {this->libObjPtr()};
    }

    CommonStringField<LibObjT> asString() const noexcept
    {
        return CommonStringField<LibObjT> {this->libObjPtr()};
    }

    CommonBlobField<LibObjT> asBlob() const noexcept
    {
        BT_ASSERT_DBG(this->isBlob());
        return CommonBlobField<LibObjT> {this->libObjPtr()};
    }

    CommonDynamicBlobField<LibObjT> asDynamicBlob() const noexcept
    {
        BT_ASSERT_DBG(this->isDynamicBlob());
        return CommonDynamicBlobField<LibObjT> {this->libObjPtr()};
    }

    CommonStructureField<LibObjT> asStructure() const noexcept
    {
        return CommonStructureField<LibObjT> {this->libObjPtr()};
    }

    CommonArrayField<LibObjT> asArray() const noexcept
    {
        return CommonArrayField<LibObjT> {this->libObjPtr()};
    }

    CommonDynamicArrayField<LibObjT> asDynamicArray() const noexcept
    {
        return CommonDynamicArrayField<LibObjT> {this->libObjPtr()};
    }

    CommonOptionField<LibObjT> asOption() const noexcept
    {
        return CommonOptionField<LibObjT> {this->libObjPtr()};
    }

    CommonVariantField<LibObjT> asVariant() const noexcept
    {
        return CommonVariantField<LibObjT> {this->libObjPtr()};
    }
};

using Field = CommonField<bt_field>;
using ConstField = CommonField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_BOOL`.
 *
 * Template for:
 *
 * • `BoolField`
 * • `ConstBoolField`
 */
template <typename LibObjT>
class CommonBoolField final : public CommonField<LibObjT>
{
public:
    using Value = bool;
    using Class = internal::DepType<LibObjT, BoolFieldClass, ConstBoolFieldClass>;

    explicit CommonBoolField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBool());
    }

    /*
     * Builds a `ConstBoolField` from a `BoolField`.
     */
    template <typename OtherLibObjT>
    CommonBoolField(const CommonBoolField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    RawValueProxy<CommonBoolField> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonBoolField value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstBoolField`.");

        bt_field_bool_set_value(this->libObjPtr(), static_cast<bt_bool>(val));
        return *this;
    }

    Value value() const noexcept
    {
        return static_cast<Value>(bt_field_bool_get_value(this->libObjPtr()));
    }
};

using BoolField = CommonBoolField<bt_field>;
using ConstBoolField = CommonBoolField<const bt_field>;

template <typename LibLabelArrayT>
class Labels
{
public:
    explicit Labels(const LibLabelArrayT labels, const std::uint64_t size)
        : _mLabels {labels},
          _mLen {size}
    {
    }

    std::uint64_t length() const noexcept
    {
        return _mLen;
    }

    bt2c::CStringView operator[](const std::uint64_t index) const noexcept
    {
        return _mLabels[index];
    }

private:
    LibLabelArrayT _mLabels;
    std::uint64_t _mLen;
};

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_BIT_ARRAY`.
 *
 * Template for:
 *
 * • `BitArrayField`
 * • `ConstBitArrayField`
 */
template <typename LibObjT>
class CommonBitArrayField final : public CommonField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, BitArrayFieldClass, ConstBitArrayFieldClass>;

    explicit CommonBitArrayField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBitArray());
    }

    /*
     * Builds a `ConstBitArrayField` from a `BitArrayField`.
     */
    template <typename OtherLibObjT>
    CommonBitArrayField(const CommonBitArrayField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    CommonBitArrayField valueAsInteger(const std::uint64_t bits) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstBitArrayField`.");

        bt_field_bit_array_set_value_as_integer(this->libObjPtr(), bits);
        return *this;
    }

    std::uint64_t valueAsInteger() const noexcept
    {
        return bt_field_bit_array_get_value_as_integer(this->libObjPtr());
    }

    bool bitValue(const std::uint64_t index) const noexcept
    {
        BT_ASSERT_DBG(index < this->cls().length());
        return static_cast<bool>(this->valueAsInteger() & (1ULL << index));
    }

    Labels<bt_field_class_bit_array_flag_label_array> activeFlagLabels() const
    {
        bt_field_class_bit_array_flag_label_array labelArray;
        std::uint64_t count;

        if (bt_field_bit_array_get_active_flag_labels(this->libObjPtr(), &labelArray, &count) ==
            BT_FIELD_BIT_ARRAY_GET_ACTIVE_FLAG_LABELS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return Labels {labelArray, count};
    }
};

using BitArrayField = CommonBitArrayField<bt_field>;
using ConstBitArrayField = CommonBitArrayField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER`.
 *
 * Template for:
 *
 * • `UnsignedIntegerField`
 * • `ConstUnsignedIntegerField`
 *
 * Base of `CommonUnsignedEnumerationField`.
 */
template <typename LibObjT>
class CommonUnsignedIntegerField : public CommonField<LibObjT>
{
public:
    using Value = std::uint64_t;
    using Class =
        internal::DepType<LibObjT, UnsignedIntegerFieldClass, ConstUnsignedIntegerFieldClass>;

    explicit CommonUnsignedIntegerField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isUnsignedInteger());
    }

    /*
     * Builds a `ConstUnsignedIntegerField` from an
     * `UnsignedIntegerField`.
     */
    template <typename OtherLibObjT>
    CommonUnsignedIntegerField(const CommonUnsignedIntegerField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    RawValueProxy<CommonUnsignedIntegerField> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonUnsignedIntegerField value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstUnsignedIntegerField`.");

        bt_field_integer_unsigned_set_value(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_field_integer_unsigned_get_value(this->libObjPtr());
    }
};

using UnsignedIntegerField = CommonUnsignedIntegerField<bt_field>;
using ConstUnsignedIntegerField = CommonUnsignedIntegerField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_SIGNED_INTEGER`.
 *
 * Template for:
 *
 * • `SignedIntegerField`
 * • `ConstSignedIntegerField`
 *
 * Base of `CommonSignedEnumerationField`.
 */
template <typename LibObjT>
class CommonSignedIntegerField : public CommonField<LibObjT>
{
public:
    using Value = std::int64_t;
    using Class = internal::DepType<LibObjT, SignedIntegerFieldClass, ConstSignedIntegerFieldClass>;

    explicit CommonSignedIntegerField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isSignedInteger());
    }

    /*
     * Builds a `ConstSignedIntegerField` from a `SignedIntegerField`.
     */
    template <typename OtherLibObjT>
    CommonSignedIntegerField(const CommonSignedIntegerField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    RawValueProxy<CommonSignedIntegerField> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonSignedIntegerField value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstSignedIntegerField`.");

        bt_field_integer_signed_set_value(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_field_integer_signed_get_value(this->libObjPtr());
    }
};

using SignedIntegerField = CommonSignedIntegerField<bt_field>;
using ConstSignedIntegerField = CommonSignedIntegerField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION`.
 *
 * Template for:
 *
 * • `UnsignedEnumerationField`
 * • `ConstUnsignedEnumerationField`
 */
template <typename LibObjT>
class CommonUnsignedEnumerationField final : public CommonUnsignedIntegerField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, UnsignedEnumerationFieldClass,
                                    ConstUnsignedEnumerationFieldClass>;

    explicit CommonUnsignedEnumerationField(LibObjT * const libObjPtr) noexcept
        : CommonUnsignedIntegerField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isUnsignedEnumeration());
    }

    /*
     * Builds a `ConstUnsignedEnumerationField` from an
     * `UnsignedEnumerationField`.
     */
    template <typename OtherLibObjT>
    CommonUnsignedEnumerationField(const CommonUnsignedEnumerationField<OtherLibObjT> val) noexcept
        : CommonUnsignedIntegerField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    Labels<bt_field_class_enumeration_mapping_label_array> labels() const
    {
        bt_field_class_enumeration_mapping_label_array labelArray;
        std::uint64_t count;
        const auto status = bt_field_enumeration_unsigned_get_mapping_labels(this->libObjPtr(),
                                                                             &labelArray, &count);

        if (status == BT_FIELD_ENUMERATION_GET_MAPPING_LABELS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return Labels {labelArray, count};
    }
};

using UnsignedEnumerationField = CommonUnsignedEnumerationField<bt_field>;
using ConstUnsignedEnumerationField = CommonUnsignedEnumerationField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION`.
 *
 * Template for:
 *
 * • `SignedEnumerationField`
 * • `ConstSignedEnumerationField`
 */
template <typename LibObjT>
class CommonSignedEnumerationField final : public CommonSignedIntegerField<LibObjT>
{
public:
    using Class =
        internal::DepType<LibObjT, SignedEnumerationFieldClass, ConstSignedEnumerationFieldClass>;

    explicit CommonSignedEnumerationField(LibObjT * const libObjPtr) noexcept
        : CommonSignedIntegerField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isSignedEnumeration());
    }

    /*
     * Builds a `ConstSignedEnumerationField` from a
     * `SignedEnumerationField`.
     */
    template <typename OtherLibObjT>
    CommonSignedEnumerationField(const CommonSignedEnumerationField<OtherLibObjT> val) noexcept
        : CommonSignedIntegerField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    Labels<bt_field_class_enumeration_mapping_label_array> labels() const
    {
        bt_field_class_enumeration_mapping_label_array labelArray;
        std::uint64_t count;
        const auto status =
            bt_field_enumeration_signed_get_mapping_labels(this->libObjPtr(), &labelArray, &count);

        if (status == BT_FIELD_ENUMERATION_GET_MAPPING_LABELS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return Labels {labelArray, count};
    }
};

using SignedEnumerationField = CommonSignedEnumerationField<bt_field>;
using ConstSignedEnumerationField = CommonSignedEnumerationField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL`.
 *
 * Template for:
 *
 * • `SinglePrecisionRealField`
 * • `ConstSinglePrecisionRealField`
 */
template <typename LibObjT>
class CommonSinglePrecisionRealField final : public CommonField<LibObjT>
{
public:
    using Value = float;
    using Class = internal::DepType<LibObjT, SinglePrecisionRealFieldClass,
                                    ConstSinglePrecisionRealFieldClass>;

    explicit CommonSinglePrecisionRealField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isSinglePrecisionReal());
    }

    /*
     * Builds a `ConstSinglePrecisionRealField` from a
     * `SinglePrecisionRealField`.
     */
    template <typename OtherLibObjT>
    CommonSinglePrecisionRealField(const CommonSinglePrecisionRealField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    RawValueProxy<CommonSinglePrecisionRealField> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonSinglePrecisionRealField value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstSinglePrecisionRealField`.");

        bt_field_real_single_precision_set_value(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_field_real_single_precision_get_value(this->libObjPtr());
    }
};

using SinglePrecisionRealField = CommonSinglePrecisionRealField<bt_field>;
using ConstSinglePrecisionRealField = CommonSinglePrecisionRealField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL`.
 *
 * Template for:
 *
 * • `DoublePrecisionRealField`
 * • `ConstDoublePrecisionRealField`
 */
template <typename LibObjT>
class CommonDoublePrecisionRealField final : public CommonField<LibObjT>
{
public:
    using Value = double;
    using Class = internal::DepType<LibObjT, DoublePrecisionRealFieldClass,
                                    ConstDoublePrecisionRealFieldClass>;

    explicit CommonDoublePrecisionRealField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDoublePrecisionReal());
    }

    /*
     * Builds a `ConstDoublePrecisionRealField` from a
     * `DoublePrecisionRealField`.
     */
    template <typename OtherLibObjT>
    CommonDoublePrecisionRealField(const CommonDoublePrecisionRealField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    RawValueProxy<CommonDoublePrecisionRealField> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonDoublePrecisionRealField value(const Value val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstDoublePrecisionRealField`.");

        bt_field_real_double_precision_set_value(this->libObjPtr(), val);
        return *this;
    }

    Value value() const noexcept
    {
        return bt_field_real_double_precision_get_value(this->libObjPtr());
    }
};

using DoublePrecisionRealField = CommonDoublePrecisionRealField<bt_field>;
using ConstDoublePrecisionRealField = CommonDoublePrecisionRealField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_STRING`.
 *
 * Template for:
 *
 * • `StringField`
 * • `ConstStringField`
 */
template <typename LibObjT>
class CommonStringField final : public CommonField<LibObjT>
{
public:
    using Value = bt2c::CStringView;
    using Class = internal::DepType<LibObjT, StringFieldClass, ConstStringFieldClass>;

    explicit CommonStringField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isString());
    }

    /*
     * Builds a `ConstStringField` from a `StringField`.
     */
    template <typename OtherLibObjT>
    CommonStringField(const CommonStringField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    RawValueProxy<CommonStringField> operator*() const noexcept
    {
        return RawValueProxy {*this};
    }

    CommonStringField value(const Value val) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStringField`.");

        if (bt_field_string_set_value(this->libObjPtr(), *val) ==
            BT_FIELD_STRING_SET_VALUE_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    CommonStringField append(const bt2c::CStringView begin, const std::uint64_t len) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStringField`.");

        if (bt_field_string_append_with_length(this->libObjPtr(), begin, len) ==
            BT_FIELD_STRING_APPEND_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    CommonStringField append(const bt2c::CStringView val) const
    {
        return this->append(val, std::strlen(val));
    }

    CommonStringField append(const std::string& val) const
    {
        return this->append(val.data(), val.size());
    }

    CommonStringField clear() const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStringField`.");

        bt_field_string_clear(this->libObjPtr());
        return *this;
    }

    Value value() const noexcept
    {
        return bt_field_string_get_value(this->libObjPtr());
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_string_get_length(this->libObjPtr());
    }
};

using StringField = CommonStringField<bt_field>;
using ConstStringField = CommonStringField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_BLOB`.
 *
 * Template for:
 *
 * • `BlobField`
 * • `ConstBlobField`
 *
 * Base of `CommonDynamicBlobField`.
 */
template <typename LibObjT>
class CommonBlobField : public CommonField<LibObjT>
{
public:
    explicit CommonBlobField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBlob());
    }

    /*
     * Builds a `ConstBlobField` from a `BlobField`.
     */
    template <typename OtherLibObjT>
    CommonBlobField(const CommonBlobField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    bt2s::span<internal::DepType<LibObjT, std::uint8_t, const std::uint8_t>> data() const noexcept
    {
        const auto len = static_cast<std::size_t>(this->length());

        if constexpr (std::is_const_v<LibObjT>) {
            return {bt_field_blob_get_data_const(this->libObjPtr()), len};
        } else {
            return {bt_field_blob_get_data(this->libObjPtr()), len};
        }
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_blob_get_length(this->libObjPtr());
    }
};

using BlobField = CommonBlobField<bt_field>;
using ConstBlobField = CommonBlobField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB`.
 *
 * Template for:
 *
 * • `DynamicBlobField`
 * • `ConstDynamicBlobField`
 */
template <typename LibObjT>
class CommonDynamicBlobField final : public CommonBlobField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, DynamicBlobFieldClass, ConstDynamicBlobFieldClass>;

    explicit CommonDynamicBlobField(LibObjT * const libObjPtr) noexcept
        : CommonBlobField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDynamicBlob());
    }

    /*
     * Builds a `ConstDynamicBlobField` from a `DynamicBlobField`.
     */
    template <typename OtherLibObjT>
    CommonDynamicBlobField(const CommonDynamicBlobField<OtherLibObjT> val) noexcept
        : CommonBlobField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    std::uint64_t length() const noexcept
    {
        return CommonBlobField<LibObjT>::length();
    }

    CommonDynamicBlobField length(const std::uint64_t length) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstDynamicBlobField`.");

        if (bt_field_blob_dynamic_set_length(this->libObjPtr(), length) ==
            BT_FIELD_DYNAMIC_BLOB_SET_LENGTH_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }
};

using DynamicBlobField = CommonDynamicBlobField<bt_field>;
using ConstDynamicBlobField = CommonDynamicBlobField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_STRUCTURE`.
 *
 * Template for:
 *
 * • `StructureField`
 * • `ConstStructureField`
 */
template <typename LibObjT>
class CommonStructureField final : public CommonField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, StructureFieldClass, ConstStructureFieldClass>;

    explicit CommonStructureField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isStructure());
    }

    /*
     * Builds a `ConstStructureField` from a `StructureField`.
     */
    template <typename OtherLibObjT>
    CommonStructureField(const CommonStructureField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    std::uint64_t length() const noexcept
    {
        return this->cls().length();
    }

    CommonField<LibObjT> operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return CommonField<LibObjT> {
                bt_field_structure_borrow_member_field_by_index_const(this->libObjPtr(), index)};
        } else {
            return CommonField<LibObjT> {
                bt_field_structure_borrow_member_field_by_index(this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<CommonField<LibObjT>>
    operator[](const bt2c::CStringView name) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_field_structure_borrow_member_field_by_name_const(this->libObjPtr(), name);
        } else {
            return bt_field_structure_borrow_member_field_by_name(this->libObjPtr(), name);
        }
    }
};

using StructureField = CommonStructureField<bt_field>;
using ConstStructureField = CommonStructureField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_ARRAY`.
 *
 * Template for:
 *
 * • `ArrayField`
 * • `ConstArrayField`
 *
 * Base of `CommonDynamicArrayField`.
 */
template <typename LibObjT>
class CommonArrayField : public CommonField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, ArrayFieldClass, ConstArrayFieldClass>;

    explicit CommonArrayField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isArray());
    }

    /*
     * Builds a `ConstArrayField` from an `ArrayField`.
     */
    template <typename OtherLibObjT>
    CommonArrayField(const CommonArrayField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_array_get_length(this->libObjPtr());
    }

    CommonField<LibObjT> operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return CommonField<LibObjT> {
                bt_field_array_borrow_element_field_by_index_const(this->libObjPtr(), index)};
        } else {
            return CommonField<LibObjT> {
                bt_field_array_borrow_element_field_by_index(this->libObjPtr(), index)};
        }
    }
};

using ArrayField = CommonArrayField<bt_field>;
using ConstArrayField = CommonArrayField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY`.
 *
 * Template for:
 *
 * • `DynamicArrayField`
 * • `ConstDynamicArrayField`
 */
template <typename LibObjT>
class CommonDynamicArrayField : public CommonArrayField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, DynamicArrayFieldClass, ConstDynamicArrayFieldClass>;

    explicit CommonDynamicArrayField(LibObjT * const libObjPtr) noexcept
        : CommonArrayField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDynamicArray());
    }

    /*
     * Builds a `ConstDynamicArrayField` from a `DynamicArrayField`.
     */
    template <typename OtherLibObjT>
    CommonDynamicArrayField(const CommonDynamicArrayField<OtherLibObjT> val) noexcept
        : CommonArrayField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    std::uint64_t length() const noexcept
    {
        return CommonArrayField<LibObjT>::length();
    }

    CommonDynamicArrayField length(const std::uint64_t length) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstDynamicArrayField`.");

        if (bt_field_array_dynamic_set_length(this->libObjPtr(), length) ==
            BT_FIELD_DYNAMIC_ARRAY_SET_LENGTH_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }
};

using DynamicArrayField = CommonDynamicArrayField<bt_field>;
using ConstDynamicArrayField = CommonDynamicArrayField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_OPTION`.
 *
 * Template for:
 *
 * • `OptionField`
 * • `ConstOptionField`
 */
template <typename LibObjT>
class CommonOptionField : public CommonField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, OptionFieldClass, ConstOptionFieldClass>;

    explicit CommonOptionField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isOption());
    }

    /*
     * Builds a `ConstOptionField` from an `OptionField`.
     */
    template <typename OtherLibObjT>
    CommonOptionField(const CommonOptionField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    CommonOptionField hasField(const bool hasField) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstOptionField`.");

        bt_field_option_set_has_field(this->libObjPtr(), static_cast<bt_bool>(hasField));
        return *this;
    }

    bool hasField() const noexcept
    {
        return this->field().hasObject();
    }

    OptionalBorrowedObject<CommonField<LibObjT>> field() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_field_option_borrow_field_const(this->libObjPtr());
        } else {
            return bt_field_option_borrow_field(this->libObjPtr());
        }
    }
};

using OptionField = CommonOptionField<bt_field>;
using ConstOptionField = CommonOptionField<const bt_field>;

/*
 * Wraps a field of which the class is of type
 * `BT_FIELD_CLASS_TYPE_VARIANT`.
 *
 * Template for:
 *
 * • `VariantField`
 * • `ConstVariantField`
 */
template <typename LibObjT>
class CommonVariantField : public CommonField<LibObjT>
{
public:
    using Class = internal::DepType<LibObjT, VariantFieldClass, ConstVariantFieldClass>;

    explicit CommonVariantField(LibObjT * const libObjPtr) noexcept
        : CommonField<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isVariant());
    }

    /*
     * Builds a `ConstVariantField` from a `VariantField`.
     */
    template <typename OtherLibObjT>
    CommonVariantField(const CommonVariantField<OtherLibObjT> val) noexcept
        : CommonField<LibObjT> {val}
    {
    }

    Class cls() const noexcept
    {
        return Class {CommonField<LibObjT>::cls().libObjPtr()};
    }

    CommonVariantField selectOption(const std::uint64_t index) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstVariantField`.");

        const auto status = bt_field_variant_select_option_by_index(this->libObjPtr(), index);

        BT_ASSERT_DBG(status == BT_FIELD_VARIANT_SELECT_OPTION_STATUS_OK);
        return *this;
    }

    CommonField<LibObjT> selectedOptionField() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return CommonField<LibObjT> {
                bt_field_variant_borrow_selected_option_field_const(this->libObjPtr())};
        } else {
            return CommonField<LibObjT> {
                bt_field_variant_borrow_selected_option_field(this->libObjPtr())};
        }
    }

    std::uint64_t selectedOptionIndex() const noexcept
    {
        return bt_field_variant_get_selected_option_index(this->libObjPtr());
    }
};

using VariantField = CommonVariantField<bt_field>;
using ConstVariantField = CommonVariantField<const bt_field>;

namespace internal {

/*
 * Visiting traits of the field hierarchy.
 *
 * Some final classes are also base classes:
 *
 * `CommonUnsignedIntegerField`, `CommonSignedIntegerField`:
 *     Final classes of integer fields which aren't enumeration fields.
 *
 * `CommonBlobField`:
 *     Final class of static BLOB fields.
 *
 * `CommonArrayField`:
 *     Final class of static array fields.
 */
template <>
struct VisitTraits<bt_field> final
{
    /* clang-format off */
    template <typename LibObjT>
    using FinalObjs = std::tuple<CommonBoolField<LibObjT>,
                                 CommonBitArrayField<LibObjT>,
                                 CommonUnsignedIntegerField<LibObjT>,
                                 CommonSignedIntegerField<LibObjT>,
                                 CommonUnsignedEnumerationField<LibObjT>,
                                 CommonSignedEnumerationField<LibObjT>,
                                 CommonSinglePrecisionRealField<LibObjT>,
                                 CommonDoublePrecisionRealField<LibObjT>,
                                 CommonStringField<LibObjT>,
                                 CommonBlobField<LibObjT>,
                                 CommonDynamicBlobField<LibObjT>,
                                 CommonStructureField<LibObjT>,
                                 CommonArrayField<LibObjT>,
                                 CommonDynamicArrayField<LibObjT>,
                                 CommonOptionField<LibObjT>,
                                 CommonVariantField<LibObjT>>;
    /* clang-format on */

    template <typename LibObjT, typename FuncT>
    static decltype(auto) dispatch(const CommonField<LibObjT> field, const FuncT& func)
    {
        switch (field.classType()) {
        case FieldClassType::Bool:
            return func(field.asBool());
        case FieldClassType::BitArray:
            return func(field.asBitArray());
        case FieldClassType::UnsignedInteger:
            return func(field.asUnsignedInteger());
        case FieldClassType::SignedInteger:
            return func(field.asSignedInteger());
        case FieldClassType::UnsignedEnumeration:
            return func(field.asUnsignedEnumeration());
        case FieldClassType::SignedEnumeration:
            return func(field.asSignedEnumeration());
        case FieldClassType::SinglePrecisionReal:
            return func(field.asSinglePrecisionReal());
        case FieldClassType::DoublePrecisionReal:
            return func(field.asDoublePrecisionReal());
        case FieldClassType::String:
            return func(field.asString());
        case FieldClassType::StaticBlob:
            return func(field.asBlob());
        case FieldClassType::DynamicBlobWithoutLengthField:
        case FieldClassType::DynamicBlobWithLengthField:
            return func(field.asDynamicBlob());
        case FieldClassType::Structure:
            return func(field.asStructure());
        case FieldClassType::StaticArray:
            return func(field.asArray());
        case FieldClassType::DynamicArrayWithoutLengthField:
        case FieldClassType::DynamicArrayWithLengthField:
            return func(field.asDynamicArray());
        case FieldClassType::OptionWithoutSelectorField:
        case FieldClassType::OptionWithBoolSelectorField:
        case FieldClassType::OptionWithUnsignedIntegerSelectorField:
        case FieldClassType::OptionWithSignedIntegerSelectorField:
            return func(field.asOption());
        case FieldClassType::VariantWithoutSelectorField:
        case FieldClassType::VariantWithUnsignedIntegerSelectorField:
        case FieldClassType::VariantWithSignedIntegerSelectorField:
            return func(field.asVariant());

        /* Not the type of a field class instance */
        case FieldClassType::Integer:
        case FieldClassType::Enumeration:
        case FieldClassType::Real:
        case FieldClassType::Blob:
        case FieldClassType::DynamicBlob:
        case FieldClassType::Array:
        case FieldClassType::DynamicArray:
        case FieldClassType::Option:
        case FieldClassType::OptionWithSelectorField:
        case FieldClassType::OptionWithIntegerSelectorField:
        case FieldClassType::Variant:
        case FieldClassType::VariantWithSelectorField:
        case FieldClassType::VariantWithIntegerSelectorField:
            break;
        }

        bt_common_abort();
    }
};

} /* namespace internal */

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_FIELD_HPP */
